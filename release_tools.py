"""Small, offline release integrity helpers for LATCHI Original1.1.0."""
from pathlib import Path
import hashlib, json, re
ROOT=Path(__file__).resolve().parent
VERSION='1.1.0'
BASENAME='LATCHI-Mirror-Original-Windows-x64-v1.1.0'
TOP='LATCHI-Mirror-Original-x64'
SOURCE_TAG='mirror-original-v1.1.0'
PUBLIC_TAG='latchi-mirror-original-v1.1.0'
UPSTREAM='a60891aea193d92e7e5c3942700eca63f9d19a5f'
EXTRAS=['controller-check.exe','latchi-icon.png','gamecontrollerdb.txt']
RUNTIME=['SDL3.dll','avcodec-63.dll','avformat-63.dll','avutil-61.dll','swresample-7.dll','libusb-1.0.dll','adb.exe','AdbWinApi.dll','AdbWinUsbApi.dll','scrcpy-server','scrcpy.png','disconnected.png']
FORBIDDEN={'.git','.netrc','.env','credentials.json','work-notes','memory','skills','node_modules','.cache','__pycache__'}
SECRET=re.compile(rb'(?:gh[pousr]_[A-Za-z0-9_]{24,}|github_pat_[A-Za-z0-9_]{35,}|-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----)')
def sha(data):return hashlib.sha256(data).hexdigest()
def file_sha(p):return sha(Path(p).read_bytes())
def dump(obj):return json.dumps(obj,ensure_ascii=False,indent=2)+'\n'
def input_hashes():
    paths=[]
    for p in ROOT.rglob('*'):
        rel=p.relative_to(ROOT)
        if not p.is_file() or any(x in FORBIDDEN for x in rel.parts):continue
        if rel.parts[0] in ['launcher','installer','.github'] or str(rel).startswith('scrcpy/app/src/') or str(rel).startswith('scrcpy/app/tests/'):
            paths.append(p)
        elif len(rel.parts)==1 and (p.suffix in ['.py','.sh','.ini','.ps1'] or p.name in ['UPSTREAM.json','scrcpy-changes.patch']):paths.append(p)
        elif str(rel) in ['scrcpy/meson.build','scrcpy/meson_options.txt','scrcpy/app/meson.build','scrcpy/app/scrcpy-windows.rc','scrcpy/app/scrcpy-windows.manifest']:paths.append(p)
    return {str(p.relative_to(ROOT)):file_sha(p) for p in sorted(paths)}
def input_digest():return sha(json.dumps(input_hashes(),sort_keys=True,separators=(',',':')).encode())
def safe_file(name,data):
    p=Path(name)
    if p.is_absolute() or '\\' in name or '..' in p.parts or any(x in FORBIDDEN for x in p.parts):raise ValueError('Forbidden release path: '+name)
    if SECRET.search(data):raise ValueError('Credential-like material detected in '+name)
