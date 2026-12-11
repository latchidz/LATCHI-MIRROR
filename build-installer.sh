#!/usr/bin/env bash
# Expects stage-release.py to have verified and staged a clean committed source.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
CACHE="${MIRROR_BUILD_CACHE:-$HOME/.cache/latchi-mirror-original}"
OUTPUT="${1:-$CACHE/installer/LATCHI-Mirror-Original-Windows-x64-v1.1.0-Setup.exe}"
[[ -f "$CACHE/stage/stage-receipt.json" ]] || { echo 'Run stage-release.py first'; exit 1; }
mkdir -p "$(dirname "$OUTPUT")"
makensis -V3 -DSTAGE="$CACHE/stage/LATCHI-Mirror-Original-x64" -DREMOVE_LIST="$CACHE/stage/remove-owned-files.nsh" -DOUTPUT="$OUTPUT" "$ROOT/installer/setup.nsi"
python3 - "$OUTPUT" <<'PY'
import hashlib,sys
from pathlib import Path
p=Path(sys.argv[1]);h=hashlib.sha256(p.read_bytes()).hexdigest();(p.parent/'SHA256SUMS-Original-v1.1.0.txt').write_text(h+'  '+p.name+'\n');print('Installer SHA256:',h,'bytes',p.stat().st_size)
PY
