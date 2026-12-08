/* LATCHI Mirror 1.1.0 modifications, Apache-2.0; see LATCHI-CHANGES.md. */
/* LATCHI Mirror modifications, Apache-2.0.
 * A small renderer-local HUD: no WebView, per-frame CPU filter or pixel readback.
 */
#include "mirror_controls.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PANEL_W 360.f
#define PANEL_H 474.f
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static bool inside(float x, float y, float rx, float ry, float w, float h) {
    return x >= rx && y >= ry && x < rx + w && y < ry + h;
}
static float px(const struct sc_mirror_controls *c) {
    return c->ww / c->ui_scale - PANEL_W - 12.f;
}

void
sc_mirror_controls_init(struct sc_mirror_controls *c, bool persistent) {
    memset(c, 0, sizeof(*c));
    c->visible = true;
    c->dirty = true;
    c->dragging = -1;
    c->rgb[0] = c->rgb[1] = c->rgb[2] = 100;
    c->ui_scale = 1.f;
    c->persistent = persistent;
    if (!persistent) return;
    char *dir = SDL_GetPrefPath("LATCHI", "Mirror");
    if (!dir) return;
    size_t n = strlen(dir) + 32;
    c->settings_file = SDL_malloc(n);
    if (c->settings_file) {
        SDL_snprintf(c->settings_file, n, "%scolors-v1.ini", dir);
        char *data = SDL_LoadFile(c->settings_file, NULL);
        if (data) {
            int b, r, g, blue, sharp;
            if (sscanf(data, "LATCHI_MIRROR_1\n%d %d %d %d %d", &b, &r, &g,
                       &blue, &sharp) == 5) {
                c->brightness = clampi(b, -50, 50);
                c->rgb[0] = clampi(r, 0, 100);
                c->rgb[1] = clampi(g, 0, 100);
                c->rgb[2] = clampi(blue, 0, 100);
                c->pixelated = !!sharp;
            }
            SDL_free(data);
        }
    }
    SDL_free(dir);
}

void
sc_mirror_controls_save(struct sc_mirror_controls *c) {
    if (!c->settings_file) return;
    char data[128];
    int len = SDL_snprintf(data, sizeof(data), "LATCHI_MIRROR_1\n%d %d %d %d %d\n",
                           c->brightness, c->rgb[0], c->rgb[1], c->rgb[2],
                           c->pixelated);
    char *tmp = SDL_malloc(strlen(c->settings_file) + 5);
    if (!tmp) return;
    SDL_snprintf(tmp, strlen(c->settings_file) + 5, "%s.tmp", c->settings_file);
    if (SDL_SaveFile(tmp, data, (size_t) len)) {
        SDL_RenamePath(tmp, c->settings_file);
    }
    SDL_free(tmp);
}

void
sc_mirror_controls_destroy(struct sc_mirror_controls *c) {
    sc_mirror_controls_save(c);
    SDL_free(c->settings_file);
    c->settings_file = NULL;
}

void
sc_mirror_controls_layout(struct sc_mirror_controls *c, int w, int h) {
    c->ww = w > 0 ? (float) w : 1.f;
    c->wh = h > 0 ? (float) h : 1.f;
    float sx = c->ww / (PANEL_W + 24.f);
    float sy = c->wh / (PANEL_H + 76.f);
    c->ui_scale = fminf(1.35f, fminf(sx, sy));
    if (c->ui_scale < .2f) c->ui_scale = .2f;
}

static void set_slider(struct sc_mirror_controls *c, int slider, float x) {
    float start = px(c) + 18.f;
    float t = (x - start) / (PANEL_W - 36.f);
    int value = clampi((int) lroundf(t * 100.f), 0, 100);
    if (slider == 0) c->brightness = value - 50;
    else c->rgb[slider - 1] = value;
    c->dirty = true;
}

bool
sc_mirror_controls_event(struct sc_mirror_controls *c, const SDL_Event *e,
                          enum sc_mirror_action *action) {
    *action = SC_MIRROR_ACTION_NONE;
    if (e->type == SDL_EVENT_KEY_DOWN || e->type == SDL_EVENT_KEY_UP) {
        SDL_Keycode k = e->key.key;
        bool reserved = k == SDLK_F6 || k == SDLK_F7 || k == SDLK_F8 || k == SDLK_F9 || k == SDLK_F10
                     || k == SDLK_F11 || k == SDLK_ESCAPE;
        if (e->type == SDL_EVENT_KEY_UP) return reserved;
        if (e->key.repeat) return reserved;
        if (k == SDLK_F6) {
            *action = SC_MIRROR_ACTION_RELEASE;
        } else if (k == SDLK_F7) {
            *action = SC_MIRROR_ACTION_RECOVER;
        } else if (k == SDLK_F8) {
            c->visible = true;
            c->panel = !c->panel;
        } else if (k == SDLK_F9) {
            c->fit = (c->fit + 1) % 3;
        } else if (k == SDLK_F10) {
            c->visible = !c->visible;
            c->panel = false;
        } else if (k == SDLK_F11) {
            *action = SC_MIRROR_ACTION_FULLSCREEN;
        } else if (k == SDLK_ESCAPE) {
            if (c->panel) c->panel = false;
            else *action = SC_MIRROR_ACTION_EXIT_FULLSCREEN;
            reserved = true;
        } else {
            return false;
        }
        c->dirty = true;
        return reserved;
    }
    if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        c->dragging = -1;
        c->captured_buttons = 0;
        SDL_CaptureMouse(false);
        return false;
    }
    float x, y;
    if (e->type == SDL_EVENT_MOUSE_MOTION) {
        x = e->motion.x / c->ui_scale;
        if (c->dragging >= 0) {
            set_slider(c, c->dragging, x);
            return true;
        }
        y = e->motion.y / c->ui_scale;
        // A drag that started on the phone must also finish on the phone.
        if (e->motion.state && !c->captured_buttons) return false;
        return c->visible && (inside(x, y, c->ww / c->ui_scale - 54, 12, 42, 36)
                           || (c->panel && inside(x, y, px(c), 60, PANEL_W, PANEL_H)));
    }
    if (e->type == SDL_EVENT_MOUSE_WHEEL) {
        /* Never scroll the phone while the pointer is over the panel. */
        float mx, my;
        SDL_GetMouseState(&mx, &my);
        return c->visible && c->panel
            && inside(mx / c->ui_scale, my / c->ui_scale,
                       px(c), 60, PANEL_W, PANEL_H);
    }
    if (e->type != SDL_EVENT_MOUSE_BUTTON_DOWN
            && e->type != SDL_EVENT_MOUSE_BUTTON_UP) return false;
    x = e->button.x / c->ui_scale;
    y = e->button.y / c->ui_scale;
    uint32_t mask = SDL_BUTTON_MASK(e->button.button);
    if (e->type == SDL_EVENT_MOUSE_BUTTON_UP && (c->captured_buttons & mask)) {
        c->captured_buttons &= ~mask;
        if (e->button.button == SDL_BUTTON_LEFT) {
            c->dragging = -1;
            SDL_CaptureMouse(false);
            sc_mirror_controls_save(c);
        }
        return true;
    }
    if (!c->visible) return false;
    bool icon = inside(x, y, c->ww / c->ui_scale - 54, 12, 42, 36);
    bool panel = c->panel && inside(x, y, px(c), 60, PANEL_W, PANEL_H);
    if (e->type == SDL_EVENT_MOUSE_BUTTON_UP) return false;
    if (!icon && !panel) return false;
    c->captured_buttons |= mask;
    if (e->button.button != SDL_BUTTON_LEFT) return true;
    c->dirty = true;
    if (icon) { c->panel = !c->panel; return true; }
    float rx = x - px(c), ry = y - 60;
    if (inside(rx, ry, PANEL_W - 36, 8, 28, 28)) {
        c->panel = false;
    } else if (ry >= 68 && ry < 100) {
        int i = (int) ((rx - 12) / 112);
        if (i >= 0 && i < 3) c->fit = (enum sc_mirror_fit) i;
    } else if (ry >= 108 && ry < 138) {
        int preset = (int) ((rx - 12) / 112);
        if (preset >= 0 && preset < 3) {
            c->brightness = 0;
            c->rgb[0] = preset == 2 ? 82 : 100;
            c->rgb[1] = preset == 1 ? 90 : preset == 2 ? 94 : 100;
            c->rgb[2] = preset == 1 ? 73 : 100;
        }
    } else if (ry >= 154 && ry < 362) {
        int slider = (int) ((ry - 154) / 52);
        c->dragging = clampi(slider, 0, 3);
        set_slider(c, c->dragging, x);
        SDL_CaptureMouse(true);
    } else if (ry >= 370 && ry < 402) {
        c->pixelated = !c->pixelated;
    } else if (ry >= 414 && ry < 446) {
        int button = (int) ((rx - 12) / 112);
        if (button == 0) *action = SC_MIRROR_ACTION_FULLSCREEN;
        else if (button == 1) {
            c->brightness = 0;
            c->rgb[0] = c->rgb[1] = c->rgb[2] = 100;
            c->pixelated = false;
        } else if (button == 2) *action = SC_MIRROR_ACTION_QUIT;
    }
    sc_mirror_controls_save(c);
    return true;
}

void
sc_mirror_controls_apply(struct sc_mirror_controls *c, SDL_Texture *tex) {
    SDL_SetTextureColorModFloat(tex, c->rgb[0] / 100.f,
                                c->rgb[1] / 100.f, c->rgb[2] / 100.f);
    SDL_SetTextureScaleMode(tex, c->pixelated ? SDL_SCALEMODE_NEAREST
                                             : SDL_SCALEMODE_LINEAR);
}

void
sc_mirror_controls_tint(struct sc_mirror_controls *c, SDL_Renderer *r,
                         const SDL_FRect *rect) {
    if (!c->brightness) return;
    SDL_BlendMode old;
    SDL_GetRenderDrawBlendMode(r, &old);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    Uint8 v = c->brightness > 0 ? 255 : 0;
    Uint8 a = (Uint8) ((abs(c->brightness) * 255 + 50) / 100);
    SDL_SetRenderDrawColor(r, v, v, v, a);
    SDL_RenderFillRect(r, rect);
    SDL_SetRenderDrawBlendMode(r, old);
}

static void box(SDL_Renderer *r, float x, float y, float w, float h,
                 Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha) {
    SDL_FRect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(r, red, green, blue, alpha);
    SDL_RenderFillRect(r, &rect);
}
static void text(SDL_Renderer *r, float x, float y, const char *s,
                  Uint8 red, Uint8 green, Uint8 blue) {
    SDL_SetRenderDrawColor(r, red, green, blue, 255);
    SDL_RenderDebugText(r, x, y, s);
}
static void button(SDL_Renderer *r, float x, float y, const char *label,
                    bool selected) {
    box(r, x, y, 108, 30, selected ? 20 : 35, selected ? 113 : 45,
         selected ? 112 : 61, 255);
    text(r, x + (108.f - (float) strlen(label) * 8.f) / 2.f, y + 11, label, 234, 244, 252);
}

void
sc_mirror_controls_draw(struct sc_mirror_controls *c, SDL_Renderer *r) {
    if (!c->visible) return;
    float oldx, oldy;
    SDL_GetRenderScale(r, &oldx, &oldy);
    int outw, outh;
    SDL_GetCurrentRenderOutputSize(r, &outw, &outh);
    SDL_SetRenderScale(r, outw / c->ww * c->ui_scale,
                        outh / c->wh * c->ui_scale);
    SDL_BlendMode blend;
    SDL_GetRenderDrawBlendMode(r, &blend);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    float ix = c->ww / c->ui_scale - 54;
    box(r, ix, 12, 42, 36, 15, 24, 36, 232);
    box(r, ix, 12, 3, 36, 67, 223, 198, 255);
    for (int i = 0; i < 3; ++i) {
        box(r, ix + 11, 21 + i * 8, 22, 2, 219, 237, 244, 255);
        box(r, ix + 14 + (i % 2) * 9, 19 + i * 8, 4, 6, 67, 223, 198, 255);
    }
    if (c->panel) {
        float x = px(c), y = 60;
        box(r, x + 4, y + 5, PANEL_W, PANEL_H, 0, 0, 0, 100);
        box(r, x, y, PANEL_W, PANEL_H, 17, 25, 38, 250);
        box(r, x, y, PANEL_W, 3, 67, 223, 198, 255);
        text(r, x + 16, y + 20, "LATCHI MIRROR", 236, 246, 253);
        text(r, x + PANEL_W - 26, y + 20, "X", 190, 207, 219);
        const char *rn = SDL_GetRendererName(r);
        const char *subtitle = rn && !strcmp(rn, "software")
                             ? "COLOR CONTROLS / SOFTWARE RENDERER"
                             : "LIVE GPU COLORS  /  F8 SETTINGS";
        text(r, x + 16, y + 44, subtitle, 128, 165, 178);
        const char *fits[] = {"FIT", "FILL / CROP", "STRETCH"};
        for (int i = 0; i < 3; ++i)
            button(r, x + 12 + i * 112, y + 68, fits[i], (int)c->fit == i);
        const char *presets[] = {"NATURAL", "WARM", "COOL"};
        for (int i = 0; i < 3; ++i)
            button(r, x + 12 + i * 112, y + 108, presets[i], false);
        const char *names[] = {"BRIGHTNESS", "RED", "GREEN", "BLUE"};
        const Uint8 colors[4][3] = {{67,223,198},{245,123,132},
                                   {117,218,159},{118,174,251}};
        for (int i = 0; i < 4; ++i) {
            float sy = y + 154 + i * 52;
            char value[24];
            int v = i ? c->rgb[i - 1] : c->brightness;
            SDL_snprintf(value, sizeof(value), i ? "%d%%" : "%+d", v);
            text(r, x + 18, sy, names[i], 215, 230, 240);
            text(r, x + 294, sy, value, colors[i][0], colors[i][1], colors[i][2]);
            float t = (i ? v : v + 50) / 100.f;
            box(r, x + 18, sy + 24, PANEL_W - 36, 4, 48, 62, 80, 255);
            box(r, x + 18, sy + 24, (PANEL_W - 36) * t, 4,
                 colors[i][0], colors[i][1], colors[i][2], 255);
            box(r, x + 15 + (PANEL_W - 36) * t, sy + 20, 6, 12, 236, 246, 253, 255);
        }
        box(r, x + 12, y + 370, PANEL_W - 24, 30, 35, 45, 61, 255);
        text(r, x + 22, y + 381,
             c->pixelated ? "SCALING: SHARP / NEAREST" : "SCALING: SMOOTH / LINEAR",
             207, 227, 239);
        button(r, x + 12, y + 414, "FULLSCREEN", false);
        button(r, x + 124, y + 414, "RESET", false);
        button(r, x + 236, y + 414, "CLOSE APP", false);
        text(r, x + 16, y + 456, "F6 STOP INPUT  F7 RECOVER VIDEO", 128, 165, 178);
    }
    SDL_SetRenderDrawBlendMode(r, blend);
    SDL_SetRenderScale(r, oldx, oldy);
}
