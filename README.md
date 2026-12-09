# LATCHI Mirror1.2.0 — Windows x64 / USB

Independent scrcpy5.0.1-based distribution with a native Win32 launcher, local fullscreen/fit/cover/stretch and floating color controls, plus safe PC-UHID input handling. **Not an official Genymobile release.** This version responds to the owner's severe1.1stutter report; no universal-phone smoothness is claimed.

[Arabic startup guide](README-AR.md) · [Changes](CHANGELOG-1.2.0.md) · [Performance evidence/limits](PERFORMANCE-1.2.0.md) · [Build](BUILD.md)

## Start

Extract the **entire** versioned ZIP into a fresh folder. Connect a trusted Android device over USB, allow USB debugging/RSA, keep it unlocked with its screen on, then open `LATCHI Mirror.exe`.

Use **Tous constructeurs / automatic encoder**, **Auto officiel**, and960/60/4Mfirst. Select PC-UHID if the controller is attached to the PC, or phone-direct/image-only if attached to the phone. CaptureFPS is a limit, not a promise. USB screen transport is local ADB, not Internet/cloud forwarding; wirelessADB is separately selectable.

## Conservative video restoration

- `scrcpy/app/src/decoder.c` and `.h` are **byte-identical to pinned upstream**, removing our encoded-packet pruning, IDRflush and worker override. Existing upstream latest-decoded-frame rendering remains.
- No vendor encoder, D3D11renderer, one-second keyframe interval,40msaudio buffering or synthetic keep-active forced by default.
- Automatic resets/reconnects off by default;F7manual reset and explicit bounded recovery remain. New performance keys do not inherit1.1CPU/vendor/recovery settings.
- Local FPS log on by default; no uploads/telemetry/recording.
- **Comparer avec scrcpy officiel** uses a bundled **unchanged official engine** (`scrcpy-official.exe`) with the same selected workload/DLLs/server. It has standard scrcpycontrols, not LATCHIHUD/colors/cover extensions. Compare sequentially on the same hardware, not two concurrent sessions.

F6releasePCinput ·F7manual video reset ·F8panel ·F9fit/crop/stretch ·F10HUD ·F11fullscreen. Deadzone only affects PC-forwarded controllers. CPUrendering is an explicitly labelled last resort, not automatically better for weak PCs.

## Evidence and limitations

A new regression uses the actual asynchronous decoder and a deliberately blocked sink:600H.264frames/uniquePTS, all checked against sequential pixelCRCs. Restored pipeline decodes600/600without gaps; the retired policy decodes11/600under the same artificial backlog because it deliberately prunes. **Not a latency/FPS benchmark or proof of the owner's root cause.** Native/Winefunctional tests, actual shipped WindowsDLL tests, launcher argument matrix and fault supervision checks are documented in the versioned verification report.

No physical Windows/phone/OnePlus/Infinix/USB/GPU/audio/controller/game test, signing, comprehensive AVscan or universal compatibility is claimed. Hardware test by the owner remains necessary. Old1.0.0/1.1.0ZIPs/tags and upstream are unchanged.

## Source/licenses/repositories

The runnable ZIP includes full matching source/build/tests/patch under `_source/latchi-mirror/`, original notices and required dependency sources/licenses. `scrcpy-changes.patch` reconstructs our complete client from upstream a60891aea193d92e7e5c3942700eca63f9d19a5f. Android server/protocol5.0.1, ADB, runtimeDLLs and comparison engine are unchanged official artifacts.

Dedicated source project: **PRIVATE** `latchidz/LATCHI-MIRROR`; authorized public software distribution uses existing `latchidz/LATCHI-RELEASES` without changing other apps' OTA/main/latest selection. See `PUBLICATION.json` for verification state at the source snapshot; do not infer upload success from a proposed URL. Matching source is included publicly with theZIP as required by licensing even though the dedicated project is private. No operational notes, secrets, `.git`, memory or skills are included.
