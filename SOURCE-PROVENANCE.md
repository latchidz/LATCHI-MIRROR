# LATCHI Mirror 1.2.0 source provenance

- Official base: https://github.com/Genymobile/scrcpy, **v5.0.1**,
  commit `a60891aea193d92e7e5c3942700eca63f9d19a5f`.
- Historical1.0.0 modified client: `5c381c1e0e8e18244c6a29c3b5b232367496ed44`.
  That exact commit object and original upstream history remain reachable.
- Standalone project packaging baseline:
  `93288e32d92733a742f1f3cebf73d57d55832407`. It moved the complete client under
  `scrcpy/` and added launcher/build/license/provenance files;1.1.0 updates this
  same project, not a new unrelated repository.
- **Current complete standalone source commit is recorded in the delivered
  root `MANIFEST.json` and external versioned ZIP receipt.** It is not embedded
  into its own tracked source files, which would be self-referential.
- `scrcpy-changes.patch` is the COMPLETE binary-safe difference from the pinned
  upstream tree to the current `scrcpy/` subtree, not just the delta from1.0.0.
  It applies from a pristine upstream root with `git apply`. Patch reapplication
  and byte-for-byte equality of the reconstructed client are release checks.
- `_source/latchi-mirror/` in the ZIP exports the full tracked standalone source,
  including launcher/test fixtures/build scripts/notices and unchanged Android
  source. No `.git`, private notes, credentials, tool caches or Wine prefixes.
- Dependency source tarballs remain under that source tree's
  `third-party/sources/`, once only (FFmpeg9.0.2,libusb1.0.30,dav1d1.5.4).
  Their original notices and pinned URLs/hashes are retained. The unmodified
  SDL3.4.18 source URL/hash is in `prepare_sdk.py`; zlib and Google component
  aggregate notices are under `licenses/`.
- `prepare_sdk.py` pins/verifies official archive/server and exact public ABI
  source headers, generating import libraries from verified Windows DLL
  exports. It does not pretend that Debian's native FFmpeg DLLs are ABI-matched.
- Only the Windows client and launcher are newly built for1.1.0. Android server,
  protocol version5.0.1,ADB and media DLLs are unmodified verified official
  assets. The native and Windows tests intentionally use different native ABI
  versions; shipped DLL tests run with the actual Windows runtime.
- Original1.0.0 ZIP is preserved separately: **25,881,518bytes**, SHA256
  `f962cf6ad47a367800f3d0d95bc0ad64ae02aa869207c97886ce7a40ca724a17`.
  Its old receipts stay under `release/v1.0.0-*`; they are NOT1.1.0 test evidence.
- Full current test counts/limitations: `release/v1.1.0-verification.json` and
  root `VERIFICATION.json` in the runnable ZIP. Only sanitized summaries are
  distributed, not machine environment dumps or operational/session logs.
- No changes are pushed to Genymobile/scrcpy. Private publication to
  `latchidz/LATCHI-MIRROR` is now verified: all450 source files matched Git blobs,
  both1.1.0 and original1.0.0 assets were re-downloaded and SHA256-verified.
  Verified1.1.0 source is `1b46482549038dc764735a06b8f6f982c16da701`, immutable
  tag `mirror-v1.1.0`. Later main-branch publication-metadata commits do not
  change that tag or the delivered ZIP. ZIP-internal publication-false fields
  truthfully describe the earlier packaging snapshot; current proof is in
  `PUBLICATION.json`. No credentials or private inventory/notes are published.

Source/build verification is not a physical OnePlus or Windows certification,
not a measured latency improvement, and not release signing.


##1.2.0conservative update

The source commit in the current ZIP is the authoritative1.2snapshot. The1.1tag/source and earlier publication proof above remain historical, not1.2test evidence. `release/v1.2.0-verification.json` contains current checks. The current `decoder.c`/`.h` exactly match upstreama60891a; the catch-up helper is test-only and no longer linked. The comparison executable is original official `scrcpy.exe` renamed `scrcpy-official.exe` without byte changes (SHA25664bcee493d9243dab1e84093928014348738e31f3225e67558210e6b6cfb9cd6). Android server/protocol/runtime DLLs/ADB remain the same. No official upstream writes.1.2source/publication fields at packaging time are marked pending until verified externally; prior1.1publication remains complete.


###1.2.0publication subsequently verified

Immutable tested source `2e4ed1f3d2d9743780bc9f40709521736fe4ce69`, tag `mirror-v1.2.0`; private source454paths/blobIDs/modes all matched. All4private release assets and2public assets were independently downloaded and hash-verified. PublicZIP:https://github.com/latchidz/LATCHI-RELEASES/releases/download/latchi-mirror-v1.2.0/LATCHI-Mirror-Windows-x64-v1.2.0.zip . ZIP26,639,623bytes/SHA256`98f00c2b6271f2c916e6d07775b06d9f97bd91b8a0524f0388a0347678ba9c77`. The source repository stays private. Old1.0/1.1assets/tags unchanged; public-channelOTA/main/global-latest unchanged. This subsequent metadata-only main update does not alter the immutable tag orZIP; its internal pending-publication fields record the earlier packaging state truthfully. No hardware performance certification follows from publication.


Packaging-tool follow-up on main: the release gate now relies on the current actual600-frame decoder test rather than a field added by the optional historical1.1reproduction. This is a packaging-only reproducibility correction, not a new application binary. The immutable1.2tag/ZIP are untouched; build-win64.sh from that tag remains sufficient to rebuild the matching application. For repackaging from freshly generated verifier reports, use the current main packaging helper or remove only the optional historical-receipt assertion. Never overwrite an already-published versioned ZIP/tag.
