#pragma once
#ifdef TDE_CRT
#include <stdbool.h>
#include <d3d11.h>
#include "crt.h"

typedef struct CrtPipeline CrtPipeline;

/* Draw a complete frame. Both textures belong to the same device as the pipeline.
 * The output covers just the game viewport. SDL handles the surrounding bars. */
CrtPipeline *crt_create(ID3D11Device *device);
bool crt_draw(CrtPipeline *crt, enum CrtMode mode, ID3D11Texture2D *input,
              ID3D11Texture2D *output, unsigned frame);
void crt_destroy(CrtPipeline *crt);
#endif
