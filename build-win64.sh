#!/usr/bin/env bash
# Native x64 client/launcher. Product1.0.0; Android protocol remains5.0.1.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
CACHE="${MIRROR_BUILD_CACHE:-$HOME/.cache/latchi-mirror-original}"
export MIRROR_BUILD_CACHE="$CACHE"
[[ -f "$CACHE/sdk/sdk-receipt.json" ]] || python3 "$ROOT/prepare_sdk.py"
export PKG_CONFIG_LIBDIR="$CACHE/sdk/lib/pkgconfig"
unset PKG_CONFIG_PATH
if [[ ! -f "$CACHE/win64/build.ninja" ]]; then
 meson setup "$CACHE/win64" "$ROOT/scrcpy" --cross-file "$ROOT/cross-win64.ini" \
  --buildtype=release --strip -Db_lto=true -Dportable=true -Dcompile_server=false \
  -Dv4l2=false -Dvaapi=false -Dc_args="-O2 -fno-ident" -Dc_link_args="-static-libgcc"
fi
ninja -C "$CACHE/win64" -j2
PKG="$CACHE/package/LATCHI-Mirror-Original-x64"
mkdir -p "$PKG"
for f in SDL3.dll avcodec-63.dll avformat-63.dll avutil-61.dll swresample-7.dll \
 libusb-1.0.dll adb.exe AdbWinApi.dll AdbWinUsbApi.dll scrcpy-server scrcpy.png disconnected.png; do
 cp "$CACHE/official/scrcpy-win64-v5.0.1/$f" "$PKG/$f"
done
cp "$CACHE/win64/app/scrcpy.exe" "$PKG/scrcpy.exe"
x86_64-w64-mingw32-strip "$PKG/scrcpy.exe"
x86_64-w64-mingw32-windres "$ROOT/launcher/launcher.rc" -I "$ROOT/launcher" -O coff -o "$CACHE/launcher-resource.o"
x86_64-w64-mingw32-g++ "$ROOT/launcher/launcher.cpp" "$CACHE/launcher-resource.o" \
 -std=c++17 -O2 -Wall -Wextra -Werror -municode -mwindows -static-libgcc -static-libstdc++ \
 -Wl,--dynamicbase,--nxcompat -lshell32 -o "$PKG/LATCHI Mirror.exe"
x86_64-w64-mingw32-strip "$PKG/LATCHI Mirror.exe"
printf '\nOriginal Edition1.0.0 native x64 package built: %s\n' "$PKG"
