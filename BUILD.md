# Rebuild and verify LATCHI Mirror1.2.0 (Windows Intel/AMD x64)

All commands run from the independent project root. Upstream Android protocol stays5.0.1; do not change `scrcpy/meson.build` version to the product version. Do not run old workspace integration/repository-preparation scripts.

## Toolchain

Debian/Ubuntu build host with Python3, Git, GCC/G++, `gcc-mingw-w64-x86-64`, `g++-mingw-w64-x86-64`, `mingw-w64-tools` (`gendef`), Meson, Ninja, pkg-config, native SDL3>=3.2/FFmpeg/libusb development packages. Software Windows validation additionally needs Wine64, Xvfb and xauth. No paid build service is required. This does not sign the release.

```sh
python3 prepare_sdk.py
bash build-win64.sh
bash verify-native.sh > "$HOME/native-verification.log" 2>&1
```

Default generated paths: `../.cache/latchi-mirror/`; override with absolute `MIRROR_BUILD_CACHE`. SDK preparation downloads pinned assets, verifies SHA256, extracts source headers, generates MinGW import libraries from the actual official DLLexports and records the recipe. The released app itself does not download these dependencies or require the build host.

- Only launcher/client/comparison engine and multimediaDLLs arex64; Google ADBhelpers are unchanged from officialwin64, including anyx86 components.
- Windows builds link against the pinned official Windows ABI, not against native Debian FFmpeg. Native test ABI is deliberately separate.
- GPLcodecs are not enabled in the pinned LGPLFFmpeg DLLs; keep supplied build config, LGPLnotices and corresponding source archives.
- Main client decoder files are exact upstream; the archived `mirror_latency.c` is linked only into standalone tests, never production.

## Software validation

Run an isolated virtual display with your process manager (example `Xvfb :99 -screen 0 1600x1000x24 -nolisten tcp`), then:

```sh
DISPLAY=:99 python3 verify-windows.py
```

The verifier uses a dedicated Wineprefix. Test fixtures are compiled only into cache; fault injectors MUST NOT replace `package/LATCHI-Mirror-x64/scrcpy.exe` or be shipped. It tests both real executable CLIparsers against120actual launcher commands, versioned launcher self-checks, synthetic frames through the real screen/input pipelines, actual asynchronousH.264decode with pixelCRCs, geometry/fullscreen/colors, isolated error/retry/hung-window cases and official runtime hashes/PEarchitectures. Inspect all logs, including Wine-specific helper warnings; do not convert an emulator pass into physical-driver certification.

`verify-native.sh` runs16native suites and actual screen/input/decoder harnesses. The new decoder harness queues599packets behind a gated first frame, releases them, then checks600uniquePTS and their pixelCRCs against sequential FFmpeg. It must output `decoded=600/600` and `PTS gaps=0`; no artificial low-latency pruning is active, even if the retired environment switch is1.

For optional historical comparison, obtain the full1.1source from its preserved matching-source ZIP/tag and compile the same harness against that decoder/header plus its old latency helper, passing `--legacy`. Expected result under this deliberately extreme gate is11/600frames. This is an intentional catch-up-policy reproduction, NOT user-device performance/latency data.

Use ASan/UBSan for the standalone safety suite as described by its source. A current sanitizer log is required if the sanitized release summary says this check passed. Do not reuse an old1.1report as1.2evidence.

## Package gate

1. Review app/test/build changes and `git diff --check`; regenerate the full binary-safe patch from pinned upstream to the complete `scrcpy/`tree, including added files. Never publish private workspace notes/credentials/caches.
2. Create `release/v1.2.0-verification.json` from the actual current native/Windows/sanitizer results, binary hashes and build-input digest. It must clearly say physical-device testing isfalse.
3. Commit explicitly selected source paths (never blind `git add -A`), preserving old history/tags. The packager rejects dirty source, stale digests, stale binaries or missing/current test evidence.
4. Run:

```sh
python3 package-release.py \
  --native-log /absolute/path/to/current-native-verification.log \
  --safety-sanitizer-log /absolute/path/to/current-safety-sanitizer.log
```

The source commit is written in the ZIP'sroot `MANIFEST.json`/`VERIFICATION.json`, not into its own tracked tree. The packager reapplies the full patch to `git archive` of exact upstream and compares every path/byte; includes full tracked source/dependency sources/licenses; scans for high-confidence credentials/private paths; and writes per-file checksums plus a versioned ZIPreceipt. It uses fixed ZIPtimestamps for determinism; they are **not actual build-date evidence**.

5. Fresh-extract the finalZIP to a Unicode/spaces path in a **new** Wineprefix, with **no WINEPATH**, verify every checksum/source blob and rerun actual runtime/launcher/screen/input/decoder checks using extracted DLLs. Do not distribute a changed ZIP after these checks without repeating them.
6. If authorized, push only to the existing private `latchidz/LATCHI-MIRROR`, preserve immutable oldtags/releases, upload public software/checksum only through existing public `LATCHI-RELEASES` with `make_latest=false`, preserve unrelated OTA/main files, and verify anonymous direct-download size/hash. Publication is a separate verified operation, not something the packager fabricates.

## Limits

No connected physical Windows/Android/USB/audio/GPU/controller/game is available in the software test environment. Software tests do not establish universal smoothness, measured end-to-end latency, firmware compatibility, signing or antivirus clearance. The official comparison mode is deliberately unmodified and therefore has no LATCHIHUD/cover/custom input-safety extensions.
