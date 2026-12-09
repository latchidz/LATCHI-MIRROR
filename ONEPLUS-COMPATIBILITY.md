# OnePlus / Infinix / other Android —1.2.0 compatibility notes

The owner reported1.1stutter and had previously used official scrcpy successfully on Infinix. This is a real regression report, not disproved by functional tests. Current phone model/ROM, exact earlier scrcpy version and a matched on-device trace are not established. No universal CN/Global or brand-based cure is claimed.

## Default policy

- USB/ADB, phone unlocked and screen on, ordinary authorization only.
- Phone/Android chooses theH.264encoder automatically. Do not infer an encoder from a marketing SoC name. Advanced Qualcomm mode may explicitly probe and try only reportedqti/qcom names; disabled by default.
- Exact upstream decoder files/queue, no encoded-packet dropping/flush or forced slice worker override.
- SDL/upstream auto renderer and hardware decode; no forcedD3D11, one-second keyframe interval,40msaudio buffer, stay-awake or synthetic keep-active input.
- Automatic reset/reconnect off by default. F7manual reset is disruptive, not a speed setting. Optional recovery remains bounded to3retries and the identified serial; no globalADBserver kill or unrelated phone/process termination.
-1.2performance preferences ignore1.1forced renderer/vendor/recovery keys, without deleting the old configuration.

## Controlled comparison

Use **Comparer avec scrcpy officiel** after closing theLATCHIwindow, samephone/PC/cable/port/scene/workload. It runs the original officialscrcpy5.0.1binary with same bundledDLLs/server and selected resolution/FPS/bitrate/audio/input/renderer. It is not necessarily the older Infinix-tested release. Original mode has noLATCHIHUD/colors/cover/F7extensions.

If still choppy, isolate audiooff, D3D11+software decoding, OpenGL+software decoding, then lower workload640/30. FullCPUrendering is last resort and may be slower. Save local logs for each run; redact serial/model before sharing. No diagnosis follows merely from a cable being plugged in or a low FPSvalue on an unchanging screen.

Do not alterROM, security/anti-cheat protections, phone drivers or undocumented settings to pass these tests. ControllerPCUHID and phone-direct/image-only are separate: PCdeadzone/release handling cannot modify a controller attached to the phone. Software tests cover our report/queue handling, not physical delivery or game mapping.

See `PERFORMANCE-1.2.0.md` for actual synthetic regression evidence and limits. No physical device, firmware,WindowsGPU/audio/game certification or zero-latency claim.
