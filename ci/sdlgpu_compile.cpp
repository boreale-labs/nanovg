/* Compile check of the SDL_GPU backend: the implementation is built from a small
   translation unit against SDL3's headers (no device needed). */
#define NANOVG_SDLGPU_IMPLEMENTATION
#include "nanovg.h"
#include "nanovg_sdlgpu.h"
