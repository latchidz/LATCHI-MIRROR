# LATCHI Mirror1.2.0 — conservative upstream video path

Independent Windows x64 release, based on pinned scrcpy5.0.1. Replaces neither old immutable tags nor old ZIPs. Trigger: owner reports severe stuttering/lag in1.1.0; official scrcpy previously worked well on Infinix. No matched live comparison on the owner's current hardware is available, so the phone's root cause is **not established**.

## Removed regression risks

1. Restored `app/src/decoder.c` and `decoder.h` byte-for-byte to upstream a60891aea193d92e7e5c3942700eca63f9d19a5f. No custom encoded-packet pruning, IDR-triggered decoder flush, decoder worker-count/thread-type override, or legacy guard environment switch in the production decoder. The original display's latest-decoded-frame behavior remains upstream; this does not promise a hard bound on an overloaded decoder's queue.
2. Retired `mirror_latency.c` from the production link. Its explicit standalone tests remain as archival regression evidence, not an active optimization.
3. Generic Android-selected encoder by default. Qualcomm capability discovery/selection remains an explicit advanced opt-in, only from actual phone listings, never inferred from marketing/model names.
4. Auto renderer no longer forces Direct3D11. Upstream hardware decoding/fallback remains auto; explicit OpenGL/software and D3D11/software modes isolate driver problems. CPU renderer remains a clearly labelled last resort, not a guaranteed weak-PC optimization.
5. Removed forced one-second I-frame interval, forced40ms audio buffering and synthetic keep-active/stay-awake arguments from launcher defaults. The phone stays unlocked/on for the first comparison; no firmware/security bypass.
6. Automatic no-frame resets/reconnection disabled by default. Manual F7 and explicit opt-in bounded recovery remain. New performance preference keys ignore obsolete1.1 CPU/vendor/recovery settings, without deleting old configuration or color preferences.

## Reproducible comparison and diagnostics

- Bundled unchanged verified official engine as `scrcpy-official.exe` (SHA25664bcee493d9243dab1e84093928014348738e31f3225e67558210e6b6cfb9cd6).
- Native launcher button **Comparer avec scrcpy officiel** launches it with matching selected resolution/FPS/bitrate/audio/renderer/USB/input settings, without LATCHI-only switches. Original mode has no LATCHI HUD/colors/cover extension or custom input safety; it is deliberately original.
- Local FPS logs enabled by default. No network upload/telemetry/video recording. Keep one copy per session, redact device serial/model before sharing.
- Built-in launcher command exporter tests the exact120 real launcher combinations against both actual executable parsers, without device access. New actual asynchronous decoder regression covers burst backlog and all600PTS/pixel CRCs against sequential decoding.

## Results and limits

See `release/v1.2.0-verification.json` and packaged `VERIFICATION.json`. Native suite, real Windows DLL tests under Wine, input/UI/fullscreen/geometry/safety and bounded fault supervision tested. In a deliberately blocked600-packet synthetic test, the retired1.1 catch-up policy decoded11frames while the restored path decoded600/600, all decoded pixels matching reference. This demonstrates intentional catch-up loss under that artificial condition, **not** a59×speedup, a latency/FPS measurement, a proven user-phone cause or universal smoothness.

No physical Windows/OnePlus/Infinix/ROM/USB/audio/GPU/game testing or signing/complete antivirus scan is claimed. Android server/protocol5.0.1 and official runtime DLLs remain unchanged. Older1.0.0/1.1.0 deliverables and upstream are untouched.
