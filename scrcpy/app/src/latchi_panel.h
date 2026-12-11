/* LATCHI Mirror Original 1.1.0 — PC display controls, Apache-2.0. */
#ifndef SC_LATCHI_PANEL_H
#define SC_LATCHI_PANEL_H
#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>
enum sc_latchi_action {
    SC_LATCHI_NONE, SC_LATCHI_FULLSCREEN, SC_LATCHI_NEAREST,
    SC_LATCHI_GAIN, SC_LATCHI_ORIGINAL,
};
struct sc_latchi_panel {
    bool open, nearest, gain, nearest_blocked, gain_blocked;
    uint32_t captured_buttons;
    float width, height, scale;
};
void sc_latchi_panel_init(struct sc_latchi_panel *p);
void sc_latchi_panel_layout(struct sc_latchi_panel *p, int width, int height);
bool sc_latchi_panel_event(struct sc_latchi_panel *p, const SDL_Event *event,
                          enum sc_latchi_action *action);
void sc_latchi_panel_draw(const struct sc_latchi_panel *p, SDL_Renderer *renderer,
                         bool fullscreen);
/* Zero effects: exactly one original SDL draw, no extra target/readback/shader.
 * Nearest: intentional retro/pixel-art scaling, not reconstructed detail.
 * Gain: one optional additive SDR +6% pass; unsupported renderer -> bypass.
 * Restores all modified texture state; no capture/decoder/buffer changes. */
bool sc_latchi_render_texture(struct sc_latchi_panel *p, SDL_Renderer *r,
                             SDL_Texture *t, const SDL_FRect *src,
                             const SDL_FRect *dst, double angle,
                             SDL_FlipMode flip, bool rotated);
#endif
