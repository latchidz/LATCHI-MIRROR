#!/usr/bin/env python3
"""Assemble the independently verified LATCHI Mirror1.2.0 portable x64 ZIP.
No network, credentials, signing or remote publication is performed here.
Only tracked clean project source and verified runtime artifacts are exported.
"""
from pathlib import Path
import argparse, hashlib, json, os, re, shutil, stat, subprocess, tempfile, zipfile
ROOT=Path(__file__).resolve().parent
VERSION='1.2.0'
BASE='a60891aea193d92e7e5c3942700eca63f9d19a5f'
OLD_CLIENT='032b2cf3b46f43ecb7049c30a18c6e697b1c4618fd2f238c391317951d58a29d'
OLD_LAUNCHER='16ecaef3a9dcd568655effd762fe001658c19e71c63729a8bd2a861a60ccab3c'
CACHE=Path(os.environ.get('MIRROR_BUILD_CACHE',str(ROOT.parent/'.cache/latchi-mirror'))).resolve()
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--native-log',type=Path,default=CACHE/'native-verification.log')
p.add_argument('--windows-report-dir',type=Path,default=CACHE/'verification/windows-v1.2.0')
p.add_argument('--safety-sanitizer-log',type=Path)
p.add_argument('--output-dir',type=Path,default=ROOT.parent/'deliverables/latchi-mirror')
a=p.parse_args()
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
def save(path,value):path.write_text(json.dumps(value,ensure_ascii=False,indent=2)+'\n')
def build_inputs_digest():
 files=[]
 for folder in [ROOT/'scrcpy/app/src',ROOT/'scrcpy/app/tests',ROOT/'launcher']:
  files.extend(f for f in folder.rglob('*') if f.is_file())
 files.extend(ROOT/x for x in ['scrcpy/app/meson.build','scrcpy/app/scrcpy-windows.rc','build-win64.sh','cross-win64.ini','prepare_sdk.py'])
 listing=''.join(f'{f.relative_to(ROOT).as_posix()}\0{sha(f)}\n' for f in sorted(files))
 return {'files':len(files),'sha256':hashlib.sha256(listing.encode()).hexdigest()}
assert not git('status','--porcelain'),'Commit/review sanitized matching source first'
commit=git('rev-parse','HEAD').decode().strip()
summary=json.loads((ROOT/'release/v1.2.0-verification.json').read_text())
assert summary['version']==VERSION and summary['verified_build_inputs']==build_inputs_digest()
native=a.native_log.read_text()
for text in ['Ok:                 16','Fail:               0','Skipped:            0','checks=23 failed=0','actual screen pipeline: 28 checks PASS','actual input pipeline: 394 checks PASS','decoded=600/600','PTS gaps=0']:
 assert text in native,text
wine=json.loads((a.windows_report_dir/'windows-verification.json').read_text())
for name,value in wine.items():
 if isinstance(value,dict) and 'pass' in value:assert value['pass'],name
assert wine['launcher_checks']=={'launcher':'LATCHI Mirror 1.2.0','arch':'x64','checks':940,'failures':0}
assert wine['actual_launcher_command_matrix']['commands']==120
assert wine['actual-decoder-burst']['pass']
# Historical1.1 reproduction is optional; the actual current600-frame
# decoder test above is the reproducible packaging requirement.
for name in ['launcher-fault-normal','launcher-fault-recover-two','launcher-fault-always75','launcher-fault-permission','launcher-fault-probe-permission','launcher-fault-crash','launcher-fault-hang','launcher-fault-no-recover','launcher-fault-phone-direct','launcher-fault-new-default','launcher-fault-stock']:
 assert wine[name]['pass']
if a.safety_sanitizer_log:
 sanitizer=a.safety_sanitizer_log.read_text()
 assert '56958 checks PASS' in sanitizer
 assert not any(s in sanitizer for s in ['ERROR: AddressSanitizer','runtime error:','LeakSanitizer'])
else:
 # Without current sanitizer evidence, do not distribute a summary claiming it.
 assert not summary['safety_asan_ubsan']['passed'],'Supply --safety-sanitizer-log for this verified summary'
STAGED=CACHE/'package/LATCHI-Mirror-x64'
for name,expected in summary['built_binaries'].items():
 assert sha(STAGED/name)==expected['sha256'] and (STAGED/name).stat().st_size==expected['bytes'],name
assert sha(STAGED/'scrcpy.exe')!=OLD_CLIENT and sha(STAGED/'LATCHI Mirror.exe')!=OLD_LAUNCHER
assert sha(STAGED/'scrcpy-server')=='764eb6f79811d5211fe9df341120882ba9994c7a61b897d7bf3fb662e53bc536'
license_text=(ROOT/'licenses/FFmpeg-actual-runtime-build-config.txt').read_text()
assert 'LGPL version 2.1 or later' in license_text
runtime=['LATCHI Mirror.exe','scrcpy.exe','scrcpy-official.exe','SDL3.dll','avcodec-63.dll','avformat-63.dll','avutil-61.dll','swresample-7.dll','libusb-1.0.dll','adb.exe','AdbWinApi.dll','AdbWinUsbApi.dll','scrcpy-server','scrcpy.png','disconnected.png']
for name in runtime:
 if name not in ['scrcpy.exe','LATCHI Mirror.exe']:
  assert (STAGED/name).read_bytes()==(CACHE/'official/scrcpy-win64-v5.0.1'/('scrcpy.exe' if name=='scrcpy-official.exe' else name)).read_bytes(),name
OUT=a.output_dir.resolve();OUT.mkdir(parents=True,exist_ok=True)
zip_path=OUT/f'LATCHI-Mirror-Windows-x64-v{VERSION}.zip'
with tempfile.TemporaryDirectory(prefix='verified-release-v1.2.0-',dir=CACHE) as tmp:
 pkg=Path(tmp)/'LATCHI-Mirror-x64';pkg.mkdir()
 for name in runtime:shutil.copy2(STAGED/name,pkg/name)
 for name in ['README-AR.md','START-HERE.html','CHANGELOG-1.2.0.md','PERFORMANCE-1.2.0.md','ONEPLUS-COMPATIBILITY.md','THIRD-PARTY-NOTICES.txt']:
  shutil.copy2(ROOT/name,pkg/name)
 shutil.copy2(ROOT/'LICENSE',pkg/'LICENSE.txt')
 shutil.copytree(ROOT/'licenses',pkg/'licenses')
 (pkg/'NOTICE.txt').write_text('LATCHI Mirror1.2.0 — independent modified scrcpy5.0.1 distribution.\nOriginal scrcpy copyright/license: Romain Vimont, Genymobile and contributors; see LICENSE.txt and full source.\nNew LATCHI modifications: Apache-2.0. Original notices preserved.\nNot an official, endorsed or signed Genymobile/OnePlus release.\nAndroid server/protocol, runtime DLLs, ADB and scrcpy-official.exe are unchanged official assets.\nThe optional official engine is not modified by LATCHI and has no LATCHI extensions.\n')
 source=pkg/'_source/latchi-mirror';source.mkdir(parents=True)
 modes={}
 for line in git('ls-files','--stage','-z').split(b'\0'):
  if not line:continue
  metadata,name=line.split(b'\t',1);mode,_,stage=metadata.decode().split();assert stage=='0' and mode in ['100644','100755']
  name=name.decode();src=ROOT/name;assert src.is_file() and not src.is_symlink()
  assert src.resolve().is_relative_to(ROOT)
  dest=source/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,dest)
  modes[dest.relative_to(pkg).as_posix()]=int(mode,8)&0o777
 # Apply the supplied COMPLETE patch to the exact upstream tree, then compare
 # its tracked file set and every byte to the shipped modified client subtree.
 pristine=Path(tmp)/'patch-proof';pristine.mkdir()
 archive=subprocess.Popen(['git','archive',BASE],cwd=ROOT,stdout=subprocess.PIPE)
 extract=subprocess.run(['tar','-x','-C',str(pristine)],stdin=archive.stdout,check=True)
 archive.stdout.close();assert archive.wait()==0
 subprocess.run(['git','apply','--check',str(source/'scrcpy-changes.patch')],cwd=pristine,check=True)
 subprocess.run(['git','apply',str(source/'scrcpy-changes.patch')],cwd=pristine,check=True)
 expected={f.relative_to(source/'scrcpy').as_posix():sha(f) for f in (source/'scrcpy').rglob('*') if f.is_file()}
 reconstructed={f.relative_to(pristine).as_posix():sha(f) for f in pristine.rglob('*') if f.is_file()}
 assert expected==reconstructed,'Complete patch/source mismatch'
 verification=dict(summary)
 verification['standalone_source_commit']=commit
 verification['complete_client_patch_reconstruction']={'pass':True,'files':len(expected),'upstream_commit':BASE,'method':'git archive base, git apply full patch, compare every byte and file set'}
 verification['official_runtime_integrity']=wine['official_runtime_integrity']
 verification['binary_architectures']=wine['binary_architectures']['files']
 save(pkg/'VERIFICATION.json',verification)
 forbidden={'.git','.netrc','.cache','work-notes','memory','skills','Arena work.md','WORKSPACE_MEMORY.md','.env','key.properties','.git-credentials','credentials.json'}
 for f in pkg.rglob('*'):
  if not f.is_file():continue
  rel=f.relative_to(pkg)
  assert not any(x in forbidden for x in rel.parts),str(rel)
  assert f.suffix.lower() not in ['.jks','.keystore','.pem','.dmp','.log'],str(rel)
  b=f.read_bytes()
  for pattern in [rb'gh[pousr]_[A-Za-z0-9]{30,}',rb'github_pat_[A-Za-z0-9_]{35,}',rb'AIza[0-9A-Za-z_-]{30,}',rb'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----']:
   assert not re.search(pattern,b),'Credential-like content: '+str(rel)
  # Runtime fault-engine binaries are forbidden. Source for reproduction is OK.
  assert 'fixture' not in f.name.lower() or f.suffix.lower() not in ['.exe','.dll']
 files=sorted(f for f in pkg.rglob('*') if f.is_file())
 manifest={'product':'LATCHI Mirror','version':VERSION,'target':'Windows10/11 Intel/AMD x64','standalone_source_commit':commit,'upstream_commit':BASE,'file_count_excluding_manifest_and_checksums':len(files),'source_folder':'_source/latchi-mirror','source_export':'complete tracked project tree, including dependency tarballs, no .git','files':[{'path':f.relative_to(pkg).as_posix(),'bytes':f.stat().st_size,'sha256':sha(f)} for f in files]}
 save(pkg/'MANIFEST.json',manifest)
 (pkg/'SHA256SUMS.txt').write_text(''.join(f'{sha(f)}  {f.relative_to(pkg).as_posix()}\n' for f in sorted(files+[pkg/'MANIFEST.json'])))
 with zipfile.ZipFile(zip_path,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=7) as z:
  for f in sorted(pkg.rglob('*')):
   if not f.is_file():continue
   rel=f.relative_to(pkg).as_posix();info=zipfile.ZipInfo('LATCHI-Mirror-x64/'+rel,date_time=(2026,10,9,0,0,0))
   info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=(stat.S_IFREG|modes.get(rel,0o644))<<16
   z.writestr(info,f.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=7)
 with zipfile.ZipFile(zip_path) as z:
  assert z.testzip() is None
  assert all('..' not in Path(n).parts and not Path(n).is_absolute() for n in z.namelist())
  count=len(z.namelist())
receipt={'file':zip_path.name,'version':VERSION,'bytes':zip_path.stat().st_size,'sha256':sha(zip_path),'entries':count,'standalone_source_commit':commit,'main_binaries':summary['built_binaries'],'archive_integrity':'PASS','complete_upstream_patch_reconstruction':'PASS','credential_and_private_path_guard':'PASS','source_and_LGPL_sources_included':True,'physical_device_testing':False,'remote_publication_verified':False,'fresh_extraction_test':'Separate post-package test required; see versioned fresh-extraction receipt'}
save(OUT/'v1.2.0-release-manifest.json',receipt)
(OUT/'SHA256SUMS-v1.2.0.txt').write_text(receipt['sha256']+'  '+zip_path.name+'\n')
shutil.copy2(ROOT/'README-AR.md',OUT/'README-AR-v1.2.0.md')
print(json.dumps(receipt,ensure_ascii=False,indent=2))
