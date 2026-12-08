/* LATCHI Mirror 1.1.0 additions, Apache-2.0. */
#include "mirror_safety.h"
#include <stdlib.h>
#include <string.h>
#include "hid/hid_gamepad.h"

int16_t
sc_mirror_filter_axis(int16_t value, unsigned percent) {
    if (percent > 30) percent = 30;
    int32_t magnitude = value < 0 ? -(int32_t) value : value;
    int32_t limit = value < 0 ? 32768 : 32767;
    int32_t deadzone = limit * percent / 100;
    if (magnitude <= deadzone) return 0;
    int32_t scaled = (magnitude - deadzone) * limit / (limit - deadzone);
    return value < 0 ? -scaled : scaled;
}

unsigned
sc_mirror_deadzone_from_env(void) {
    const char *s = getenv("LATCHI_GAMEPAD_DEADZONE");
    if (!s || !*s) return 12;
    char *end;
    long n = strtol(s, &end, 10);
    return *end || n < 0 || n > 30 ? 12 : (unsigned) n;
}

static bool
is_gamepad_report(const struct sc_control_msg *msg) {
    return msg->type == SC_CONTROL_MSG_TYPE_UHID_INPUT
        && msg->uhid_input.id >= SC_HID_ID_GAMEPAD_FIRST
        && msg->uhid_input.id <= SC_HID_ID_GAMEPAD_LAST
        && msg->uhid_input.size == 15;
}

bool
sc_mirror_coalesce_gamepad(struct sc_control_msg_queue *queue,
                            const struct sc_control_msg *msg) {
    if (!is_gamepad_report(msg)) return false;
    for (size_t i = queue->size; i > 0; --i) {
        struct sc_control_msg *previous =
            &queue->data[(queue->origin + i - 1) % queue->cap];
        if (!is_gamepad_report(previous)) break;
        if (previous->uhid_input.id != msg->uhid_input.id) continue;
        if (memcmp(previous->uhid_input.data + 12,
                   msg->uhid_input.data + 12, 3)) return false;
        // A fully neutral report is a safety barrier, not an old axis sample.
        static const uint8_t neutral[15] = {
            0,128,0,128,0,128,0,128,0,0,0,0,0,0,0
        };
        if (!memcmp(previous->uhid_input.data, neutral, 15)
                && memcmp(msg->uhid_input.data, neutral, 15)) return false;
        *previous = *msg;
        return true;
    }
    return false;
}

void
sc_mirror_watchdog_init(struct sc_mirror_watchdog *w, bool enabled,
                         uint64_t now) {
    memset(w, 0, sizeof(*w));
    w->enabled = enabled;
    w->started_at = w->last_frame = now;
}

void
sc_mirror_watchdog_frame(struct sc_mirror_watchdog *w, uint64_t now) {
    w->last_frame = now;
    w->seen_frame = true;
    if (w->pending) {
        w->pending = false;
        /* Avoid resetting repeatedly for intermittent low frame rates. */
        w->cooldown_until = now + 15000;
    }
}

void
sc_mirror_watchdog_request(struct sc_mirror_watchdog *w, uint64_t now) {
    w->pending = true;
    w->requested_at = now;
}

enum sc_mirror_recovery_action
sc_mirror_watchdog_check(struct sc_mirror_watchdog *w, uint64_t now,
                         bool eligible, bool interacting) {
    if (!eligible) {
        /* Losing focus, opening settings or explicit pause must not reconnect. */
        w->pending = false;
        w->cooldown_until = now + 1500;
        return SC_MIRROR_RECOVERY_NONE;
    }
    if (w->pending) {
        return now - w->requested_at >= 8000
             ? SC_MIRROR_RECOVERY_RECONNECT : SC_MIRROR_RECOVERY_NONE;
    }
    if (!w->enabled || now < w->cooldown_until) return SC_MIRROR_RECOVERY_NONE;
    if (!w->seen_frame) {
        /* Only once we are in the connected event loop, not during RSA auth. */
        return now - w->started_at >= 20000
             ? SC_MIRROR_RECOVERY_RESET : SC_MIRROR_RECOVERY_NONE;
    }
    /* Lack of change alone is normal. Require actual PC input or a held stick. */
    return interacting && now - w->last_frame >= 6000
         ? SC_MIRROR_RECOVERY_RESET : SC_MIRROR_RECOVERY_NONE;
}
