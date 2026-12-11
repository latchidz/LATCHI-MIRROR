#!/usr/bin/env python3
"""Create one Original1.0.0 ZIP from clean, tested committed source.
Does not publish, change visibility, overwrite a different archive, or retire files.
"""
raise SystemExit("Historical Original1.0.0 ZIP tooling. For Original1.1.0 use stage-release.py / build-installer.sh / verify-installed.py; recover the old tooling from tag mirror-original-v1.0.0 when auditing that release.")
from pathlib import Path
import argparse, importlib.util, io, json, os, stat, subprocess, tarfile, tempfile, zipfile
import release_tools as rt
ROOT=rt.ROOT
CACHE=Path(os.environ.get('MIRROR_BUILD_CACHE',str(Path.home()/'.cache/latchi-mirror-original')))
PACK=CACHE/'package'/rt.TOP
OFFICIAL=CACHE/'official/scrcpy-win64-v5.0.1'
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--output',type=Path,default=ROOT.parent/'deliverables/latchi-mirror'/(rt.BASENAME+'.zip'))
a=p.parse_args()
def git(*args):return subprocess.check_output(['git','-C',str(ROOT),*args])
if git('status','--porcelain=v1','--untracked-files=all').strip():raise SystemExit('Commit the explicitly reviewed source first: working tree must be clean')
commit=git('rev-parse','HEAD').decode().strip()
files=git('ls-files','-z').decode().split('\0');files=[s for s in files if s]
for name in files:
    f=ROOT/name
    if not f.is_file() or f.is_symlink():raise SystemExit('Not a regular source file: '+name)
    rt.safe_file(name,f.read_bytes())
report=json.loads((ROOT/'release/original-v1.0.0-verification.json').read_text())
assert report['edition']=='Original' and report['version']==rt.VERSION
assert report['build_inputs_digest']==rt.input_digest(),'Stale build/test inputs'
assert report['physical_hardware_tested'] is False
assert report['native']['upstream_suites_passed']==12
for platform in ['native','windows_wine64']:
    assert report[platform]['panel_checks']>=832 and report[platform]['screen_stock_uhid_checks']>=244
assert report['panel_sanitizer']['result']=='PASS'
spec=importlib.util.spec_from_file_location('upstream_audit',ROOT/'verify-upstream.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
audit=m.audit()
assert report['upstream_scope']==audit
assert rt.file_sha(CACHE/'scrcpy-win64-v5.0.1.zip')=='b12a2c4ee8be317422451fc7dcf8ee20a71b5ea7ef9ad73ddd825a25316227a5'
for name in rt.RUNTIME:
    assert rt.file_sha(PACK/name)==rt.file_sha(OFFICIAL/name),'Modified official runtime: '+name
for name,expected in report['binary_sha256'].items():
    assert rt.file_sha(PACK/name)==expected,'Stale binary: '+name
assert rt.file_sha(PACK/'scrcpy-server')=='764eb6f79811d5211fe9df341120882ba9994c7a61b897d7bf3fb662e53bc536'
# Apply the complete patch to a new official tree and compare every resulting byte.
with tempfile.TemporaryDirectory(prefix='original-patch-',dir=CACHE) as td:
    td=Path(td)
    archive=git('archive',rt.UPSTREAM)
    with tarfile.open(fileobj=io.BytesIO(archive)) as t:t.extractall(td,filter='data')
    subprocess.run(['git','apply','--check',str(ROOT/'scrcpy-changes.patch')],cwd=td,check=True)
    subprocess.run(['git','apply',str(ROOT/'scrcpy-changes.patch')],cwd=td,check=True)
    patched={str(f.relative_to(td)):rt.file_sha(f) for f in td.rglob('*') if f.is_file()}
    actual={str(f.relative_to(ROOT/'scrcpy')):rt.file_sha(f) for f in (ROOT/'scrcpy').rglob('*') if f.is_file()}
    assert patched==actual,'Patch does not reconstruct complete source'
entries={};modes={}
def add(name,data,mode=0o644):
    if name in entries:raise SystemExit('Duplicate package path: '+name)
    rt.safe_file(name,data);entries[name]=data;modes[name]=mode
for name in rt.RUNTIME+['scrcpy.exe','LATCHI Mirror.exe']:add(name,(PACK/name).read_bytes())
for name in ['README.md','README-AR.md','BUILD.md','START-HERE.html','THIRD-PARTY-NOTICES.txt','UPSTREAM.json']:add(name,(ROOT/name).read_bytes())
add('LICENSE.txt',(ROOT/'LICENSE').read_bytes())
for f in sorted((ROOT/'licenses').iterdir()):
    if f.is_file():add('licenses/'+f.name,f.read_bytes())
source_hashes={}
for name in files:
    data=(ROOT/name).read_bytes();source_hashes[name]=rt.sha(data)
    add('source/'+name,data,stat.S_IMODE((ROOT/name).stat().st_mode))
manifest={'product':'LATCHI Mirror Original Edition','version':rt.VERSION,'platform':'Windows Intel/AMD x64',
          'source_commit':commit,'source_tag':rt.SOURCE_TAG,'upstream_commit':rt.UPSTREAM,
          'source_files':source_hashes,'original_runtime_files':{n:rt.file_sha(PACK/n) for n in rt.RUNTIME},
          'application_binaries':{n:rt.file_sha(PACK/n) for n in ['scrcpy.exe','LATCHI Mirror.exe']},
          'upstream_scope':audit,'build_inputs_digest':report['build_inputs_digest'],
          'zip_timestamps':'fixed for deterministic packaging, not build-date evidence'}
add('MANIFEST.json',rt.dump(manifest).encode())
add('VERIFICATION.json',rt.dump(dict(report,source_commit=commit,patch_roundtrip_files=len(patched))).encode())
sums=''.join(rt.sha(entries[n])+'  '+n+'\n' for n in sorted(entries))
add('SHA256SUMS.txt',sums.encode())
buf=io.BytesIO()
with zipfile.ZipFile(buf,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for name,data in sorted(entries.items()):
        info=zipfile.ZipInfo(rt.TOP+'/'+name,date_time=(2026,10,9,0,0,0))
        info.compress_type=zipfile.ZIP_DEFLATED;info.create_system=3
        info.external_attr=((stat.S_IFREG|modes[name])<<16)
        z.writestr(info,data,compresslevel=6)
data=buf.getvalue();a.output.parent.mkdir(parents=True,exist_ok=True)
if a.output.exists() and a.output.read_bytes()!=data:raise SystemExit('Refusing to overwrite an existing different ZIP')
a.output.write_bytes(data)
(a.output.parent/'SHA256SUMS-Original-v1.0.0.txt').write_text(rt.sha(data)+'  '+a.output.name+'\n')
receipt={'edition':'Original','version':rt.VERSION,'source_commit':commit,'zip':a.output.name,'bytes':len(data),
         'sha256':rt.sha(data),'entries':len(entries),'file_hashes':len(entries)-1,'source_files':len(source_hashes),
         'official_runtime_files':len(rt.RUNTIME),'patch_roundtrip_files':len(patched),'upstream_scope':audit,
         'physical_hardware_tested':False}
(a.output.parent/'original-v1.0.0-package.json').write_text(rt.dump(receipt))
print(rt.dump(receipt))
