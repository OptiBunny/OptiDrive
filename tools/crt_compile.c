/* Windows build tool. Compile generated, self-contained HLSL and keep only
 * the binding layout and stripped DXBC needed by the game. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <d3dcompiler.h>
#include <d3d11shader.h>
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>

static void json_string(FILE *out, const char *s)
{
    fputc('"', out);
    for (; *s; ++s) {
        unsigned c = (unsigned char)*s;
        if (c < 32) fprintf(out, "\\u%04x", c);
        else {
            if (c == '"' || c == '\\') fputc('\\', out);
            fputc(c, out);
        }
    }
    fputc('"', out);
}

static bool write_buffer(FILE *out, ID3D11ShaderReflection *shader, const char *name)
{
    ID3D11ShaderReflectionConstantBuffer *cb = shader->lpVtbl->GetConstantBufferByName(shader, name);
    D3D11_SHADER_BUFFER_DESC desc;
    if (!cb || FAILED(cb->lpVtbl->GetDesc(cb, &desc))) return false;
    fprintf(out, ",\"size\":%u,\"vars\":[", desc.Size);
    bool comma = false;
    for (UINT i = 0; i < desc.Variables; ++i) {
        ID3D11ShaderReflectionVariable *var = cb->lpVtbl->GetVariableByIndex(cb, i);
        D3D11_SHADER_VARIABLE_DESC v;
        if (!var || FAILED(var->lpVtbl->GetDesc(var, &v))) return false;
        if (!(v.uFlags & D3D_SVF_USED)) continue;
        if (comma) fputc(',', out);
        comma = true;
        fputs("{\"name\":", out);
        json_string(out, v.Name);
        fprintf(out, ",\"offset\":%u,\"size\":%u}", v.StartOffset, v.Size);
    }
    fputc(']', out);
    return true;
}

static bool write_layout(FILE *out, ID3D11ShaderReflection *shader)
{
    static const struct {
        D3D_SHADER_INPUT_TYPE type;
        const char *key;
    } groups[] = {
        {D3D_SIT_CBUFFER, "buffers"},
        {D3D_SIT_TEXTURE, "textures"},
        {D3D_SIT_SAMPLER, "samplers"}
    };
    D3D11_SHADER_DESC desc;
    if (FAILED(shader->lpVtbl->GetDesc(shader, &desc))) return false;
    UINT emitted = 0;
    fputc('{', out);
    for (size_t g = 0; g < sizeof groups / sizeof groups[0]; ++g) {
        fprintf(out, "\"%s\":[", groups[g].key);
        bool comma = false;
        for (UINT i = 0; i < desc.BoundResources; ++i) {
            D3D11_SHADER_INPUT_BIND_DESC b;
            if (FAILED(shader->lpVtbl->GetResourceBindingDesc(shader, i, &b))) return false;
            if (b.Type != groups[g].type) continue;
            if (b.BindCount != 1) return false;
            if (comma) fputc(',', out);
            comma = true;
            fprintf(out, "{\"slot\":%u,\"name\":", b.BindPoint);
            json_string(out, b.Name);
            if (b.Type == D3D_SIT_CBUFFER && !write_buffer(out, shader, b.Name)) return false;
            fputc('}', out);
            ++emitted;
        }
        fputs("],", out);
    }
    /* Reject unhandled resource types instead of silently omitting bindings. */
    if (emitted != desc.BoundResources) return false;
    fputs("\"inputs\":[", out);
    for (UINT i = 0; i < desc.InputParameters; ++i) {
        D3D11_SIGNATURE_PARAMETER_DESC input;
        if (FAILED(shader->lpVtbl->GetInputParameterDesc(shader, i, &input))) return false;
        if (i) fputc(',', out);
        fputs("{\"semantic\":", out);
        json_string(out, input.SemanticName);
        fprintf(out, ",\"index\":%u,\"mask\":%u}", input.SemanticIndex, (unsigned)input.Mask);
    }
    fputs("]}\n", out);
    return !ferror(out);
}

int wmain(int argc, wchar_t **argv)
{
    const char *profile = NULL;
    if (argc == 5) {
        if (!wcscmp(argv[1], L"vs_5_0")) profile = "vs_5_0";
        if (!wcscmp(argv[1], L"ps_5_0")) profile = "ps_5_0";
    }
    if (!profile) {
        fputs("usage: crt_compile vs_5_0|ps_5_0 input.hlsl output.cso metadata.json\n", stderr);
        return 2;
    }
    ID3DBlob *source = NULL, *code = NULL, *messages = NULL, *stripped = NULL;
    ID3D11ShaderReflection *shader = NULL;
    const char *operation = "read input";
    HRESULT hr = D3DReadFileToBlob(argv[2], &source);
    if (FAILED(hr)) goto done;
    operation = "compile HLSL";
    hr = D3DCompile(source->lpVtbl->GetBufferPointer(source), source->lpVtbl->GetBufferSize(source),
                    NULL, NULL, NULL, "main", profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0,
                    &code, &messages);
    if (messages) fputs((const char *)messages->lpVtbl->GetBufferPointer(messages), stderr);
    if (FAILED(hr)) goto done;
    void *data = code->lpVtbl->GetBufferPointer(code);
    SIZE_T size = code->lpVtbl->GetBufferSize(code);
    operation = "reflect shader";
    hr = D3DReflect(data, size, &IID_ID3D11ShaderReflection, (void **)&shader);
    if (FAILED(hr)) goto done;
    operation = "strip shader";
    hr = D3DStripShader(data, size, D3DCOMPILER_STRIP_DEBUG_INFO | D3DCOMPILER_STRIP_REFLECTION_DATA,
                        &stripped);
    if (FAILED(hr)) goto done;
    operation = "write binding layout";
    FILE *out = NULL;
    if (_wfopen_s(&out, argv[4], L"wb") != 0) {
        hr = E_FAIL;
        goto done;
    }
    bool ok = write_layout(out, shader);
    if (fclose(out) != 0 || !ok) {
        hr = E_FAIL;
        goto done;
    }
    operation = "write bytecode";
    hr = D3DWriteBlobToFile(stripped, argv[3], TRUE);
done:
    if (FAILED(hr)) fprintf(stderr, "crt_compile: cannot %s (0x%08lx)\n", operation, (unsigned long)hr);
    if (stripped) stripped->lpVtbl->Release(stripped);
    if (shader) shader->lpVtbl->Release(shader);
    if (messages) messages->lpVtbl->Release(messages);
    if (code) code->lpVtbl->Release(code);
    if (source) source->lpVtbl->Release(source);
    return FAILED(hr) ? 1 : 0;
}
