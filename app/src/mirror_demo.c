/* LATCHI Mirror modifications, Apache-2.0.
 * Offline UI diagnostic. Readback is used ONLY by self-test / capture, never
 * by the live mirroring path. This is not a phone/latency benchmark.
 */
#include "mirror_controls.h"
#include "mirror_renderer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks, failures;
static void check(bool ok, const char *name) {
    ++checks;
    if (!ok) ++failures;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}
static SDL_Event key(SDL_Keycode code) {
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = code;
    return e;
}
static bool read_center(SDL_Renderer *r, int *red, int *green, int *blue) {
    SDL_Surface *s = SDL_RenderReadPixels(r, NULL);
    if (!s) return false;
    Uint8 rr, gg, bb, aa;
    bool ok = SDL_ReadSurfacePixel(s, s->w / 2, s->h / 2,
                                    &rr, &gg, &bb, &aa);
    *red = rr; *green = gg; *blue = bb;
    SDL_DestroySurface(s);
    return ok;
}
static void render_test_color(SDL_Renderer *r, SDL_Texture *t,
                               struct sc_mirror_controls *c) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    sc_mirror_controls_apply(c, t);
    SDL_RenderTexture(r, t, NULL, NULL);
    int w, h;
    SDL_GetCurrentRenderOutputSize(r, &w, &h);
    SDL_FRect rect = {0, 0, w, h};
    sc_mirror_controls_tint(c, r, &rect);
}
static int self_test(SDL_Renderer *r) {
    struct sc_mirror_controls c;
    sc_mirror_controls_init(&c, false);
    sc_mirror_controls_layout(&c, 960, 640);
    enum sc_mirror_action action;
    SDL_Event e = key(SDLK_F8);
    check(sc_mirror_controls_event(&c, &e, &action) && c.panel,
          "F8 opens floating panel");
    e.key.repeat = true;
    sc_mirror_controls_event(&c, &e, &action);
    check(c.panel, "held shortcut does not flicker panel");
    e = key(SDLK_ESCAPE);
    sc_mirror_controls_event(&c, &e, &action);
    check(!c.panel && action == SC_MIRROR_ACTION_NONE,
          "Escape closes panel without leaving app");
    sc_mirror_controls_event(&c, &e, &action);
    check(action == SC_MIRROR_ACTION_EXIT_FULLSCREEN,
          "Escape requests leaving fullscreen");
    e.type = SDL_EVENT_KEY_UP;
    check(sc_mirror_controls_event(&c, &e, &action),
          "Escape release is not forwarded without a key press");
    e = key(SDLK_F9);
    sc_mirror_controls_event(&c, &e, &action);
    check(c.fit == SC_MIRROR_FILL, "F9 selects centered crop");
    sc_mirror_controls_event(&c, &e, &action);
    check(c.fit == SC_MIRROR_STRETCH, "F9 selects stretch");
    sc_mirror_controls_event(&c, &e, &action);
    check(c.fit == SC_MIRROR_FIT, "F9 returns to fit");
    e = key(SDLK_F11);
    sc_mirror_controls_event(&c, &e, &action);
    check(action == SC_MIRROR_ACTION_FULLSCREEN, "F11 requests fullscreen");
    e = key(SDLK_F10);
    sc_mirror_controls_event(&c, &e, &action);
    check(!c.visible && !c.panel, "F10 hides every HUD element");
    e = key(SDLK_A);
    check(!sc_mirror_controls_event(&c, &e, &action),
          "normal keys remain available to the phone");
    e = key(SDLK_F8);
    sc_mirror_controls_event(&c, &e, &action);
    check(c.visible && c.panel, "F8 recovers hidden settings");
    float x = c.ww / c.ui_scale - 360 - 12;
    SDL_zero(e);
    e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = (x + 18) * c.ui_scale;
    e.button.y = (60 + 154 + 52 + 24) * c.ui_scale;
    check(sc_mirror_controls_event(&c, &e, &action) && c.rgb[0] == 0,
          "red slider consumes click and reaches zero");
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.x = 10000;
    check(sc_mirror_controls_event(&c, &e, &action) && c.rgb[0] == 100,
          "slider drag clamps safely outside panel");
    e.type = SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = SDL_BUTTON_LEFT;
    check(sc_mirror_controls_event(&c, &e, &action) && c.dragging == -1,
          "slider release never leaks a click to the phone");

    e.type = SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = (x + 40) * c.ui_scale;
    e.button.y = 100 * c.ui_scale;
    check(!sc_mirror_controls_event(&c, &e, &action),
          "phone drag release crosses panel without getting stuck");
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.state = SDL_BUTTON_LMASK;
    e.motion.x = (x + 40) * c.ui_scale;
    e.motion.y = 100 * c.ui_scale;
    check(!sc_mirror_controls_event(&c, &e, &action),
          "phone drag motion crosses panel without being stolen");

    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
                                       SDL_TEXTUREACCESS_STATIC, 1, 1);
    Uint32 white = 0xffffffff;
    bool made = t && SDL_UpdateTexture(t, NULL, &white, sizeof(white));
    check(made, "renderer accepts diagnostic texture");
    if (made) {
        c.rgb[0] = c.rgb[1] = c.rgb[2] = 100; c.brightness = 0;
        render_test_color(r, t, &c);
        int red=0, green=0, blue=0;
        check(read_center(r, &red, &green, &blue) && red >= 253
              && green >= 253 && blue >= 253, "neutral colors are unchanged");
        c.rgb[1] = 90; c.rgb[2] = 73;
        render_test_color(r, t, &c);
        check(read_center(r, &red, &green, &blue) && red >= 253
              && abs(green-230) <= 3 && abs(blue-186) <= 3,
              "warm RGB filter changes rendered pixels");
        c.brightness = -50;
        render_test_color(r, t, &c);
        check(read_center(r, &red, &green, &blue) && abs(red-127) <= 3
              && abs(green-115) <= 3 && abs(blue-93) <= 3,
              "brightness dimming changes rendered pixels");
        c.brightness = 50;
        render_test_color(r, t, &c);
        check(read_center(r, &red, &green, &blue) && red >= 253
              && abs(green-242) <= 3 && abs(blue-220) <= 3,
              "brightness lifting changes rendered pixels");
        SDL_DestroyTexture(t);
    }
    sc_mirror_controls_layout(&c, 320, 240);
    check(c.ui_scale > 0 && c.ui_scale < 1,
          "floating panel scales down on small windows");
    sc_mirror_controls_destroy(&c);
    printf("LATCHI_SELF_TEST checks=%d failed=%d renderer=%s\n",
           checks, failures, SDL_GetRendererName(r));
    return failures ? 1 : 0;
}

int
sc_mirror_demo(int argc, char **argv) {
    bool automatic = !strcmp(argv[1], "--mirror-self-test");
    const char *capture = NULL;
    for (int i = 2; i < argc; ++i) {
        if (!strncmp(argv[i], "--capture=", 10)) capture = argv[i] + 10;
    }
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *w = SDL_CreateWindow("LATCHI Mirror - OFFLINE UI PREVIEW",
        960, 640, SDL_WINDOW_RESIZABLE | (automatic ? SDL_WINDOW_HIDDEN : 0));
    SDL_Renderer *r = w ? sc_mirror_create_renderer(w) : NULL;
    if (!r) {
        fprintf(stderr, "Renderer initialization failed: %s\n", SDL_GetError());
        if (w) SDL_DestroyWindow(w);
        SDL_Quit(); return 1;
    }
    SDL_SetRenderVSync(r, 0);
    int result = 0;
    if (automatic) result = self_test(r);
    if (!automatic || capture) {
        struct sc_mirror_controls c;
        sc_mirror_controls_init(&c, false);
        c.panel = true;
        SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
                                           SDL_TEXTUREACCESS_STATIC, 360, 720);
        Uint32 *pixels = SDL_malloc(360 * 720 * sizeof(*pixels));
        if (!t || !pixels) { result=1; goto finish; }
        for (int y=0; y<720; ++y) for (int x=0; x<360; ++x) {
            int red=18 + x*70/360, green=45 + y*95/720, blue=85+x*100/360;
            pixels[y*360+x] = 0xff000000u | (red<<16) | (green<<8) | blue;
        }
        SDL_UpdateTexture(t, NULL, pixels, 360 * 4);
        SDL_free(pixels);
        bool running=true;
        Uint64 start=SDL_GetTicks();
        while (running) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT) running=false;
                enum sc_mirror_action a;
                sc_mirror_controls_event(&c, &e, &a);
                if (a == SC_MIRROR_ACTION_FULLSCREEN)
                    SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN));
                if (a == SC_MIRROR_ACTION_EXIT_FULLSCREEN) SDL_SetWindowFullscreen(w, false);
                if (a == SC_MIRROR_ACTION_QUIT) running=false;
            }
            int ww, wh, rw, rh;
            SDL_GetWindowSize(w, &ww, &wh);
            SDL_GetCurrentRenderOutputSize(r, &rw, &rh);
            sc_mirror_controls_layout(&c, ww, wh);
            SDL_SetRenderDrawColor(r, 8, 13, 22, 255); SDL_RenderClear(r);
            struct sc_mirror_rect rect;
            sc_mirror_compute_rect(rw, rh, 360, 720, c.fit, &rect);
            SDL_FRect dst={rect.x,rect.y,rect.w,rect.h};
            sc_mirror_controls_apply(&c,t);
            SDL_RenderTexture(r,t,NULL,&dst);
            sc_mirror_controls_tint(&c,r,&dst);
            SDL_SetRenderDrawColor(r, 222, 239, 247, 255);
            SDL_RenderDebugText(r, 20, 22, "LATCHI MIRROR / OFFLINE PREVIEW");
            SDL_RenderDebugText(r, 20, 42, "No phone connected. Not a latency measurement.");
            float progress=((SDL_GetTicks()-start)%3000)/3000.f;
            SDL_FRect moving={24+progress*240, (float)rh-38, 18, 8};
            SDL_SetRenderDrawColor(r,67,223,198,255); SDL_RenderFillRect(r,&moving);
            sc_mirror_controls_draw(&c,r);
            if (capture) {
                SDL_Surface *s=SDL_RenderReadPixels(r,NULL);
                if (!s || !SDL_SaveBMP(s,capture)) result=1;
                if(s) SDL_DestroySurface(s);
                running=false;
            }
            SDL_RenderPresent(r);
            if (!automatic && !capture) SDL_Delay(16);
        }
        SDL_DestroyTexture(t);
        sc_mirror_controls_destroy(&c);
    }
finish:
    SDL_DestroyRenderer(r); SDL_DestroyWindow(w); SDL_Quit();
    return result;
}
