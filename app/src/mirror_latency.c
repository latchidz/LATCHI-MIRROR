/* LATCHI Mirror modifications, Apache-2.0. */
#include "mirror_latency.h"
#include "decoder.h"

bool
sc_mirror_h264_is_idr(const AVPacket *p) {
    if (!p || !p->data || p->size < 4) return false;
    const uint8_t *b = p->data;
    size_t n = (size_t) p->size;
    // Android AVC normally produces Annex B, optionally SPS/PPS + IDR.
    for (size_t i = 0; i + 3 < n; ++i) {
        if (!b[i] && !b[i+1] && b[i+2] == 1
                && !(b[i+3] & 0x80) && (b[i+3] & 31) == 5) return true;
    }
    // Also accept well-formed 4-byte AVCC lengths, never arbitrary I-frames.
    for (size_t i = 0; i + 4 < n;) {
        uint32_t size = ((uint32_t)b[i] << 24) | ((uint32_t)b[i+1] << 16)
                      | ((uint32_t)b[i+2] << 8) | b[i+3];
        if (!size || size > n - i - 4) return false;
        if (!(b[i+4] & 0x80) && (b[i+4] & 31) == 5) return true;
        i += 4 + size;
    }
    return false;
}

size_t
sc_mirror_latency_prune(struct sc_decoder_queue *queue, bool enabled,
                        bool is_h264_video, const AVPacket *incoming) {
    if (!enabled || !is_h264_video || !incoming
            || !(incoming->flags & AV_PKT_FLAG_KEY)
            || sc_vecdeque_size(queue) < 8 || !sc_mirror_h264_is_idr(incoming)) {
        return 0;
    }
    for (size_t i = 0; i < queue->size; ++i) {
        size_t p = (queue->origin + i) % queue->cap;
        if (queue->data[p].type != SC_DECODER_PACKET_TYPE_AV_PACKET) {
            /* Preserve all pending stream geometry changes in order. */
            return 0;
        }
    }
    size_t dropped = queue->size;
    while (!sc_vecdeque_is_empty(queue)) {
        struct sc_decoder_packet *dp = sc_vecdeque_popref(queue);
        av_packet_free(&dp->packet);
    }
    return dropped;
}
