#!/usr/bin/env python3
"""Stage committed Original1.1.0 source + verified runtime + honest build evidence.
No publication, credentials, retirement, installer execution or moving latest.
"""
from pathlib import Path
import argparse, importlib.util, io, json, os, shutil, subprocess, tarfile, tempfile
import release_tools as rt
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--native-report',type=Path,required=True)
p.add_argument('--wine-report',type=Path)
a=p.parse_args()
ROOT=rt.ROOT;CACHE=Path(os.environ.get('MIRROR_BUILD_CACHE',str(Path.home()/'.cache/latchi-mirror-original')))
PACK=CACHE/'package'/rt.TOP;STAGE=CACHE/'stage'/rt.TOP

def git(*args):return subprocess.check_output(['git','-C',str(ROOT),*args])
assert not git('status','--porcelain=v1','--untracked-files=all').strip(),'Explicitly review and commit source before staging'
commit=git('rev-parse','HEAD').decode().strip();names=[n for n in git('ls-files','-z').decode().split('\0') if n]
for n in names:
    f=ROOT/n;assert f.is_file() and not f.is_symlink(),n;rt.safe_file(n,f.read_bytes())
spec=importlib.util.spec_from_file_location('audit',ROOT/'verify-upstream.py');audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit);scope=audit.audit()
# Independently verify every resulting upstream file against the full patch.
with tempfile.TemporaryDirectory(prefix='patch-roundtrip-',dir=CACHE) as td:
    td=Path(td)
    with tarfile.open(fileobj=io.BytesIO(git('archive',rt.UPSTREAM))) as t:t.extractall(td,filter='data')
    subprocess.run(['git','apply','--check',str(ROOT/'scrcpy-changes.patch')],cwd=td,check=True)
    subprocess.run(['git','apply',str(ROOT/'scrcpy-changes.patch')],cwd=td,check=True)
    assert {str(f.relative_to(td)):rt.file_sha(f) for f in td.rglob('*') if f.is_file()}=={str(f.relative_to(ROOT/'scrcpy')):rt.file_sha(f) for f in (ROOT/'scrcpy').rglob('*') if f.is_file()}
original=CACHE/'official/scrcpy-win64-v5.0.1'
assert rt.file_sha(CACHE/'scrcpy-win64-v5.0.1.zip')=='b12a2c4ee8be317422451fc7dcf8ee20a71b5ea7ef9ad73ddd825a25316227a5'
for n in rt.RUNTIME:assert rt.file_sha(PACK/n)==rt.file_sha(original/n),'Changed official runtime '+n
assert rt.file_sha(PACK/'scrcpy-server')=='764eb6f79811d5211fe9df341120882ba9994c7a61b897d7bf3fb662e53bc536'
for n in ['scrcpy.exe','LATCHI Mirror.exe','controller-check.exe']:
    imports=subprocess.check_output(['x86_64-w64-mingw32-objdump','-p',str(PACK/n)],text=True).lower()
    assert not any(x in imports for x in ['dll name: libwinpthread','dll name: libgcc_s','dll name: libstdc++']),'Missing standalone compiler runtime dependency '+n
    data=(PACK/n).read_bytes();pe=int.from_bytes(data[60:64],'little');assert data[:2]==b'MZ' and data[pe:pe+4]==b'PE\0\0' and int.from_bytes(data[pe+4:pe+6],'little')==0x8664,n
native=json.loads(a.native_report.read_text());assert native['version']==rt.VERSION and native['build_inputs_digest']==rt.input_digest(),'Stale native test report'
counts={r['name']:r.get('checks',0) for r in native['results']};assert counts['panel']>=3695 and counts['effects']>=52 and counts['screen_gamepad']>=292
assert all(r['result']=='PASS' for r in native['results'])
evidence={'native_linux':native}
if a.wine_report:
    wine=json.loads(a.wine_report.read_text());assert wine['version']==rt.VERSION and wine['build_inputs_digest']==rt.input_digest(),'Stale Wine report'
    for n,h in wine['binary_sha256'].items():assert rt.file_sha(PACK/n)==h,'Stale Windows binary evidence '+n
    assert all(r['result']=='PASS' for r in wine['results']);evidence['windows_wine64']=wine
# STAGE is a generated, fixed-purpose cache directory, never arbitrary user data.
assert STAGE.parent==CACHE/'stage'
if STAGE.exists():shutil.rmtree(STAGE)
STAGE.mkdir(parents=True)
def put(name,data):
    rt.safe_file(name,data);f=STAGE/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(data)
for n in rt.RUNTIME+rt.EXTRAS+['scrcpy.exe','LATCHI Mirror.exe']:put(n,(PACK/n).read_bytes())
for n in ['README.md','README-AR.md','BUILD.md','START-HERE.html','THIRD-PARTY-NOTICES.txt','UPSTREAM.json']:put(n,(ROOT/n).read_bytes())
put('LICENSE.txt',(ROOT/'LICENSE').read_bytes())
for f in (ROOT/'licenses').iterdir():
    if f.is_file():put('licenses/'+f.name,f.read_bytes())
source={}
for n in names:
    data=(ROOT/n).read_bytes();source[n]=rt.sha(data);put('source/'+n,data)
manifest={'product':'LATCHI Mirror Original','version':rt.VERSION,'source_commit':commit,'source_tag':rt.SOURCE_TAG,
          'upstream_commit':rt.UPSTREAM,'source_files':source,'original_runtime_files':{n:rt.file_sha(PACK/n) for n in rt.RUNTIME},
          'application_binaries':{n:rt.file_sha(PACK/n) for n in ['scrcpy.exe','LATCHI Mirror.exe','controller-check.exe']},
          'upstream_scope':scope,'build_inputs_digest':rt.input_digest(),'target':'Windows 10/11 Intel/AMD x64'}
put('MANIFEST.json',rt.dump(manifest).encode())
verification={'version':rt.VERSION,'source_commit':commit,'build_inputs_digest':rt.input_digest(),'tests':evidence,
              'native_windows_install_verification':'PENDING: separate exact-installer-hash native-windows-verification.json from Windows Actions job',
              'physical_hardware_tested':False,'GameHub_tested':False,'end_to_end_latency_measured':False,
              'limits':['synthetic video/controller only','fake-ADB process tests are not real Wi-Fi/USB tests','no owner HDMI/Intel GPU/phone/physical controller test','unsigned installer; no universal compatibility or AV certification']}
put('VERIFICATION.json',rt.dump(verification).encode())
files={str(f.relative_to(STAGE)):rt.file_sha(f) for f in STAGE.rglob('*') if f.is_file()}
put('SHA256SUMS.txt',''.join(h+'  '+n+'\n' for n,h in sorted(files.items())).encode())
# Safe, explicit uninstall script; preserve unknown additions and local settings.
def nsis_path(s):
    assert '"' not in s and '$' not in s and '\n' not in s
    return s.replace('/','\\')
allfiles=sorted(str(f.relative_to(STAGE)) for f in STAGE.rglob('*') if f.is_file())
dirs=sorted({str(f.parent.relative_to(STAGE)) for f in STAGE.rglob('*') if f.is_file() and f.parent!=STAGE},key=lambda s:(s.count('/'),s),reverse=True)
# Include ancestor directories even when they have no direct files.
for f in STAGE.rglob('*'):
    if f.is_dir():dirs.append(str(f.relative_to(STAGE)))
dirs=sorted(set(dirs),key=lambda s:(s.count('/'),s),reverse=True)
remove=CACHE/'stage/remove-owned-files.nsh';remove.write_text('\n'.join(['Delete "$INSTDIR\\'+nsis_path(n)+'"' for n in allfiles]+['RMDir "$INSTDIR\\'+nsis_path(n)+'"' for n in dirs])+'\n')
receipt={'version':rt.VERSION,'source_commit':commit,'stage':str(STAGE),'files':len(allfiles),'source_files':len(source),'hashes':len(files),'upstream_scope':scope,'physical_hardware_tested':False}
(CACHE/'stage/stage-receipt.json').write_text(rt.dump(receipt));print(rt.dump(receipt))
