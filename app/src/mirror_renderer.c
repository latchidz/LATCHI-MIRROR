/* LATCHI Mirror modifications, Apache-2.0. */
#include "mirror_renderer.h"
SDL_Renderer *
sc_mirror_create_renderer(SDL_Window *window) {
    SDL_Renderer *r = SDL_CreateRenderer(window, NULL);
    if (r) return r;
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
        "LATCHI: preferred renderer unavailable (%s); trying OpenGL", SDL_GetError());
    r = SDL_CreateRenderer(window, "opengl");
    if (r) return r;
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
        "LATCHI: OpenGL unavailable (%s); trying software renderer", SDL_GetError());
    return SDL_CreateRenderer(window, "software");
}
