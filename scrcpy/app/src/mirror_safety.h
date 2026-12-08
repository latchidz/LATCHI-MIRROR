/* LATCHI Mirror 1.1.0 additions, Apache-2.0. */
#ifndef SC_MIRROR_SAFETY_H
#define SC_MIRROR_SAFETY_H
#include "common.h"
#include <stdbool.h>
#include <stdint.h>
#include "controller.h"

/* Stateless scaled axial deadzone: exact centre and full range, no timer. */
int16_t sc_mirror_filter_axis(int16_t value, unsigned percent);
unsigned sc_mirror_deadzone_from_env(void);

/* Only full gamepad reports with identical button/hat states may merge.
 * Never cross a create/destroy, keyboard, touch or button-edge barrier. */
bool sc_mirror_coalesce_gamepad(struct sc_control_msg_queue *queue,
                                const struct sc_control_msg *msg);

/* Main-thread-only recovery state machine. Static screens are NOT failures. */
struct sc_mirror_watchdog {
    bool enabled, seen_frame, pending;
    uint64_t started_at, last_frame, requested_at, cooldown_until;
};
enum sc_mirror_recovery_action {
    SC_MIRROR_RECOVERY_NONE,
    SC_MIRROR_RECOVERY_RESET,
    SC_MIRROR_RECOVERY_RECONNECT,
};
void sc_mirror_watchdog_init(struct sc_mirror_watchdog *w, bool enabled,
                             uint64_t now);
void sc_mirror_watchdog_frame(struct sc_mirror_watchdog *w, uint64_t now);
void sc_mirror_watchdog_request(struct sc_mirror_watchdog *w, uint64_t now);
enum sc_mirror_recovery_action
sc_mirror_watchdog_check(struct sc_mirror_watchdog *w, uint64_t now,
                         bool eligible, bool interacting);
#endif
