# LATCHI Mirror 1.1.0 — OnePlus / gamepad stability update

Independent modified scrcpy distribution, **not endorsed** by Genymobile,
OnePlus or Qualcomm. Windows Intel/AMD x64 client and launcher. Android protocol,
server and media DLLs remain the verified unmodified **scrcpy 5.0.1** assets.

## Changed in this update

- Detect available H.264 encoders on the actual connected phone. Prefer
  `c2.qti.avc.encoder`, then `OMX.qcom.video.encoder.avc` **only when listed**.
  Otherwise retain Android's default. Do not assume every Chinese/global
  OnePlus variant has the same SoC or encoder name.
- Keep the physical display ON for the OnePlus PC-control preset, using
  temporary upstream stay-awake / keep-active features rather than screen-off
  capture. No rooting, firmware flashing, unlocking, permission-monitoring
  change, global ADB restart or permanent power-setting script.
- Explicit PC-gamepad UHID, phone-connected gamepad mirror-only, and
  keyboard/mouse-only modes. Phone-connected mode uses `--no-control`, without
  the incompatible stay-awake / keep-active / no-mouse-hover flags. It never
  attempts to neutralize a physical gamepad connected directly to the phone.
- Idempotent gamepad ownership and HID slot allocation. Direct, deduplicated
  startup synchronization happens AFTER the server wait, which may consume
  SDL3's initial notifications. Repeated add/remove notifications do not open
  multiple handles or leak slots. No synthetic SDL2-style duplicate add queue.
- Configurable scaled axial deadzone, default12%, options0/8/12/18/24%; trigger
  noise below3% becomes zero. No input-buffer timer added. Full stick range is
  retained. This is not a repair for defective controller hardware.
- Full neutral HID reports on focus loss, minimize, pause, opening settings,
  device removal and F6. Forwarded keyboard/mouse/touch states are released too.
  Previously held axes/buttons must recenter/release before rearming.
- Preserve HID reports, key transitions and touch down/up/cancel when the
  controller queue exceeds its old soft limit. Coalesce only unsent full
  gamepad reports with unchanged button/hat state, across no lifecycle or
  other control barriers; complete neutral reports are also barriers. This is
  intentionally NOT blanket event dropping. The reliable-event queue still
  has no hard global size bound if the transport is indefinitely blocked.
- Connected-video watchdog: a static image alone never triggers recovery.
  No frames for6s with actual forwarded PC interaction requests RESET_VIDEO
  after neutralizing PC inputs. No returned frame within8s requests an orderly
  session rebuild. Initial connected/no-first-frame grace is20s. Focus loss,
  settings and pause suspend this detector; a15s cooldown avoids flapping.
- F7 requests the unchanged upstream RESET_VIDEO control operation. Mirror-only
  mode has no control socket, so F7 requests a session rebuild instead.
- Decoder errors and failed frame upload/render/present request recovery rather
  than leaving a silently frozen window. Remove the continuous-resize event
  watcher BEFORE destroying display resources, preventing destroy-time callbacks
  into freed rendering state.
- Native launcher supervises at most3 retries after the first run. Fallback
  isolates hardware decoding, then uses OpenGL/software decode and a listed
  alternate encoder, finally low-resolution640/30 CPU rendering and automatic
  encoder. Cable disconnection retries do not blame/switch encoder immediately.
- A connected-device identity in LOCAL logs pins automatic retries to that same
  serial; do not automatically select a different newly plugged phone. No retry
  if identity is unknown. Known authorization/permission failures stop visibly.
- External supervisor detects its own unresponsive visible client window via
  bounded Windows message probes (8s startup grace;2s polling;150ms probe).
  After8s unresponsiveness it has already requested WM_CLOSE, then may terminate
  **only its owned client process** and rebuild within the same retry limit.
  It does not kill ADB, a game, another client, or phone processes. A recovery is
  visibly disruptive and may lose the current game input, not seamless.
- Keep all1.0.0 fit/crop/stretch, live colors, hideable HUD and safe-IDR catch-up
  behavior. F6/F7 key-up events are consumed, not injected into the phone.

## Validation

Full native suite, actual client-object screen/input harnesses, real synthetic
H.264 decoding with pixel CRCs, standalone safety tests, ASan/UBSan safety test,
launcher argument/encoder/identity/policy tests, Unicode/spaces child launch,
and isolated Wine fault-injection scenarios (normal exit, repeated failure,
permission rejection, exception exit, genuinely unpumped hung Win32 window,
recovery disabled and phone-direct mode). Fault engines exist ONLY in the
verification cache, never in the deliverable. See VERIFICATION.json for counts.

**Not verified:** physical Windows, actual OnePlus or any Chinese/global ROM,
real phone USB/Wi-Fi/audio/controller/thermal behavior, real GPU/D3D11VA,
comparative latency/speed, signing or antivirus certification. Wine's requested
D3D11 renderer fails here and the tested fallback is OpenGL, not physical D3D11.
An OS/firmware capture fault, game restriction or damaged cable/controller may
remain. No all-versions compatibility, zero-latency or crash-free guarantee.

The original1.0.0 deliverable is preserved separately, not silently replaced.
Full changed source, test code, dependency notices and LGPL source are included.
