# OnePlus / Qualcomm compatibility notes

## Evidence used, not a diagnosis of the owner's phone

- An upstream report describes freezing on a OnePlus running ColorOS15 and
  Android15, including discussion of physical screen-off capture. A report is
  not proof that every freeze has that cause. Our preset therefore avoids
  screen-off capture instead of claiming a universal firmware fix.
  [1](https://github.com/Genymobile/scrcpy/issues/6022)
- Upstream video documentation provides encoder enumeration/selection and notes
  that a default encoder can fail; H.264 favors latency, while resolution
  reduction can reduce work. Our launcher queries the actual device rather
  than hardcoding a chip-specific encoder for every OnePlus.
  [2](https://github.com/Genymobile/scrcpy/blob/master/doc/video.md)
- Upstream gamepad documentation recommends UHID for PC-connected gamepads and
  documents Windows AOA/mirroring limitations. UHID is used, not an AOA driver
  replacement or game protection bypass.
  [3](https://github.com/Genymobile/scrcpy/blob/master/doc/gamepad.md)
- OnePlus' official Nord5 specification lists Snapdragon8s Gen3 and OxygenOS15.
  This confirms that combination exists; it does **not** identify the owner's
  precise phone, prove its regional firmware, or certify our application.
  [4](https://www.oneplus.com/global/nord-5/specs)
- Upstream device documentation describes temporary stay-awake/keep-active and
  physical screen-off behavior. We keep the physical screen on in the PC-control
  preset. Mirror-only disables control, so its phone wakefulness is manual.
  [5](https://github.com/Genymobile/scrcpy/blob/master/doc/device.md)

## Implementation decisions based on the delivered source audit

The old source allowed duplicate HID allocation for a repeated SDL gamepad add,
forwarded raw stick offsets, lacked a focus-loss full-neutral path, and allowed
release-bearing control messages to be discarded above a soft queue limit.
These are concrete source-level weaknesses, **not** a remotely verified root
cause of any particular phone/game crash. The update fixes them and tests the
actual C/SDL/UHID/controller path with virtual gamepads.

Simply deleting the startup enumeration would be wrong too: the server wait
consumes SDL events before input-manager setup. The update therefore performs
one direct idempotent sync after connection, and still deduplicates later SDL3
notifications. A regression test consumes the initial add event before setup
and verifies that a pre-connected gamepad is nevertheless registered once.

A stalled video source and a hung Windows UI need different recovery paths.
The former uses the existing RESET_VIDEO protocol plus a bounded session
rebuild; the latter is detected by the external native launcher. Neither can
guarantee a phone firmware or GPU kernel driver will recover. No new Android
server, root operation, ROM flash or security-setting modification is required.

## Expected configuration

- Default: H.264,960px longest edge,60fps cap,4Mb/s,video buffer0,USB,12% deadzone,
  OnePlus capability query, PC gamepad UHID, D3D11 plus auto hardware decode.
- Low-end PC: reduce to640/30 if overloaded. Software decode/CPU rendering are
  compatibility fallbacks and can be slower; they are not marketed as free speed.
- Controller connected directly to phone: select phone/image-only to avoid
  duplicate injection. PC deadzone and F6 cannot alter that physical connection.
- Keep the phone unlocked with the physical screen on; if firmware refuses
  control or a game refuses virtual gamepads, use phone-connected input.
- Automatic retries are pinned to the connected device identity and stop after
  three. No identity means no unattended retargeting to another phone.

No physical OnePlus, Chinese/global firmware matrix, USB, real controller,
thermal, audio or end-to-end latency test was available for this release.
