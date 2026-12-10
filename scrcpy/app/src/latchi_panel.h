/* LATCHI Mirror Original Edition1.0.0 — display-only additions, Apache-2.0. */
#ifndef SC_LATCHI_PANEL_H
#define SC_LATCHI_PANEL_H
#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>

enum sc_latchi_action {
    SC_LATCHI_NONE, SC_LATCHI_FIT, SC_LATCHI_FILL,
    SC_LATCHI_STRETCH, SC_LATCHI_FULLSCREEN,
};
struct sc_latchi_panel {
    bool open, initial_aspect_lock;
    enum sc_latchi_action mode;
    uint32_t captured_buttons;
    float width, height, scale;
};
void sc_latchi_panel_init(struct sc_latchi_panel *p, bool aspect_lock,
                          bool stretched);
void sc_latchi_panel_layout(struct sc_latchi_panel *p, int width, int height);
bool sc_latchi_panel_event(struct sc_latchi_panel *p, const SDL_Event *event,
                            enum sc_latchi_action *action);
void sc_latchi_panel_draw(const struct sc_latchi_panel *p, SDL_Renderer *renderer,
                           bool fullscreen);
/* Cover is a display transform only: no crop or resize of encoded phone video. */
bool sc_latchi_cover_rect(int width, int height, int source_width,
                           int source_height, SDL_FRect *out);
#endif
