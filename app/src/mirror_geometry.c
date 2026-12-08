/* LATCHI Mirror modifications, Apache-2.0. */
#include "mirror_geometry.h"
#include <math.h>
#include <stddef.h>
bool
sc_mirror_compute_rect(float ww, float wh, float vw, float vh,
                       enum sc_mirror_fit fit, struct sc_mirror_rect *out) {
    if (!out || !isfinite(ww) || !isfinite(wh) || !isfinite(vw)
            || !isfinite(vh) || ww <= 0 || wh <= 0 || vw <= 0 || vh <= 0) {
        return false;
    }
    if (fit == SC_MIRROR_STRETCH) {
        *out = (struct sc_mirror_rect) {0, 0, ww, wh};
        return true;
    }
    float sx = ww / vw, sy = wh / vh;
    float scale = fit == SC_MIRROR_FILL ? fmaxf(sx, sy) : fminf(sx, sy);
    out->w = vw * scale;
    out->h = vh * scale;
    out->x = (ww - out->w) * .5f;
    out->y = (wh - out->h) * .5f;
    return true;
}
