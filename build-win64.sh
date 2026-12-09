#!/usr/bin/env bash
# Build only Intel/AMD Windows x64; no x86 or ARM target.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
CACHE="${MIRROR_BUILD_CACHE:-$ROOT/../.cache/latchi-mirror}"
SDK="$CACHE/sdk"
BUILD="$CACHE/win64-release"
if [[ ! -f "$SDK/sdk-receipt.json" ]]; then
    python3 "$ROOT/prepare_sdk.py"
fi
export PKG_CONFIG_LIBDIR="$SDK/lib/pkgconfig"
unset PKG_CONFIG_PATH
if [[ ! -f "$BUILD/build.ninja" ]]; then
    meson setup "$BUILD" "$ROOT/scrcpy" --cross-file "$ROOT/cross-win64.ini" \
        --buildtype=release --strip -Db_lto=true -Dportable=true \
        -Dcompile_server=false -Dv4l2=false -Dvaapi=false \
        -Dc_args="-O2 -fno-ident" -Dc_link_args="-static-libgcc"
fi
ninja -C "$BUILD" -j2
mkdir -p "$CACHE/package/LATCHI-Mirror-x64"
PKG="$CACHE/package/LATCHI-Mirror-x64"
OFFICIAL="$CACHE/official/scrcpy-win64-v5.0.1"
for f in SDL3.dll avcodec-63.dll avformat-63.dll avutil-61.dll swresample-7.dll \
         libusb-1.0.dll adb.exe AdbWinApi.dll AdbWinUsbApi.dll scrcpy-server \
         scrcpy.png disconnected.png; do
    cp "$OFFICIAL/$f" "$PKG/$f"
done
cp "$BUILD/app/scrcpy.exe" "$PKG/scrcpy.exe"
cp "$OFFICIAL/scrcpy.exe" "$PKG/scrcpy-official.exe"
x86_64-w64-mingw32-strip "$PKG/scrcpy.exe"
x86_64-w64-mingw32-windres "$ROOT/launcher/launcher.rc" \
    -I "$ROOT/launcher" -O coff -o "$CACHE/launcher-resource.o"
x86_64-w64-mingw32-g++ "$ROOT/launcher/launcher.cpp" "$CACHE/launcher-resource.o" \
    -std=c++17 -O2 -Wall -Wextra -Werror -municode -mwindows \
    -static-libgcc -static-libstdc++ -Wl,--dynamicbase,--nxcompat \
    -lcomctl32 -lshell32 -lshlwapi -lgdi32 -lole32 \
    -o "$PKG/LATCHI Mirror.exe"
x86_64-w64-mingw32-strip "$PKG/LATCHI Mirror.exe"
printf '\nBuilt x64 package staging: %s\n' "$PKG"
