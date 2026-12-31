/* Fixed, offline-compiled Retro Crisis DOS Flat presets. No runtime compiler
 * or search path. See tools/prepare_crt.py for the original shader inputs. */
#ifdef TDE_CRT
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include "crt_d3d11.h"
#include <SDL3/SDL.h>
#include <string.h>

/* The generated tables describe both shader stages, sampler bindings, and
 * the reflected constant buffer layout. Parameter values are in display
 * order (1080p, 1440p, 4K), each with the four choices from crt.h. */
typedef struct { const unsigned char *data; size_t length; } Blob;
typedef struct {
    unsigned offset;
    enum { CRT_SCALAR, CRT_MATRIX, CRT_FRAME, CRT_ORIGINAL_SIZE, CRT_SOURCE_SIZE, CRT_OUTPUT_SIZE } kind;
    float value[12];
} Field;
typedef struct { unsigned size, count; const Field *fields; } Block;
typedef struct { Blob code; Block blocks[2]; } Stage;
typedef struct { enum { CRT_RELATIVE, CRT_VIEWPORT, CRT_FIXED } kind; float factor; } Dimension;
typedef struct { int slot, image, linear; } Binding;
typedef struct {
    Stage vs, ps;
    Dimension x, y;
    bool floating, mipmaps;
    unsigned count;
    Binding input[16];
} Pass;

#include "crt_data.h"

enum { PASS_COUNT = SDL_arraysize(passes), LUT_COUNT = SDL_arraysize(luts) };

typedef struct {
    ID3D11RenderTargetView *rtv;
    ID3D11ShaderResourceView *srv;
} Surface;

typedef struct {
    ID3D11VertexShader *vertex;
    ID3D11PixelShader *pixel;
    Surface target, history;
    bool feedback;
    unsigned width, height;
} Layer;

struct CrtPipeline {
    ID3D11Device *device;
    ID3D11DeviceContext *immediate, *commands;
    ID3D11Buffer *quad, *constants[4];
    ID3D11InputLayout *layout;
    ID3D11SamplerState *sampler[2];
    ID3D11ShaderResourceView *lut[LUT_COUNT];
    Layer layer[PASS_COUNT];
    unsigned input_w, input_h, view_w, view_h;
};

#define RELEASE(obj) do { if (obj) { (obj)->lpVtbl->Release(obj); (obj) = NULL; } } while (0)

static void drop_surface(Surface *s)
{
    RELEASE(s->srv);
    RELEASE(s->rtv);
}

void crt_destroy(CrtPipeline *p)
{
    if (!p) return;
    RELEASE(p->commands);
    for (unsigned i = 0; i < PASS_COUNT; ++i) {
        Layer *l = &p->layer[i];
        drop_surface(&l->target);
        drop_surface(&l->history);
        RELEASE(l->vertex);
        RELEASE(l->pixel);
    }
    for (unsigned i = 0; i < LUT_COUNT; ++i) RELEASE(p->lut[i]);
    for (unsigned i = 0; i < 2; ++i) RELEASE(p->sampler[i]);
    for (unsigned i = 0; i < 4; ++i) RELEASE(p->constants[i]);
    RELEASE(p->layout);
    RELEASE(p->quad);
    RELEASE(p->immediate);
    RELEASE(p->device);
    SDL_free(p);
}

static bool load_lut(CrtPipeline *p, unsigned i)
{
    SDL_IOStream *io = SDL_IOFromConstMem(luts[i].data, luts[i].length);
    if (!io) return false;
    SDL_Surface *png = SDL_LoadPNG_IO(io, true);
    if (!png) return false;
    SDL_Surface *rgba = SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(png);
    if (!rgba) return false;
    D3D11_TEXTURE2D_DESC desc = {
        .Width = (UINT)rgba->w, .Height = (UINT)rgba->h, .MipLevels = 1, .ArraySize = 1,
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM, .SampleDesc = {1, 0},
        .Usage = D3D11_USAGE_IMMUTABLE, .BindFlags = D3D11_BIND_SHADER_RESOURCE
    };
    D3D11_SUBRESOURCE_DATA data = { rgba->pixels, (UINT)rgba->pitch, 0 };
    ID3D11Texture2D *texture = NULL;
    HRESULT hr = ID3D11Device_CreateTexture2D(p->device, &desc, &data, &texture);
    SDL_DestroySurface(rgba);
    if (FAILED(hr)) return false;
    hr = ID3D11Device_CreateShaderResourceView(p->device, (ID3D11Resource *)texture, NULL, &p->lut[i]);
    RELEASE(texture);
    return SUCCEEDED(hr);
}

CrtPipeline *crt_create(ID3D11Device *d)
{
    if (!d || ID3D11Device_GetFeatureLevel(d) < D3D_FEATURE_LEVEL_11_0) return NULL;
    CrtPipeline *p = SDL_calloc(1, sizeof *p);
    if (!p) return NULL;
    p->device = d;
    ID3D11Device_AddRef(d);
    ID3D11Device_GetImmediateContext(d, &p->immediate);
    /* A deferred context keeps all shader state isolated from SDL. */
    if (FAILED(ID3D11Device_CreateDeferredContext(d, 0, &p->commands))) goto fail;
    static const float vertices[][6] = {
        {-1,  1, 0, 1, 0, 0}, {1,  1, 0, 1, 1, 0},
        {-1, -1, 0, 1, 0, 1}, {1, -1, 0, 1, 1, 1}
    };
    D3D11_BUFFER_DESC quad = { .ByteWidth = sizeof vertices, .Usage = D3D11_USAGE_IMMUTABLE,
                               .BindFlags = D3D11_BIND_VERTEX_BUFFER };
    D3D11_SUBRESOURCE_DATA data = { vertices, 0, 0 };
    if (FAILED(ID3D11Device_CreateBuffer(d, &quad, &data, &p->quad))) goto fail;
    D3D11_INPUT_ELEMENT_DESC attrs[] = {
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0}
    };
    Blob vs = passes[0].vs.code;
    if (FAILED(ID3D11Device_CreateInputLayout(d, attrs, 2, vs.data, vs.length, &p->layout))) goto fail;
    D3D11_BUFFER_DESC cb = { .ByteWidth = 512, .BindFlags = D3D11_BIND_CONSTANT_BUFFER };
    for (unsigned i = 0; i < 4; ++i)
        if (FAILED(ID3D11Device_CreateBuffer(d, &cb, NULL, &p->constants[i]))) goto fail;
    for (unsigned i = 0; i < 2; ++i) {
        D3D11_SAMPLER_DESC sampler = {
            .Filter = i ? D3D11_FILTER_MIN_MAG_MIP_LINEAR : D3D11_FILTER_MIN_MAG_MIP_POINT,
            .AddressU = D3D11_TEXTURE_ADDRESS_BORDER, .AddressV = D3D11_TEXTURE_ADDRESS_BORDER,
            .AddressW = D3D11_TEXTURE_ADDRESS_BORDER, .MaxAnisotropy = 1,
            .ComparisonFunc = D3D11_COMPARISON_NEVER, .MaxLOD = D3D11_FLOAT32_MAX
        };
        if (FAILED(ID3D11Device_CreateSamplerState(d, &sampler, &p->sampler[i]))) goto fail;
    }
    for (unsigned i = 0; i < LUT_COUNT; ++i)
        if (!load_lut(p, i)) goto fail;
    for (unsigned i = 0; i < PASS_COUNT; ++i) {
        Layer *l = &p->layer[i];
        const Pass *pass = &passes[i];
        Blob v = pass->vs.code, f = pass->ps.code;
        if (FAILED(ID3D11Device_CreateVertexShader(d, v.data, v.length, NULL, &l->vertex)) ||
            FAILED(ID3D11Device_CreatePixelShader(d, f.data, f.length, NULL, &l->pixel))) goto fail;
        for (unsigned j = 0; j < pass->count; ++j) {
            int id = pass->input[j].image;
            if (id >= PASS_COUNT) p->layer[id - PASS_COUNT].feedback = true;
        }
    }
    return p;
fail:
    crt_destroy(p);
    return NULL;
}

static bool allocate_target(CrtPipeline *p, Surface *s, Layer *layer, const Pass *pass)
{
    D3D11_TEXTURE2D_DESC desc = {
        .Width = layer->width, .Height = layer->height, .MipLevels = pass->mipmaps ? 0 : 1,
        .ArraySize = 1, .SampleDesc = {1, 0},
        .Format = pass->floating ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM,
        .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,
        .MiscFlags = pass->mipmaps ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0
    };
    ID3D11Texture2D *texture = NULL;
    HRESULT hr = ID3D11Device_CreateTexture2D(p->device, &desc, NULL, &texture);
    if (FAILED(hr)) return false;
    hr = ID3D11Device_CreateRenderTargetView(p->device, (ID3D11Resource *)texture, NULL, &s->rtv);
    if (SUCCEEDED(hr))
        hr = ID3D11Device_CreateShaderResourceView(p->device, (ID3D11Resource *)texture, NULL, &s->srv);
    RELEASE(texture);
    return SUCCEEDED(hr);
}

static unsigned size_for(Dimension dim, unsigned src, unsigned viewport)
{
    unsigned base = dim.kind == CRT_FIXED ? 1 : dim.kind == CRT_VIEWPORT ? viewport : src;
    unsigned n = (unsigned)(base * dim.factor + 0.5f);
    return n ? n : 1;
}

static bool resize(CrtPipeline *p, unsigned iw, unsigned ih, unsigned vw, unsigned vh)
{
    if (p->input_w == iw && p->input_h == ih && p->view_w == vw && p->view_h == vh) return true;
    p->input_w = 0;
    unsigned w = iw, h = ih;
    for (unsigned i = 0; i < PASS_COUNT; ++i) {
        Layer *l = &p->layer[i];
        const Pass *pass = &passes[i];
        w = size_for(pass->x, w, vw);
        h = size_for(pass->y, h, vh);
        drop_surface(&l->target);
        drop_surface(&l->history);
        l->width = w;
        l->height = h;
        if (i == PASS_COUNT - 1) break; /* last pass writes to the SDL texture */
        if (!allocate_target(p, &l->target, l, pass)) return false;
        if (l->feedback) {
            if (!allocate_target(p, &l->history, l, pass)) return false;
            const float black[4] = {0};
            ID3D11DeviceContext_ClearRenderTargetView(p->immediate, l->history.rtv, black);
        }
    }
    p->input_w = iw;
    p->input_h = ih;
    p->view_w = vw;
    p->view_h = vh;
    return true;
}

static void set_size(float *v, unsigned w, unsigned h)
{
    v[0] = (float)w;
    v[1] = (float)h;
    v[2] = 1.0f / w;
    v[3] = 1.0f / h;
}

static void parameters(CrtPipeline *p, unsigned i, unsigned variant, unsigned frame)
{
    const Pass *pass = &passes[i];
    const Layer *l = &p->layer[i];
    for (unsigned b = 0; b < 4; ++b) {
        const Block *block = b < 2 ? &pass->vs.blocks[b] : &pass->ps.blocks[b - 2];
        if (!block->size) continue;
        float values[128] = {0};
        for (unsigned k = 0; k < block->count; ++k) {
            const Field *field = &block->fields[k];
            float *v = values + field->offset / sizeof(float);
            switch (field->kind) {
            case CRT_SCALAR: *v = field->value[variant]; break;
            case CRT_FRAME: memcpy(v, &frame, sizeof frame); break;
            case CRT_MATRIX: v[0] = v[5] = v[10] = v[15] = 1.0f; break;
            case CRT_SOURCE_SIZE:
                if (i) {
                    set_size(v, p->layer[i-1].width, p->layer[i-1].height);
                    break;
                }
                /* fall through */
            case CRT_ORIGINAL_SIZE: set_size(v, p->input_w, p->input_h); break;
            case CRT_OUTPUT_SIZE: set_size(v, l->width, l->height); break;
            }
        }
        ID3D11DeviceContext_UpdateSubresource(p->commands, (ID3D11Resource *)p->constants[b],
                                             0, NULL, values, 0, 0);
    }
}

static ID3D11ShaderResourceView *lookup(CrtPipeline *p, ID3D11ShaderResourceView *source, int image)
{
    if (image == -1) return source;
    if (image < -1) return p->lut[-image - 2];
    if (image >= PASS_COUNT) return p->layer[image - PASS_COUNT].history.srv;
    return p->layer[image].target.srv;
}

static void draw_pass(CrtPipeline *p, unsigned i, ID3D11ShaderResourceView *source,
                      ID3D11RenderTargetView *dest)
{
    ID3D11DeviceContext *ctx = p->commands;
    const Pass *pass = &passes[i];
    Layer *l = &p->layer[i];
    D3D11_VIEWPORT viewport = { 0, 0, (float)l->width, (float)l->height, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &viewport);
    ID3D11DeviceContext_VSSetShader(ctx, l->vertex, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, l->pixel, NULL, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, dest ? &dest : &l->target.rtv, NULL);
    for (unsigned j = 0; j < pass->count; ++j) {
        Binding b = pass->input[j];
        ID3D11ShaderResourceView *view = lookup(p, source, b.image);
        ID3D11DeviceContext_PSSetShaderResources(ctx, b.slot, 1, &view);
        ID3D11DeviceContext_PSSetSamplers(ctx, b.slot, 1, &p->sampler[b.linear]);
    }
    ID3D11DeviceContext_Draw(ctx, 4, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 0, NULL, NULL);
    if (pass->mipmaps) ID3D11DeviceContext_GenerateMips(ctx, l->target.srv);
}

bool crt_draw(CrtPipeline *p, enum CrtMode mode, ID3D11Texture2D *input, ID3D11Texture2D *output,
              unsigned frame)
{
    if (!p || !input || !output || mode < CRT_LOW_CLEAN || mode > CRT_HIGH_DIRTY) return false;
    D3D11_TEXTURE2D_DESC in, out;
    ID3D11Texture2D_GetDesc(input, &in);
    ID3D11Texture2D_GetDesc(output, &out);
    if (!resize(p, in.Width, in.Height, out.Width, out.Height)) return false;
    ID3D11ShaderResourceView *source = NULL;
    ID3D11RenderTargetView *target = NULL;
    if (FAILED(ID3D11Device_CreateShaderResourceView(p->device, (ID3D11Resource *)input, NULL, &source)))
        return false;
    if (FAILED(ID3D11Device_CreateRenderTargetView(p->device, (ID3D11Resource *)output, NULL, &target))) {
        RELEASE(source);
        return false;
    }
    ID3D11DeviceContext *ctx = p->commands;
    unsigned stride = 6 * sizeof(float), offset = 0;
    ID3D11DeviceContext_IASetInputLayout(ctx, p->layout);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &p->quad, &stride, &offset);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetConstantBuffers(ctx, 0, 2, p->constants);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 2, p->constants + 2);
    unsigned variant = (out.Height >= 1800 ? 8 : out.Height >= 1260 ? 4 : 0) + mode - 1;
    for (unsigned i = 0; i < PASS_COUNT; ++i) {
        parameters(p, i, variant, frame);
        draw_pass(p, i, source, i == PASS_COUNT - 1 ? target : NULL);
    }
    ID3D11CommandList *list = NULL;
    HRESULT hr = ID3D11DeviceContext_FinishCommandList(ctx, FALSE, &list);
    RELEASE(target);
    RELEASE(source);
    if (FAILED(hr)) return false;
    ID3D11DeviceContext_ExecuteCommandList(p->immediate, list, TRUE);
    RELEASE(list);
    for (unsigned i = 0; i < PASS_COUNT; ++i) {
        Layer *l = &p->layer[i];
        if (!l->feedback) continue;
        Surface prev = l->history;
        l->history = l->target;
        l->target = prev;
    }
    return SUCCEEDED(ID3D11Device_GetDeviceRemovedReason(p->device));
}
#endif
