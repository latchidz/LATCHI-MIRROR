/* LATCHI Mirror 1.1.0 modifications, Apache-2.0; see LATCHI-CHANGES.md. */
#ifndef SCRCPY_H
#define SCRCPY_H

#include "common.h"

#include "options.h"

enum scrcpy_exit_code {
    // Normal program termination
    SCRCPY_EXIT_SUCCESS,

    // No connection could be established
    SCRCPY_EXIT_FAILURE,

    // Device was disconnected while running
    SCRCPY_EXIT_DISCONNECTED,
    // LATCHI: renderer/decoder stalled, caller may rebuild the session safely.
    SCRCPY_EXIT_MIRROR_RECOVER = 75,
};

enum scrcpy_exit_code
scrcpy(struct scrcpy_options *options);

#endif
