# LATCHI Mirror Original 1.1.0 — Windows x64 Setup

Independent, Apache-2.0 scrcpy-based Android mirroring client for **Windows 10/11 Intel/AMD x64**. This updates Original 1.0.0 in the same repository; it does not incorporate the older custom media pipeline. [العربية](README-AR.md) · [Build / verification](BUILD.md).

## Install

Download **LATCHI-Mirror-Original-Windows-x64-v1.1.0-Setup.exe** from the [existing release hub](https://github.com/latchidz/LATCHI-RELEASES/releases/tag/latchi-mirror-original-v1.1.0). Check its SHA-256 against the release's checksum. Run Setup normally; no ZIP extraction, administrator rights or separate multimedia/C++ runtime installation is required. Default location: `%LOCALAPPDATA%\Programs\LATCHI Mirror Original`. Start-menu/desktop shortcuts and an uninstaller are included.

The installer is **unsigned**; no signing, antivirus clearance or universal hardware certification is claimed. Windows may display a reputation warning. Do not disable antivirus or Android security. OEM USB drivers, if Windows needs them, are phone/vendor-specific and are not silently installed. Windows ARM and 32-bit applications are not delivery targets; upstream ADB uses its original x86 helper binaries on Windows x64.

## First USB session

1. Connect the phone by USB, enable Android developer options/USB debugging, unlock it, and accept this PC's debugging authorization.
2. Connect the controller to **the PC** (a cable is often simplest). Windows `joy.cpl` should detect it.
3. Open **LATCHI Mirror**, click **Actualiser**, explicitly choose your authorized phone, then **DÉMARRER**. Multiple attached devices are not interchangeable.
4. The floating sliders button opens the PC controls. **PLEIN ÉCRAN** automatically stretches/deforms the image to the whole display. Exiting fullscreen restores the normal windowed aspect/letterboxing; scrcpy's normal fullscreen shortcut still works.
5. Closing the video window is an intentional stop and does **not** cause an automatic relaunch.

Capture resolution, bitrate/FPS, encoders, decoding, audio capture and all audio/video/input queue settings retain the pinned official defaults. No phone-side profiles are forced.

## Prepare automatic Wi-Fi recovery BEFORE unplugging

Same LAN is necessary but **does not authorize wireless ADB**. This version supports preauthorized **secure Android 11+ wireless debugging**. Actual Android release/API is read from the phone; no firmware/model version is assumed.

1. Keep the selected, authorized USB phone connected and stop any running mirror session while preparing.
2. On Android open **Developer options → Wireless debugging**. Enable it on a trusted private network.
3. If this PC is not paired, choose **Pair device with pairing code** on Android. In LATCHI enter its **pairing IPv4:port** and temporary six-digit code; click **Appairer**. The code is sent through stdin, not stored in settings/logs/command-line arguments.
4. Return to Android's main Wireless debugging screen. Enter its **connection IPv4:port** in LATCHI's `Connexion` field. **Pairing and connection ports differ.** Click **Valider Wi-Fi (USB)**.
5. Only a **PRÊT** result confirms that both routes expose the same stable hardware identity and that the connection is a TLS wireless-debugging service. An unreadable/mismatched identity is refused, not guessed. Private IPv4 addresses only; IPv6-only or public-endpoint networks are not supported here.
6. Leave automatic fallback checked, then start. USB has priority. If USB disappears, the manager restarts the client on the already validated same-phone wireless route. If that same phone's USB returns, the manager restarts on USB again. It never chooses another attached phone as a substitute.

**This is reconnection, not continuous transport handoff.** Video, audio and virtual controller may disconnect for seconds. No subsecond timing or uninterrupted continuity is promised. mDNS can refresh the connection port for the saved TLS service; if discovery is blocked, the IP/port changes without a matching service, authorization is lost, Wi-Fi sleeps, or Android restricts debugging, reconnect USB and validate again. Recovery waits up to 120 seconds and can be cancelled. No `adb tcpip 5555`, root, firewall changes, shared `adb kill-server`, indiscriminate disconnect, or ROM/security workaround is performed. Disable wireless debugging on the phone when no longer wanted; uninstalling the PC program does not revoke Android's pairing.

## Controller: know which layer fails

- Startup gamepad initialization now occurs after the server wait; synthetic duplicate startup events are removed. Repeated add notifications cannot allocate duplicate SDL opens/HID slots. This fixes a reproducible software defect; **it is not proof of the owner's physical root cause**.
- A pinned, zlib-licensed [SDL GameControllerDB](launcher/CONTROLLER-DB.json) supplements standard mappings. Unknown/proprietary controller modes can still require vendor support or a suitable mapping.
- Click **Tester manette / Android**, including during a session. Move sticks/press buttons for five seconds. It writes a **local** diagnostic with PC/SDL mapping and event totals, the detected Android version, and read-only `dumpsys input` output for the explicitly selected/active phone. No button values are recorded.
- In the session log, `UHID_CREATE queued` / `First ... UHID_INPUT queued` establish only the PC→control-queue layer, **not Android acknowledgment**. Android should expose the upstream virtual **Microsoft X-Box 360 Pad (045e:028e)**. Kernel permissions/UHID support and the game's own controller support remain required. GameHub, proprietary features and all phone firmware are not universally supported. No anti-cheat/security bypass is included.

## Cheap optional PC display operations — OFF on every new client

The floating menu contains independent switches and an **ORIGINAL / DÉSACTIVER LES EFFETS** bypass:

- **Pixels nets (rétro):** nearest-neighbor scaling, for pixel art. It intentionally looks blockier; it is not recovered native resolution or a general super-resolution algorithm.
- **Éclat SDR +6%:** one optional additive display pass for a small SDR brightness gain. It may clip highlights. No extra framebuffer, CPU pixel readback or shader package is allocated. Unsupported/software renderers automatically refuse it and retain the original draw.

No FSR/AI reconstruction, native-detail recovery, HDR-from-SDR, interpolation or frame generation is claimed or presented as a fake switch. These operations may not improve a particular game/TV; turn them off if performance or appearance worsens. GPU model/VRAM/HDR support are not invented from a reported “128 MB Intel” description.

## Phone → PC → HDMI TV audio

The original phone capture and **SDL3 logical system-default playback** are retained. Use **Sortie son Windows** to select the TV/HDMI output in Windows; the logical default is allowed to follow the OS. Local logs record the audio driver and output-device changes. No device, codec or queue is pinned to the PC speakers. A protected app may refuse audio capture. **The earlier HDMI symptom has not been physically reproduced or assigned a demonstrated cause**; no new audio engine or unverified “HDMI fixed” claim is made.

## Privacy, removal and evidence

No telemetry or automatic diagnostic upload. Local files in `%LOCALAPPDATA%\LATCHI\MirrorOriginal` include `settings.ini`, `last-session.log`, `diagnostics.log`; they can contain phone serials, network addresses and device names. Review before sharing. Pairing codes are not retained. Uninstall removes only the listed application files/shortcuts/registry keys; it preserves these local settings/logs and unknown files added to the install folder. It does not delete phones' content, old portable folders or other projects.

- `MANIFEST.json`, `SHA256SUMS.txt`, `VERIFICATION.json` accompany installed files.
- The release's **native-windows-verification.json** and **CI-VERIFICATION.json** bind the exact installer hash to the completed Actions run. Internal build evidence alone is not a native-Windows or physical-device claim.
- Source, full scrcpy patch, notices, LGPL corresponding dependency archives and reproducible instructions are installed in `source/` / `licenses/` and retained in Git history.
- The standard public-repository GitHub Actions workflow builds on Ubuntu and tests installation/real binaries on a standard Windows runner. Synthetic controller/video and fake-ADB process tests are labelled. No actual owner phone, physical controller, HDMI TV, weak Intel GPU, Wi-Fi continuity, GameHub or end-to-end latency is certified.
