/* LATCHI Mirror modifications, Apache-2.0. */
#ifndef SC_MIRROR_GEOMETRY_H
#define SC_MIRROR_GEOMETRY_H
#include <stdbool.h>
struct sc_mirror_rect { float x, y, w, h; };
enum sc_mirror_fit { SC_MIRROR_FIT, SC_MIRROR_FILL, SC_MIRROR_STRETCH };
/* Fit is letterboxed, fill is a centered crop, stretch changes aspect ratio. */
bool sc_mirror_compute_rect(float ww, float wh, float vw, float vh,
                            enum sc_mirror_fit fit, struct sc_mirror_rect *out);
#endif
