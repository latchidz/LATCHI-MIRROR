# Performance investigation — what is known vs unknown

## User evidence

The owner tried LATCHI Mirror1.1.0 and reported very choppy mirroring and delay. Official scrcpy had worked very well on an Infinix phone. No simultaneous trace, exact current phone/ROM/build, matching old scrcpy version or matched same-device run was supplied. Prior native/Wine test passes were functional checks, not evidence of real-phone performance. The1.2.0 changes address our own avoidable divergences first.

## Transport

Launcher defaults to `--select-usb` unless an explicit serial is entered. USB/ADB mirroring does not require Internet or a cloud service. ADB TCP/IP is a separate explicit transport; an IP:port serial can select it. Capture and video encoding still happen on the phone; transport, decoding and rendering can each bottleneck independently. A cable alone does not identify which stage is slow. A game's online latency is not the same measurement as video latency.

## Source-level differences removed

|1.1 behavior |1.2 default |
|---|---|
| Prune decoder queue at an incoming IDR when8+encoded packets are pending; then flush decoder | Exact upstream decoder/queue; no production prune/flush |
| Force2–4slice workers based on host core count | Upstream context/threading policy |
| Discover and prefer qti/qcom encoders as default OnePlus mode | Android default; vendor probe is advanced opt-in |
| Force Direct3D11 renderer | SDL/upstream auto; explicit comparison modes available |
| ForceI-frame interval1second and audio buffer40ms | Official defaults |
| Enable interaction-aware automatic resets/restarts | Off by default; manualF7 or deliberate opt-in |
| Reuse old renderer/vendor/recovery preferences | New1.2 performance keys; old keys preserved but not read |

Exact upstream file hashes, SHA256:

- `scrcpy/app/src/decoder.c`:acd23607e6a35025ca24ea5272595c82f5cac9fbb40c8be81c993c088828a3c5
- `scrcpy/app/src/decoder.h`:c984e10dcbd5b7c5944d51c1d9206ae221b481a3496a5e0949b430b0c04a1d2b

## Controlled regression, NOT a speed benchmark

`tests/test_mirror_decoder.c` uses the actual asynchronous decoder and a frame-sink gate. Decode frame0, block its sink, enqueue the remaining599packets, then release the gate. All600frames derive from the same60-frameH.264 fixture repeated with unique PTS; every decoded pixel CRC is compared to an independent sequential FFmpeg decoder.

-1.1decoder: **11/600frames**,10remaining queued packets before release,589discarded by its deliberate catch-up policy. The11decoded frames have correct pixels, but10PTS positions differ from sequential order because the middle frames were skipped.
-1.2upstream-restored decoder: **600/600frames**,599pending before release, **zeroPTS gaps**, all pixel CRCs correct.
- Repeated using native FFmpeg and the exact distributed Windows FFmpeg DLLs under Wine.

This proves the removed policy can skip many frames when the decoder queue is artificially behind. It does **not** prove such a backlog occurred on the owner's phone, that decoding all600is always the lowest-latency choice, or any numerical end-to-end improvement. The upstream screen still intentionally keeps the newest decoded frame instead of queueing every render. If the PC cannot decode fast enough, lower capture workload or a working hardware decoder is still necessary.

## On-owner-device next step

1. Extract1.2in a new folder, use default Auto/960/60/4M, same cable/port/phone/scene, phone unlocked and screen on.
2. Compare LATCHI and the **unchanged included official5.0.1** with the launcher button, sequentially, same settings. No claim that5.0.1is the older Infinix-tested release.
3. If necessary, isolate audio off, D3D11/software decoding, OpenGL/software decoding, and finally640/30with CPU rendering as a last resort. Change only one thing per run.
4. Keep each local `last-session.log` before the next run overwrites it. Renderer/interop/encoder and displayed/skipped FPS are evidence, not transport capture or absolute input latency. No remote upload is performed.

A small video buffer can smooth irregular arrivals but adds delay; it is not forced. ADB burst mode is experimental and was not enabled; no global ADB server termination, USB driver replacement, ROM change, anti-cheat bypass or undocumented phone setting is performed.

## Boundaries

No actual phone, physical Windows GPU/driver, cable, audio device, controller/game or hardware encoder is attached to this build environment. No all-phone compatibility, crash-free behavior, universal OnePlus CN/Global cure, zero latency, signed binary or full antivirus clearance is asserted. UI/key/queue/fault tests cannot replace these measurements. Source and old releases are preserved for rollback.
