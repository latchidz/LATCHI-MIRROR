/* LATCHI Mirror modifications, Apache-2.0. */
#ifndef SC_MIRROR_LATENCY_H
#define SC_MIRROR_LATENCY_H
#include <stdbool.h>
#include <stddef.h>
#include <libavcodec/packet.h>
struct sc_decoder_queue;
bool sc_mirror_h264_is_idr(const AVPacket *packet);
/* ARCHIVED REGRESSION UTILITY ONLY: not linked into the1.2.0 client.
 * Caller holds the decoder mutex. Never removes dependent packets mid-GOP,
 * never crosses a pending resize/session marker, and never touches audio.
 * Returns the number of stale H.264 packets released at a new keyframe.
 * This is catch-up, not a promise of a hard queue bound or zero latency.
 */
size_t sc_mirror_latency_prune(struct sc_decoder_queue *queue,
                               bool enabled, bool is_h264_video,
                               const AVPacket *incoming);
#endif
