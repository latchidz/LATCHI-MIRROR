# LATCHI Mirror Original Edition 1.0.0

A minimal **Windows Intel/AMD x64** distribution based on official **scrcpy 5.0.1**. This is the first release of LATCHI's new Original series, **not an official Genymobile release**.

## Download / use

[Direct ZIP download](https://github.com/latchidz/LATCHI-RELEASES/releases/download/latchi-mirror-original-v1.0.0/LATCHI-Mirror-Original-Windows-x64-v1.0.0.zip)

Extract the entire ZIP into a new folder, connect one USB-debugging-authorized phone and a PC-recognized gamepad, and open **LATCHI Mirror.exe**. Prefer a wired PC gamepad too if you want to remove that Bluetooth link. The floating sliders icon at the upper right opens **Fit / Fill / Stretch / Fullscreen**. Fill visually crops; Stretch distorts. No old settings are imported.

[الدليل العربي](README-AR.md) · [Build](BUILD.md) · [Upstream record](UPSTREAM.json) · [Licenses](THIRD-PARTY-NOTICES.txt)

## Deliberately small scope

- Floating display controls only: native SDL overlay, GPU display geometry, original fullscreen function. No pixel readback, overlay timer or additional runtime UI library.
- **Unmodified** official capture/server, video/audio decoder, queues, codec choice/defaults, keyboard/mouse/gamepad input and UHID implementation.
- Stock `--gamepad=uhid` forwards PC gamepads over the USB/ADB connection as Android HID controllers (stock Xbox 360 identity). It is not a custom controller driver or a touch mapper.
- Tiny native x64 launcher sets only `--select-usb`, `--gamepad=uhid` and a window title. No forced encoder, codec, renderer, decoder, size, FPS, bitrate, audio buffer, synthetic keep-awake, deadzone or old recovery profiles.
- Official server, ADB and DLLs are redistributed byte-identically with notices and matching LGPL source. The client/launcher are x64; the original official Google ADB helpers remain x86, as in upstream's win64 ZIP. There is no separate 32-bit application edition.

The original engine/protocol remains **5.0.1**, including `scrcpy.exe --version`; the LATCHI product version is **1.0.0**. There is one current Original-series package. Old custom LATCHI versions are superseded; source history and tags are retained rather than rewritten.

## Compatibility and test limits

Android must allow UHID, Windows/SDL must recognize the PC controller, and the target app must support Android gamepads. **GameHub and physical phone/controller/USB behavior have not been tested here.** No universal compatibility, measured latency improvement, zero latency, all-phone smoothness, anti-cheat bypass, root/ROM workaround, digital signature or AV certification is claimed.

Software tests cover the original unit suites, display geometry/hit testing/fullscreen, and a virtual SDL gamepad through the actual unchanged input-manager/UHID/controller queue path. Wine is not physical Windows/GPU certification. See `VERIFICATION.json` in the release and `release/` in the source for executed checks.

Local failure log: `%LOCALAPPDATA%\LATCHI\MirrorOriginal\last-session.log` (may include a phone serial; no automatic upload). Direct `scrcpy.exe` still accepts its official CLI. For isolation only, `scrcpy.exe --select-usb --gamepad=disabled` tests mirroring without PC-gamepad forwarding.

## Source / independence

Official baseline: <https://github.com/Genymobile/scrcpy>, tag `v5.0.1`, commit `a60891aea193d92e7e5c3942700eca63f9d19a5f`. `UPSTREAM.json` records every original file hash. Four original files are changed (screen integration/header, build list, Windows product resource); four files are added in the upstream tree (display helper/header and two independent tests). All original authors/notices are retained.

Apache-2.0 for scrcpy and new LATCHI code. Dependencies retain their own licenses. Full corresponding client/launcher/build source and LGPL archives accompany the binary ZIP. No affiliation with or endorsement by Genymobile, Microsoft, Google, phone makers or GameHub is implied.
