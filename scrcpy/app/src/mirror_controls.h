/* LATCHI Mirror 1.1.0 modifications, Apache-2.0; see LATCHI-CHANGES.md. */
/* LATCHI Mirror modifications, Apache-2.0. */
#ifndef SC_MIRROR_CONTROLS_H
#define SC_MIRROR_CONTROLS_H
#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>
#include "mirror_geometry.h"

struct sc_mirror_controls {
    bool visible, panel, dirty, pixelated, persistent;
    int dragging; /* slider index, -1 when idle */
    uint32_t captured_buttons;
    Uint64 last_redraw; // coalesce slider motion redraws, not video frames
    int brightness; /* -50..50: GPU black/white blend, not phone brightness */
    int rgb[3]; /* 0..100 percent GPU color multipliers */
    float ww, wh, ui_scale;
    enum sc_mirror_fit fit;
    char *settings_file;
};

enum sc_mirror_action {
    SC_MIRROR_ACTION_NONE,
    SC_MIRROR_ACTION_FULLSCREEN,
    SC_MIRROR_ACTION_EXIT_FULLSCREEN,
    SC_MIRROR_ACTION_QUIT,
    SC_MIRROR_ACTION_RELEASE,
    SC_MIRROR_ACTION_RECOVER,
};
void sc_mirror_controls_init(struct sc_mirror_controls *c, bool persistent);
void sc_mirror_controls_destroy(struct sc_mirror_controls *c);
void sc_mirror_controls_layout(struct sc_mirror_controls *c, int w, int h);
bool sc_mirror_controls_event(struct sc_mirror_controls *c,
                              const SDL_Event *event,
                              enum sc_mirror_action *action);
void sc_mirror_controls_apply(struct sc_mirror_controls *c, SDL_Texture *tex);
void sc_mirror_controls_tint(struct sc_mirror_controls *c, SDL_Renderer *r,
                             const SDL_FRect *video_rect);
void sc_mirror_controls_draw(struct sc_mirror_controls *c, SDL_Renderer *r);
void sc_mirror_controls_save(struct sc_mirror_controls *c);
/* Built-in offline diagnostic uses the same controls; never accesses ADB. */
int sc_mirror_demo(int argc, char **argv);
#endif
