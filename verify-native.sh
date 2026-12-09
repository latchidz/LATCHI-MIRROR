#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
CACHE="${MIRROR_BUILD_CACHE:-$ROOT/../.cache/latchi-mirror}"
BUILD="$CACHE/native-test"
mkdir -p "$CACHE/verification"
if [[ ! -f "$BUILD/build.ninja" ]]; then
    meson setup "$BUILD" "$ROOT/scrcpy" --buildtype=debug -Dcompile_server=false \
        -Dportable=true -Dv4l2=false -Dvaapi=false
fi
ninja -C "$BUILD" -j2
meson test -C "$BUILD" --print-errorlogs
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software \
    "$BUILD/app/scrcpy" --mirror-self-test
mapfile -t objects < <(find "$BUILD/app/scrcpy.p" -name '*.o' ! -name 'src_main.c.o' | sort)
gcc -std=gnu11 -O0 -g -D_GNU_SOURCE -I "$BUILD/app" -I "$ROOT/scrcpy/app/src" \
    $(pkg-config --cflags sdl3 libavformat libavcodec libavutil libswresample libusb-1.0) \
    "$ROOT/scrcpy/app/tests/test_mirror_screen.c" "${objects[@]}" \
    $(pkg-config --libs sdl3 libavformat libavcodec libavutil libswresample libusb-1.0) \
    -lm -o "$CACHE/verification/test_screen_native"
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software \
    SCRCPY_ICON_DIR="$ROOT/scrcpy/app/data" "$CACHE/verification/test_screen_native"

gcc -std=gnu11 -O0 -g -D_GNU_SOURCE -I "$BUILD/app" -I "$ROOT/scrcpy/app/src" \
    $(pkg-config --cflags sdl3 libavformat libavcodec libavutil libswresample libusb-1.0) \
    "$ROOT/scrcpy/app/tests/test_mirror_input.c" "${objects[@]}" \
    $(pkg-config --libs sdl3 libavformat libavcodec libavutil libswresample libusb-1.0) \
    -lm -o "$CACHE/verification/test_input_native"
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software \
    SCRCPY_ICON_DIR="$ROOT/scrcpy/app/data" "$CACHE/verification/test_input_native"

gcc -std=gnu11 -O0 -g -D_GNU_SOURCE -I "$BUILD/app" -I "$ROOT/scrcpy/app/src" \
    $(pkg-config --cflags sdl3 libavformat libavcodec libavutil libswresample libusb-1.0) \
    "$ROOT/scrcpy/app/tests/test_mirror_decoder.c" "${objects[@]}" \
    $(pkg-config --libs sdl3 libavformat libavcodec libavutil libswresample libusb-1.0) \
    -lm -o "$CACHE/verification/test_decoder_native"
LATCHI_LATENCY_GUARD=1 "$CACHE/verification/test_decoder_native" \
    "$ROOT/scrcpy/app/tests/fixtures/latchi-h264-recovery.bin"
