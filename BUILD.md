# Build and verify Original 1.1.0

Target: Windows 10/11 **Intel/AMD x64**. Build host: Linux with MinGW-w64; tests use native Linux and a **real Windows GitHub-hosted runner**. No account secrets are needed to build. The public-repository standard `ubuntu-24.04` / `windows-2022` runners are used, not paid larger/GPU runners. No cache service or publishing credentials; temporary artifacts expire after one day. Artifact quotas still apply; no paid settings are enabled by this project.

## Pinned provenance

Official scrcpy **5.0.1**, commit `a60891aea193d92e7e5c3942700eca63f9d19a5f`, tree `eb740a30415199219479610728420ebcfd8a9064`. Product 1.1.0 is an independent edition number, not a changed Android protocol. `UPSTREAM.json` contains all 387 original file hashes. `verify-upstream.py` allows exactly nine modified originals and six new source/tests. **378/387 originals are byte-identical**, including the entire Android server, capture/decoder/media-queue implementation. Audio changes are informational logs only; controller changes are startup ordering/deduplication and queued-packet diagnostics, not report remapping.

`scrcpy-changes.patch` reconstructs the entire modified scrcpy source from that pinned upstream tree. The launcher, database, icon, installer and build tools are separate under their own paths. `launcher/CONTROLLER-DB.json` pins the additional unmodified zlib-licensed mapping database. All old source/tags remain recoverable; historical 1.0.0 test reports in `source/release/` are not 1.1.0 success evidence.

`prepare_sdk.py` checks SHA-256 before preparing exact FFmpeg **9.0.2**, SDL **3.4.18**, libusb **1.0.30**, official Windows runtime/server **5.0.1**. Official runtime archive hash: `b12a2c4ee8be317422451fc7dcf8ee20a71b5ea7ef9ad73ddd825a25316227a5`; server hash: `764eb6f79811d5211fe9df341120882ba9994c7a61b897d7bf3fb662e53bc536`. Import libraries are generated from those DLL exports; the distributed DLLs/ADB/server are not recompiled or modified. LGPL corresponding FFmpeg/libusb/dav1d source archives and original build recipes/notices are retained. DLLs remain dynamically linked/replaceable.

## Linux build

Install MinGW gcc/g++, binutils/mingw tools (`gendef`), Meson, Ninja, pkg-config, Python 3.12+, NSIS, SDL3/FFmpeg/libusb native development packages, Xvfb/Openbox/xauth. For Ubuntu 24.04 without SDL3, the workflow shows how to compile the same pinned SDL source to a local prefix. Native FFmpeg headers must meet upstream `scrcpy/app/meson.build` minimums.

```sh
export MIRROR_BUILD_CACHE="$HOME/.cache/latchi-mirror-original"
python3 prepare_sdk.py
python3 verify-upstream.py
./build-win64.sh
# Use an existing X display WITH a window manager, or xvfb-run + Openbox.
python3 verify-software.py native --report "$MIRROR_BUILD_CACHE/native.json"
./test-launcher.sh --build-only
python3 verify-software.py windows --build-only --report "$MIRROR_BUILD_CACHE/windows-compiled-only.json"
# Working tree must be explicitly reviewed and committed, not blind git add.
python3 stage-release.py --native-report "$MIRROR_BUILD_CACHE/native.json"
./build-installer.sh
```

Production and tests use matching `NDEBUG`, `_FILE_OFFSET_BITS=64`, `_WIN32_WINNT=0x0600` / `WINVER=0x0600` ABI definitions. Active `CHECK` assertions are not compiled out. Build inputs are hashed into test receipts; stale receipts/binaries, unsafe source paths or credential-like material stop staging. Staging applies the patch to a fresh archived official tree and compares every byte; it also checks every official runtime hash and PE x64 machine identifier. NSIS packages all runtime/source/licenses, per-user shortcuts and an explicit-file-list uninstaller; it does not erase directories recursively on removal.

Optional Linux-hosted Wine checks (not native Windows certification): set a fresh `WINEPREFIX`, `WINEARCH=win64`, an X display/window manager, then run `verify-software.py windows` and `test-launcher.sh`. A Wine64-only setup cannot execute the upstream x86 ADB helpers/NSIS stub; native Windows CI exercises them. Wine menu/helper warnings must not be misreported as application success or physical-device tests. `package-release.py` / `verify-package.py` are intentionally blocked historical ZIP entrypoints; recover their old implementation from `mirror-original-v1.0.0` to audit that historical deliverable.

## Actual GitHub Actions verification

`.github/workflows/windows-x64.yml` has immutable action commit pins, read-only repo permissions, no saved checkout credentials, no publishing secret, no paid runner and no automatic retirement. Main pushes/manual dispatch:

1. Audit pinned upstream and hash-checked SDK; compile the Windows x64 application.
2. Run 12 unchanged official Linux suites, **3,695 panel**, **52 display-effect** and **292 integrated screen/controller** checks, plus **3,141 connection-policy** checks. ASan/UBSan/leak scope is panel + policy, not all of scrcpy/SDL.
3. Build (but honestly do not claim execution of) Windows production-object harnesses and test-only fake backends; stage committed source and produce Setup.
4. On the standard Windows runner, install that **exact Setup** into a new Unicode/spaces path, hash every delivered file/source, execute the real client/help, original ADB version, launcher quoting/adjacent-child/UI, virtual controller diagnostic, actual display/controller harnesses and connection policy.
5. Run the **real session manager** against explicitly labelled **fake** adjacent ADB/client processes in a dedicated test directory: USB loss → saved same-phone TLS route + mDNS port refresh → verified USB priority → intentional close. Mismatched identities, absent preparation, cancellation and wrong-device selection are checked. Fake binaries are never installer runtime files.
6. Verify shortcuts/uninstall registration, rehash delivered files after execution, uninstall and verify unknown files/local settings survive. Write `native-windows-verification.json` with installer hash/source commit. This report is separate from internal `VERIFICATION.json`, which correctly says the subsequent Windows installation check was pending when the installer was built.

The release adds `CI-VERIFICATION.json` recording the completed run/jobs and exact artifact hashes, plus the Windows receipt and `SHA256SUMS-Original-v1.1.0.txt`. Check these against the public Actions run and source tag. An internal receipt or passing virtual controller is **not** a physical phone/GPU/USB/HDMI/Wi-Fi/GameHub/latency result, code signature or antivirus clearance. No seamless handoff or universal compatibility claim is made.
