/* Present the shader output through SDL so letterboxing and input use the
 * same logical viewport as unfiltered frames. SDL owns the native pointers. */
#ifdef TDE_CRT
#define WIN32_LEAN_AND_MEAN
#include "crt_d3d11.h"
#include <SDL3/SDL.h>

static CrtPipeline *pipeline;
static SDL_Texture *output;
static unsigned frame_count;

void crt_reset(void)
{
    crt_destroy(pipeline);
    pipeline = NULL;
    if (output) SDL_DestroyTexture(output);
    output = NULL;
    frame_count = 0;
}

static ID3D11Texture2D *native_texture(SDL_Texture *t)
{
    return SDL_GetPointerProperty(SDL_GetTextureProperties(t),
                                  SDL_PROP_TEXTURE_D3D11_TEXTURE_POINTER, NULL);
}

SDL_Texture *crt_filter(SDL_Renderer *renderer, SDL_Texture *input, enum CrtMode mode)
{
    SDL_FRect view;
    if (!SDL_GetRenderLogicalPresentationRect(renderer, &view)) return NULL;
    int w = SDL_lroundf(view.w), h = SDL_lroundf(view.h);
    if (w < 1 || h < 1) return input; /* minimized */
    if (!SDL_FlushRenderer(renderer)) return NULL;
    if (!pipeline) {
        ID3D11Device *device = SDL_GetPointerProperty(SDL_GetRendererProperties(renderer),
                                                     SDL_PROP_RENDERER_D3D11_DEVICE_POINTER, NULL);
        pipeline = crt_create(device);
        if (!pipeline) return NULL;
    }
    if (!output || w != output->w || h != output->h) {
        if (output) SDL_DestroyTexture(output);
        output = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
        if (!output || !SDL_SetTextureBlendMode(output, SDL_BLENDMODE_NONE) ||
            !SDL_SetTextureScaleMode(output, SDL_SCALEMODE_NEAREST)) return NULL;
    }
    if (!crt_draw(pipeline, mode, native_texture(input), native_texture(output), frame_count++))
        return NULL;
    return output;
}
#endif
