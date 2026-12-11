#!/usr/bin/env bash
# Windows x64 fixture builds + optional Wine execution. No production fake ADB.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
CACHE="${MIRROR_BUILD_CACHE:-$HOME/.cache/latchi-mirror-original}"
T="$CACHE/launcher-flow-tools";mkdir -p "$T" "$T/scenario"
FLAGS=(-std=c++17 -O2 -g -Wall -Wextra -Werror -municode -static -static-libgcc -static-libstdc++)
x86_64-w64-mingw32-g++ "$ROOT/launcher/tests/fake_backend.cpp" "${FLAGS[@]}" -o "$T/fake_backend.exe"
x86_64-w64-mingw32-g++ "$ROOT/launcher/tests/test_launcher_flow.cpp" "${FLAGS[@]}" -lshell32 -lcomctl32 -lgdi32 -ladvapi32 -o "$T/test_launcher_flow.exe"
x86_64-w64-mingw32-g++ "$ROOT/launcher/test_connection.cpp" -std=c++17 -O2 -Wall -Wextra -Werror -static -static-libgcc -static-libstdc++ -o "$T/test_connection.exe"
cp "$T/fake_backend.exe" "$T/scenario/adb.exe";cp "$T/fake_backend.exe" "$T/scenario/scrcpy.exe"
if [[ "${1:-}" != --build-only ]]; then
 WINE="${WINE:-/usr/lib/wine/wine64}"
 "$WINE" "$T/test_connection.exe"
 "$WINE" "$T/test_launcher_flow.exe" "Z:${T//\//\\}\\scenario"
fi
