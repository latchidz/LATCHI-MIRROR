# Build / verify Original Edition 1.0.0

The application is Windows Intel/AMD x64 only. The scrcpy engine/protocol stays **5.0.1**; do not replace `scrcpy/meson.build`'s version with the LATCHI product version.

## Tools

Debian/Ubuntu host: Python3, Git, GCC/G++, MinGW-w64 x86-64 GCC/G++, `mingw-w64-tools` (`gendef`), Meson, Ninja, pkg-config. Native tests need SDL3>=3.2, FFmpeg and libusb development packages. Windows software tests additionally need Wine64, Xvfb and an X11 window manager (e.g. Openbox). None of these is a physical Windows/Android/USB test or a signing service.

Run from the project root:

```sh
python3 prepare_sdk.py
bash build-win64.sh
python3 verify-upstream.py
```

Default generated directory: `$HOME/.cache/latchi-mirror-original`. Override with an absolute `MIRROR_BUILD_CACHE` path. SDK preparation SHA256-verifies pinned official runtime and dependency sources, uses exact source headers, and generates MinGW import libraries from the verified official DLL exports. The app itself does not fetch the SDK or dependencies. The official server is prebuilt/unmodified. The original Google ADB helpers are x86 as supplied in upstream win64; the launcher, client and multimedia DLLs are x64.

## Regression tests

Start an isolated X11 display **with a window manager** via your process manager, e.g. Xvfb on `:99`, then Openbox with `DISPLAY=:99`. Fullscreen cannot be certified by a bare unmanaged Xvfb display.

```sh
DISPLAY=:99 python3 verify-software.py native --report "$HOME/native-original.json"
DISPLAY=:99 python3 verify-software.py windows --report "$HOME/windows-original.json"
```

The native command runs the 12 unchanged official suites, new display-only unit tests and an integrated synthetic-frame/virtual-SDL-gamepad test. Native libraries differ from the shipped ABI. The Windows command links the harness against the **production Windows objects**, uses the same `NDEBUG` ABI as release structs, and executes with adjacent exact official DLLs, no WINEPATH. Assertions in our tests use an always-active CHECK macro. Harnesses/fixtures stay in cache and are never installed as the app.

Coverage: Fit/Fill/Stretch/fullscreen, aspect geometry and pointer hit testing; official CLI defaults with only USB/UHID/title flags; stock SDL -> input_manager -> UHID -> controller create, axis/button/release/remove reports and serialization. No custom controller code is linked. These tests do not prove Android permissions, GameHub recognition, real device performance, audio output or end-to-end latency.

The new panel is independently suitable for ASan/UBSan; compile `scrcpy/app/tests/test_latchi_panel.c` with `scrcpy/app/src/latchi_panel.c`, native SDL flags and generated app config using `-fsanitize=address,undefined`. Do not report a sanitizer PASS unless actually run.

## Audit and package

- `UPSTREAM.json` pins all original file SHA256 values. `verify-upstream.py` requires 383 byte-identical original files and the exact four display/build/resource changes plus four helper/test additions. No original backend, gamepad, audio or server file may differ.
- `scrcpy-changes.patch` is the complete text patch against official source, applied from the scrcpy directory using `git apply` or `patch -p1`. The package gate reapplies it to a fresh official Git archive and verifies the entire resulting tree.
- `release/original-v1.0.0-verification.json` records actual successful tests, binary hashes, runtime provenance and a build-input digest. Do not reuse old-version evidence.
- Select source paths explicitly when committing; never include credentials, local test logs/caches or private workspace notes. Preserve history/tags and push non-force to the existing project repository.
- `python3 package-release.py` requires a clean committed tree, valid current test/binary/build-input records and full LGPL source/notices. It creates one deterministic ZIP and external checksum. Fixed ZIP timestamps are not build-date evidence.
- Fresh-extract the final ZIP to a new Unicode/spaces path in a **new** Wine prefix without WINEPATH; verify every file and matching source blob, launcher self-check/child launch, real client CLI and actual production-object display/gamepad harness with the extracted DLLs. Recheck if any byte changes.
- Publication is a separate authorized step: one current Original-series ZIP in the existing release hub, `make_latest=false` to preserve unrelated application latest selection. Verify an anonymous full download against SHA256 before retiring old Mirror distributions. Never change repository visibility or unrelated OTA/main files.

## Test limits

No physical Windows/phone/USB/GPU/audio/gamepad/GameHub device was connected. A Wine pass is not real-driver certification. No universal smoothness, measured latency improvement, zero latency, anti-cheat bypass, root/ROM workaround, digital signature or antivirus clearance is claimed.
