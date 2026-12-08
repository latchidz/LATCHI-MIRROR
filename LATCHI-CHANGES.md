# LATCHI Mirror 1.0.0 modification notice

This is an independent modified distribution, **not an official Genymobile
release**. Original upstream copyright/license notices are retained.

Base: Genymobile/scrcpy `v5.0.1`, commit
`a60891aea193d92e7e5c3942700eca63f9d19a5f` (Apache-2.0).

Modified client files are marked and supplied in full. New `mirror_*` modules
implement renderer-local floating controls, saved brightness/RGB preferences,
fit/fill/stretch geometry, safe H.264 IDR catch-up, renderer creation fallback,
and an explicitly offline UI diagnostic. Integration changes affect the screen,
decoder, CLI crop mode, Windows metadata and build/test lists. Software decode
threading is slice-only with a conservative worker cap. The server/protocol
version and Android source are unchanged. The external native Win32 launcher
and reproducible cross-build scripts are under `../launcher` and the parent
source directory in the delivered package.

Original scrcpy already provides low-delay decoding, optional hardware decoding
and a latest-frame display buffer. These are retained upstream features, not
new inventions or performance measurements of this distribution.

No arbitrary reference-frame dropping: catch-up requires an actual H.264 IDR,
a keyframe flag, at least8 pending packets and no queued geometry/session marker.
The decoder-thread flush is tested against actual synthetic H.264 streams.
This does not impose a hard queue bound, guarantee zero latency, or establish
that this distribution is universally faster than stock scrcpy.

Main package includes full modified source, LGPL dependency source tarballs,
licenses and explicit verification limitations. No physical phone, Windows
hardware, USB capture/audio or actual latency measurement was available.

New LATCHI modifications are licensed under Apache-2.0. See LICENSE and the
root distribution's THIRD-PARTY-NOTICES.txt for dependency terms.
