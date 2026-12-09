# LATCHI Mirror 1.1.0 modification notice

Independent modified distribution, **not an official or endorsed Genymobile,
OnePlus or Qualcomm release**. Original copyright and license notices remain.
New LATCHI modifications are Apache-2.0.

Base: Genymobile/scrcpy `v5.0.1`, commit
`a60891aea193d92e7e5c3942700eca63f9d19a5f` (Apache-2.0).
Android server and protocol version5.0.1 are **unchanged**. Do not change the
Meson protocol version simply to match the LATCHI Windows product version.

## Retained from1.0.0

Renderer-local floating controls and saved RGB/brightness preferences;
fit/centered-fill-crop/stretch geometry; hidden HUD; F8/F9/F10/F11/Escape;
software-decoder slice-only threading capped at4 workers; renderer-creation
fallback; explicit offline demo and pixel diagnostic. H.264 catch-up requires
an actual IDR and keyframe flag,8 pending packets and no pending geometry/session
marker; the decoder thread flushes itself. No arbitrary reference-frame dropping
or audio catch-up. Upstream already provides low-delay/hardware decoding and
latest-frame display; these are not inventions of this distribution.

## Added/fixed in1.1.0

- `mirror_safety.[ch]`: scaled deadzones, safe full-report coalescing with
  button/hat/lifecycle/neutral barriers, and interaction-aware video watchdog.
- `input_manager`, HID/UHID/AOA and gamepad processor: idempotent device ownership,
  direct post-connection startup sync, duplicate-ID protection, unchanged-report
  suppression, explicit neutral/release and recenter/release-before-rearm.
- Controller/message path preserves HID and key/touch transition reports beyond
  the old soft limit; normal exit permits a bounded100ms flush. This is not a
  hard protected-event queue cap or transport-send timeout.
- Screen/event loop: F6 release,F7 existing RESET_VIDEO, focus/settings/pause
  safety, stalled-video timeout, decode/upload/present failures requesting bounded
  recovery with exit75. Remove event watcher before destroying render resources.
- Source-based actual-input regression tests, including startup-event consumption,
  duplicate/hotplug cases, drift,5,000 axes,full queue,focus/pause/F6/F7/key/mouse.
- Windows product metadata1.1.0; native/UI/codec/integration tests updated.

The separate Win32 launcher under `../launcher/` probes real H.264 encoders for
OnePlus CN/global variants, separates PC-UHID from phone-direct mirror-only and
keyboard-only modes, and limits retries to3 after the first run. Device identity
pins unattended retries to the same phone. A bounded external Windows message
probe can recover its **owned unresponsive client only**, not kill ADB or a game.
The verifier-only fault engine is source, never the distributed client binary.

See `../CHANGELOG-1.1.0.md`, `../ONEPLUS-COMPATIBILITY.md` and `../BUILD.md` for
exact policy, reproduction and limitations. Full modified source, applicable
LGPL dependency sources/licenses and checksums are supplied in the main package.

No physical phone, Windows/GPU/USB/audio/controller/game test or comparative
latency measurement was available. Wine's D3D11 creation failed; software and
OpenGL-fallback paths passed. No all-firmware guarantee, zero latency or claim
that every freeze/crash is cured. See the sanitized verification summary.


## LATCHI Mirror1.2.0 — video restoration after owner stutter report

- Restore decoder.c/h to exact pinned upstream; remove production packet-pruning/flush/forced-worker modifications. Keep the old latency helper only in explicit regression tests.
- Add actual asynchronous600-frameH.264burst/PTS/pixelCRC regression. Retain input-safety/HUD/fullscreen/geometry/colors changes; no Android server/protocol edits.
- Launcher defaults now generic/auto, without forced vendor encoder, D3D11renderer, one-second keyframes,40msaudio buffer or synthetic keep-active. Automatic resets/reconnects opt-in only; obsolete1.1performance preferences no longer read.
- Unmodified official5.0.1comparison engine, localFPSlogs and120actual launcher-parser checks. No universal compatibility/latency claim; hardware testing still required.
