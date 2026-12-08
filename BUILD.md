# Build LATCHI Mirror 1.0.0 — Intel/AMD Windows x64 only

This is a genuine modified scrcpy 5.0.1 client plus a native Win32 launcher.
The Android server and runtime dependency DLLs are unmodified official assets.
The server protocol version intentionally stays **5.0.1**. Do not arbitrarily
change the Meson version: it must match the bundled Android server.

## Layout

```
latchi-mirror/
  scrcpy/              # complete modified upstream tree; no .git in the ZIP
  launcher/            # native Win32 C++ source, icon, manifest, resource
  build-win64.sh
  cross-win64.ini
  prepare_sdk.py
  verify-native.sh
  README-AR.md
  BUILD.md
```

The delivered runtime folder contains the runnable Windows files. Its `_source/`
directory is not needed to run the app. No upload, repository account, API key,
phone token, service or paid CI is necessary.

## Rebuild on Debian/Ubuntu Linux x86-64

Tested with Debian13, GCC/MinGW14, Meson1.7, Ninja1.12, Python3.13, CMake3.31.
A modern Python with safe `tarfile` data filtering is required (3.12+ recommended).

```
sudo apt-get install gcc-mingw-w64-x86-64 g++-mingw-w64-x86-64 \
    mingw-w64-tools meson ninja-build pkg-config nasm make
cd latchi-mirror
python3 prepare_sdk.py
bash build-win64.sh
```

The default build cache is `../.cache/latchi-mirror`; override it with the
`MIRROR_BUILD_CACHE` environment variable if desired. The executable and runtime
files are staged under `$MIRROR_BUILD_CACHE/package/LATCHI-Mirror-x64` (or the
default cache). Copy the Arabic guide, notices and licenses from the delivered
runtime if preparing a new distribution. Building is not release signing.

### Exact ABI and dependency provenance

`prepare_sdk.py` verifies SHA256 for the official scrcpy-win64 archive/server
and exact FFmpeg9.0.2, SDL3.4.18 and libusb1.0.30 sources. It makes import
libraries from the **actual official DLL exports**, then uses the corresponding
headers. FFmpeg is configured solely to generate target-specific public
headers, not rebuilt for distribution by this script. Release DLLs are copied
byte-for-byte, never replaced with ABI-mismatched Debian libraries. `gendef`
reads PE metadata; it does not execute the DLLs.

The package includes original LGPL source tarballs (FFmpeg, libusb) and dav1d
source. Original release dependency build scripts remain in
`scrcpy/app/deps/` and `scrcpy/release/`. To rebuild those DLLs, use those pinned
sources/scripts and their additional documented build dependencies, rather than
our minimal header/import-library preparation step. SDL's unmodified zlib-licensed
source URL/hash is pinned in `prepare_sdk.py`; its license is bundled separately.

No 32-bit client is built. Google's official platform-tools helper is x86 even
inside the official win64 runtime; this unchanged helper runs on standard
Windows x64 through WoW64. Only `adb.exe`, `AdbWinApi.dll`, `AdbWinUsbApi.dll` are
that exception. Launcher, modified scrcpy and all video/audio/USB-library DLLs
are x64. Do not mislabel every binary in the folder as x64.

## Native automated tests

```
sudo apt-get install libsdl3-dev libavformat-dev libavcodec-dev libavutil-dev \
    libswresample-dev libusb-1.0-0-dev
bash verify-native.sh
```

Debian FFmpeg7.1 is used only for native tests; the shipped Windows files use
verified FFmpeg9.0.2 DLLs. A native libx264 encoder is used to generate a synthetic
H.264 fixture for recovery testing. If unavailable, that one test returns77;
all other tests should still pass. A fixture can be supplied to the recovery
test to test decoding without an encoder. The Win64 recovery test was also run
against the actual shipped DLLs in Wine64.

Diagnostics in the actual client:

```
scrcpy.exe --version
scrcpy.exe --mirror-demo
scrcpy.exe --mirror-self-test
```

The offline demo is synthetic and explicitly not a phone connection. Readback
occurs only for diagnostic pixel comparisons/screenshots, never the live video
filter path. The screen integration test compiles against the same client
objects (excluding `main`) and exercises YUV upload, fit/crop/stretch input
mapping, live color changes, fullscreen and quit without ADB.

## Behavioral changes and limits

- Native launcher with four explicit quality/load profiles, fullscreen default,
  no visible child console, local config/logs, compatibility modes and serial.
- Renderer-local floating controls, F8/F9/F10/F11/Escape, GPU modulation when
  accelerated, brightness overlays, natural/warm/cool and nearest/linear scale.
- New `--render-fit=cover` mode with centered aspect-preserving cropping.
- Auto renderer creation fallback: selected/default → OpenGL → software.
- Slice-only software decoder threading, conservatively capped at4 workers.
- Catch-up at verified H.264 IDR boundaries if at least8 packets are pending;
  never drops arbitrary delta packets, audio, or pending geometry sessions.
  The flush executes on the decoder thread. `LATCHI_LATENCY_GUARD=0` disables it.
- No hard queue-size/latency guarantee: catch-up waits for an IDR. No claim
  these settings make an already healthy upstream pipeline universally faster.
- No actual phone, Windows hardware, USB, D3D11VA, audio or latency certification.
  Wine/SDL checks are compatibility and synthetic integration tests only.

Upstream remains untouched remotely; this package is an independent modification.
See `scrcpy/LATCHI-CHANGES.md` and the patch/source in this directory.
