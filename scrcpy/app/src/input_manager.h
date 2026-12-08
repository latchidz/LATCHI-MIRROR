/* LATCHI Mirror 1.1.0 modifications, Apache-2.0; see LATCHI-CHANGES.md. */
#ifndef SC_INPUTMANAGER_H
#define SC_INPUTMANAGER_H

#include "common.h"

#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>

#include "controller.h"
#include "file_pusher.h"
#include "hid/hid_gamepad.h"
#include "options.h"
#include "trait/gamepad_processor.h"
#include "trait/key_processor.h"
#include "trait/mouse_processor.h"

struct sc_input_manager {
    struct sc_controller *controller;
    struct sc_file_pusher *fp;
    struct sc_screen *screen;

    struct sc_key_processor *kp;
    struct sc_mouse_processor *mp;
    struct sc_gamepad_processor *gp;

    bool camera;

    struct sc_mouse_bindings mouse_bindings;
    bool legacy_paste;
    bool clipboard_autosync;

    uint16_t sdl_shortcut_mods;

    bool vfinger_down;
    bool vfinger_invert_x;
    bool vfinger_invert_y;

    uint8_t mouse_buttons_state; // OR of enum sc_mouse_button values

    // Tracks the number of identical consecutive shortcut key down events.
    // Not to be confused with event->repeat, which counts the number of
    // system-generated repeated key presses.
    unsigned key_repeat;
    SDL_Keycode last_keycode;
    uint16_t last_mod;

    uint64_t next_sequence; // used for request acknowledgements

    bool disconnected;
    bool focused, suspended;
    unsigned deadzone;
    uint64_t last_interaction;
    struct {
        SDL_Gamepad *handle;
        uint32_t id, buttons, blocked_buttons;
        int16_t axes[6];
        uint8_t blocked_axes;
    } gamepads[SC_MAX_GAMEPADS];
    struct sc_key_event held_keys[SDL_SCANCODE_COUNT];
    bool key_held[SDL_SCANCODE_COUNT];
    struct sc_mouse_click_event last_mouse_click;
    struct { bool active; struct sc_touch_event event; } touches[10];
};

struct sc_input_manager_params {
    struct sc_controller *controller;
    struct sc_file_pusher *fp;
    struct sc_screen *screen;
    struct sc_key_processor *kp;
    struct sc_mouse_processor *mp;
    struct sc_gamepad_processor *gp;
    bool camera;

    struct sc_mouse_bindings mouse_bindings;
    bool legacy_paste;
    bool clipboard_autosync;
    uint8_t shortcut_mods; // OR of enum sc_shortcut_mod values
};

void
sc_input_manager_init(struct sc_input_manager *im,
                      const struct sc_input_manager_params *params);

void
sc_input_manager_handle_event(struct sc_input_manager *im,
                              const SDL_Event *event);

/* LATCHI: safe neutralisation; held gamepad axes must recenter before reuse. */
void sc_input_manager_release_all(struct sc_input_manager *im);
void sc_input_manager_set_suspended(struct sc_input_manager *im, bool suspended);
bool sc_input_manager_is_interacting(struct sc_input_manager *im, uint64_t now);
void sc_input_manager_destroy(struct sc_input_manager *im);
/* Direct startup sync, after server wait may have consumed SDL initial adds. */
void sc_input_manager_sync_gamepads(struct sc_input_manager *im);
#endif
