#!/usr/bin/env python3
"""Audit the intentionally tiny display-only difference from pinned official scrcpy.
Uses the full upstream SHA256 map shipped in UPSTREAM.json. For independent
provenance compare the recorded commit/tree with Genymobile/scrcpy itself.
No downloads, private data or credentials are accessed.
"""
from pathlib import Path
import hashlib, json
ROOT=Path(__file__).resolve().parent
MODIFIED=['app/meson.build','app/scrcpy-windows.rc','app/src/screen.c','app/src/screen.h']
ADDED=['app/src/latchi_panel.c','app/src/latchi_panel.h','app/tests/test_latchi_panel.c','app/tests/test_latchi_screen_gamepad.c']
def audit():
    info=json.loads((ROOT/'UPSTREAM.json').read_text())
    assert info['upstream_commit']=='a60891aea193d92e7e5c3942700eca63f9d19a5f'
    assert info['upstream_tree']=='eb740a30415199219479610728420ebcfd8a9064'
    assert info['modified_original_files']==MODIFIED
    assert info['added_files_in_upstream_tree']==ADDED
    expected=info['official_sha256'];assert len(expected)==387
    actual={str(f.relative_to(ROOT/'scrcpy')):hashlib.sha256(f.read_bytes()).hexdigest()
            for f in (ROOT/'scrcpy').rglob('*') if f.is_file()}
    missing=sorted(set(expected)-set(actual));extra=sorted(set(actual)-set(expected))
    changed=sorted(k for k in expected if k in actual and actual[k]!=expected[k])
    if missing or extra!=ADDED or changed!=MODIFIED:
        raise SystemExit(f'UPSTREAM SCOPE FAILED: missing={missing}, extra={extra}, changed={changed}')
    assert all(not p.is_symlink() for p in (ROOT/'scrcpy').rglob('*'))
    return {'original_files':len(expected),'byte_identical_original_files':len(expected)-len(changed),
            'modified':changed,'added':extra,'backend_gamepad_audio_server_original':True}
if __name__=='__main__':
    print(json.dumps(audit(),indent=2))
    print('PASS: all 383 other original files are byte-identical; only four display/build/resource originals changed.')
