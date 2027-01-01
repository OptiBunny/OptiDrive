#pragma once

enum CrtMode {
    CRT_OFF,
    CRT_LOW_CLEAN,
    CRT_LOW_DIRTY,
    CRT_HIGH_CLEAN,
    CRT_HIGH_DIRTY
};

/* Select the display filter before creating the renderer. */
void crt_set_mode(enum CrtMode mode);

#ifdef TDE_CRT
struct SDL_Texture;
struct SDL_Renderer;
struct SDL_Texture *crt_filter(struct SDL_Renderer *renderer, struct SDL_Texture *input,
                               enum CrtMode mode);
void crt_reset(void);
#endif
