/* LATCHI Mirror modifications, Apache-2.0. */
#ifndef SC_MIRROR_RENDERER_H
#define SC_MIRROR_RENDERER_H
#include <SDL3/SDL.h>
/* Try the selected/default renderer, then OpenGL, then CPU as a last resort. */
SDL_Renderer *sc_mirror_create_renderer(SDL_Window *window);
#endif
