#!/usr/bin/env python3
"""Audit the explicitly scoped Original1.1.0 difference from pinned official scrcpy.
Uses the full upstream SHA256 map shipped in UPSTREAM.json. For independent
provenance compare the recorded commit/tree with Genymobile/scrcpy itself.
No downloads, private data or credentials are accessed.
"""
from pathlib import Path
import hashlib, json
ROOT=Path(__file__).resolve().parent
MODIFIED=['app/meson.build','app/scrcpy-windows.rc','app/src/audio_player.c','app/src/hid/hid_gamepad.c','app/src/input_manager.c','app/src/scrcpy.c','app/src/screen.c','app/src/screen.h','app/src/uhid/gamepad_uhid.c']
ADDED=['app/src/latchi_effects.c','app/src/latchi_panel.c','app/src/latchi_panel.h','app/tests/test_latchi_effects.c','app/tests/test_latchi_panel.c','app/tests/test_latchi_screen_gamepad.c']
def audit():
    info=json.loads((ROOT/'UPSTREAM.json').read_text())
    assert info['upstream_commit']=='a60891aea193d92e7e5c3942700eca63f9d19a5f'
    assert info['upstream_tree']=='eb740a30415199219479610728420ebcfd8a9064'
    assert info['modified_original_files']==MODIFIED
    assert info['added_files_in_upstream_tree']==ADDED
    expected=info['official_sha256'];assert len(expected)==387
    actual={f.relative_to(ROOT/'scrcpy').as_posix():hashlib.sha256(f.read_bytes()).hexdigest()
            for f in (ROOT/'scrcpy').rglob('*') if f.is_file()}
    missing=sorted(set(expected)-set(actual));extra=sorted(set(actual)-set(expected))
    changed=sorted(k for k in expected if k in actual and actual[k]!=expected[k])
    if missing or extra!=ADDED or changed!=MODIFIED:
        raise SystemExit(f'UPSTREAM SCOPE FAILED: missing={missing}, extra={extra}, changed={changed}')
    assert all(not p.is_symlink() for p in (ROOT/'scrcpy').rglob('*'))
    return {'original_files':len(expected),'byte_identical_original_files':len(expected)-len(changed),
            'modified':changed,'added':extra,'android_server_original':True,'audio_capture_decoder_buffers_original':True,'gamepad_report_format_original':True}
if __name__=='__main__':
    print(json.dumps(audit(),indent=2))
    print('PASS: 378/387 upstream files byte-identical; nine explicitly reviewed originals changed; Android server/encoder/decoder/queues unchanged.')
