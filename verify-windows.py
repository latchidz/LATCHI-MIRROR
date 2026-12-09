#!/usr/bin/env python3
"""LATCHI Mirror 1.2.0 software verification on Linux + Wine64.
Builds real-source harnesses against final client objects/official runtime DLLs.
The clearly named launcher fault fixture is built ONLY in the build cache;
it NEVER replaces scrcpy.exe in the distribution staging directory.
No phone, physical gamepad/GPU, USB, audio or latency certification is implied.
"""
from pathlib import Path
import argparse, hashlib, json, os, shutil, struct, subprocess, time
ROOT=Path(__file__).resolve().parent
CACHE=Path(os.environ.get('MIRROR_BUILD_CACHE',str(ROOT.parent/'.cache/latchi-mirror'))).resolve()
p=argparse.ArgumentParser();p.add_argument('--report-dir',type=Path,default=CACHE/'verification/windows-v1.2.0');p.add_argument('--skip-fault-tests',action='store_true')
a=p.parse_args();REPORT=a.report_dir.resolve();REPORT.mkdir(parents=True,exist_ok=True)
PKG=CACHE/'package/LATCHI-Mirror-x64';V=CACHE/'verification';V.mkdir(exist_ok=True)
WINE=shutil.which('wine64') or '/usr/lib/wine/wine64'
PREFIX=CACHE/'wine-verification-v1.2.0'
def win(path):return 'Z:'+str(Path(path).resolve()).replace('/','\\')
env=os.environ.copy();env.update(DISPLAY=env.get('DISPLAY',':99'),WINEPREFIX=str(PREFIX),WINEARCH='win64',WINEDEBUG='-all',WINEPATH=win(PKG),LATCHI_AUTO_RECOVER='0')
results={}
def run(name,cmd,extra=None,cwd=PKG,expected=0,timeout=90):
 e=env.copy();e.update(extra or {});start=time.monotonic()
 r=subprocess.run(list(map(str,cmd)),cwd=cwd,env=e,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
 (REPORT/(name+'.log')).write_text(r.stdout)
 results[name]={'exit_code':r.returncode,'pass':r.returncode==expected,'seconds':round(time.monotonic()-start,2)}
 print(name,'PASS' if r.returncode==expected else 'FAIL',r.stdout[-180:].strip(),flush=True)
 if r.returncode!=expected:raise RuntimeError(f'{name}: exit {r.returncode}, expected {expected}; see log')
 return r.stdout
obj=sorted(p for p in (CACHE/'win64-release/app/scrcpy.exe.p').glob('*.obj') if p.name!='src_main.c.obj')
assert obj,'Run build-win64.sh first'
common=['x86_64-w64-mingw32-gcc','-std=gnu11','-O1','-DNDEBUG','-D_GNU_SOURCE','-I',CACHE/'win64-release/app','-I',ROOT/'scrcpy/app/src','-I',CACHE/'sdk/include','-I',CACHE/'sdk/include/libusb-1.0']
libs=['-L',CACHE/'sdk/lib','-lavformat','-lavcodec','-lavutil','-lswresample','-lSDL3','-lusb-1.0','-lmingw32','-lws2_32','-lm','-static-libgcc']
for name in ['input','screen','decoder']:
 run('compile-'+name,common+[ROOT/f'scrcpy/app/tests/test_mirror_{name}.c',*obj,*libs,'-o',V/f'test_{name}_windows.exe'])
for name,sources in {
 'safety':['mirror_safety.c','hid/hid_gamepad.c','control_msg.c','util/memory.c','util/str.c','util/strbuf.c','compat.c'],
 'h264_recovery':['mirror_latency.c','util/memory.c','compat.c'],
 'latency':['mirror_latency.c','util/memory.c','compat.c'],
}.items():
 # Standalone tests can enable asserts independently. They never share opaque
 # mutex/controller objects with the NDEBUG client-object harnesses above.
 run('compile-'+name,common+['-UNDEBUG',ROOT/f'scrcpy/app/tests/test_mirror_{name}.c',*[ROOT/'scrcpy/app/src'/x for x in sources],*libs,'-o',V/f'test_{name}_windows.exe'])
version=run('version',[WINE,PKG/'scrcpy.exe','--version']);assert 'LATCHI Mirror 1.2.0 x64' in version
for renderer in ['software','direct3d11']:
 output=run('ui-'+renderer,[WINE,PKG/'scrcpy.exe','--mirror-self-test'],{'SDL_RENDER_DRIVER':renderer});assert 'failed=0' in output
 for name in ['screen','input']:
  output=run(name+'-'+renderer,[WINE,V/f'test_{name}_windows.exe'],{'SDL_RENDER_DRIVER':renderer,'SCRCPY_ICON_DIR':win(ROOT/'scrcpy/app/data')});assert 'checks PASS' in output
for name in ['safety','latency']:
 output=run(name,[WINE,V/f'test_{name}_windows.exe']);assert 'PASS' in output
output=run('h264-recovery',[WINE,V/'test_h264_recovery_windows.exe',win(ROOT/'scrcpy/app/tests/fixtures/latchi-h264-recovery.bin')]);assert 'matching pixel CRCs' in output
output=run('actual-decoder-burst',[WINE,V/'test_decoder_windows.exe',win(ROOT/'scrcpy/app/tests/fixtures/latchi-h264-recovery.bin')],{'LATCHI_LATENCY_GUARD':'1'});assert 'decoded=600/600' in output and 'PTS gaps=0' in output
run('official-version',[WINE,PKG/'scrcpy-official.exe','--version'])
run('launcher-export-matrix',[WINE,PKG/'LATCHI Mirror.exe','--export-test-commands='+win(REPORT/'launcher-commands.json')])
commands=json.loads((REPORT/'launcher-commands.json').read_text());assert len(commands)==120
for index,cmd in enumerate(commands):
 assert '--video-codec-options=i-frame-interval=1' not in cmd
 assert not any(x.startswith('--video-encoder=') or x.startswith('--audio-buffer=') for x in cmd)
 output=run('real-cli-matrix-'+str(index),[WINE,*cmd,'--version'])
 assert 'scrcpy 5.0.1' in output
results['actual_launcher_command_matrix']={'pass':True,'commands':len(commands),'actual_official_and_modified_parsers':True,'device_access':False}
run('launcher-self-test',[WINE,PKG/'LATCHI Mirror.exe','--self-test='+win(REPORT/'launcher-checks.json')])
launcher=json.loads((REPORT/'launcher-checks.json').read_text());assert launcher['failures']==0;results['launcher_checks']=launcher
run('launcher-child-process',[WINE,PKG/'LATCHI Mirror.exe','--test-runtime='+win(REPORT/'launcher-child-version.log')]);assert 'LATCHI Mirror 1.2.0 x64' in (REPORT/'launcher-child-version.log').read_text()
unicode=V/'تجربة المسار مع فراغات v1.2.0';unicode.mkdir(exist_ok=True)
for file in PKG.iterdir():
 if file.is_file():shutil.copy2(file,unicode/file.name)
run('unicode-child-process',[WINE,unicode/'LATCHI Mirror.exe','--test-runtime='+win(REPORT/'unicode-version.log')],cwd=unicode);assert 'LATCHI Mirror 1.2.0 x64' in (REPORT/'unicode-version.log').read_text()
if not a.skip_fault_tests:
 fixture=V/'launcher-fault-fixture.exe'
 run('compile-launcher-fault-fixture',['x86_64-w64-mingw32-g++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-municode','-static-libgcc','-static-libstdc++',ROOT/'launcher/tests/fault_fixture.cpp','-o',fixture])
 for scenario,expected,count,options in [
  ('normal',0,1,[]),('recover-two',0,3,[]),('always75',75,4,[]),
  ('permission',1,1,[]),('probe-permission',1,0,[]),('crash',0,2,[]),
  ('hang',0,2,[]),('no-recover',75,1,['--no-recover']),('phone-direct',0,1,['--input=phone']),
  ('new-default',0,1,[]),('stock',0,1,['--stock']),
 ]:
  folder=V/('launcher-fixture-'+scenario);folder.mkdir(exist_ok=True)
  for name in ['LATCHI Mirror.exe','SDL3.dll','scrcpy-server','adb.exe']:shutil.copy2(PKG/name,folder/name)
  shutil.copy2(fixture,folder/'scrcpy.exe') # ONLY this isolated fixture folder
  shutil.copy2(fixture,folder/'scrcpy-official.exe') # NEVER distribution staging
  counter=folder/'runtime-counter.txt';receipt=folder/'child-invocations.txt'
  counter.write_text('0');receipt.write_text('')
  # Reset only preferences in the dedicated verification Wine prefix.
  prefs=list((PREFIX/'drive_c/users').glob('*/AppData/Local/LATCHI/Mirror/launcher.ini'))
  for pref in prefs:pref.write_text('[Launcher]\nProfile=3\nRenderer=2\nInputV11=0\nRecoverV11=1\nDevice=0\nGuard=1\n') # Deliberately obsolete1.1 preferences
  e={'LATCHI_FAULT_SCENARIO':'always75' if scenario=='no-recover' else scenario,'LATCHI_FAULT_COUNTER':win(counter),'LATCHI_FAULT_RECEIPT':win(receipt)}
  advanced=[] if scenario in ['new-default','stock'] else ['--profile=fast','--input=pc','--renderer=auto','--recover','--qualcomm']
  run('launcher-fault-'+scenario,[WINE,folder/'LATCHI Mirror.exe','--quick',*advanced,*options],e,cwd=folder,expected=expected,timeout=75)
  assert int(counter.read_text())==count,(scenario,counter.read_text())
  calls=receipt.read_text().splitlines();runs=[s for s in calls if s.startswith('RUN')]
  assert len(runs)==count
  assert len([s for s in calls if s.startswith('PROBE')])==(0 if scenario in ['new-default','stock'] else 1)
  if count and scenario not in ['new-default','stock']:assert all('--serial ONEPLUS-TEST123' in line for line in runs)
  if scenario in ['new-default','stock']:
   assert '--select-usb' in runs[0] and '--max-size=960' in runs[0]
   assert '--render-driver=' not in runs[0] and '--video-encoder=' not in runs[0]
   assert '--video-codec-options=' not in runs[0] and '--keep-active' not in runs[0]
   if scenario=='stock':assert '--render-fit=' not in runs[0]
  if scenario=='recover-two':
   assert '--video-encoder=c2.qti.avc.encoder' in runs[0]
   assert '--hwdec=disabled' in runs[1]
   assert '--render-driver=opengl' in runs[2] and '--video-encoder=OMX.qcom.video.encoder.avc' in runs[2]
  if scenario=='always75':
   assert '--render-driver=software' in runs[3] and '--max-size=640' in runs[3]
   assert '--video-encoder=' not in runs[3]
  if scenario=='phone-direct':
   assert '--no-control' in runs[0] and '--gamepad=uhid' not in runs[0]
   assert '--stay-awake' not in runs[0] and '--keep-active' not in runs[0] and '--no-mouse-hover' not in runs[0]
  results['launcher-fault-'+scenario]['runtime_invocations']=count
arches={}
for file in PKG.iterdir():
 if file.suffix.lower() not in {'.exe','.dll'}:continue
 b=file.read_bytes();offset=struct.unpack_from('<I',b,0x3c)[0];assert b[offset:offset+4]==b'PE\0\0'
 machine=struct.unpack_from('<H',b,offset+4)[0];expected=0x14c if file.name in ['adb.exe','AdbWinApi.dll','AdbWinUsbApi.dll'] else 0x8664
 assert machine==expected,(file.name,hex(machine));arches[file.name]='x86' if machine==0x14c else 'x64'
results['binary_architectures']={'pass':True,'files':arches}
checked=[]
for file in PKG.iterdir():
 official=CACHE/'official/scrcpy-win64-v5.0.1'/file.name
 if file.is_file() and official.is_file() and file.name not in ['scrcpy.exe','LATCHI Mirror.exe']:
  assert file.read_bytes()==official.read_bytes();checked.append(file.name)
assert (PKG/'scrcpy-official.exe').read_bytes()==(CACHE/'official/scrcpy-win64-v5.0.1/scrcpy.exe').read_bytes()
checked.append('scrcpy-official.exe (unchanged original scrcpy.exe)')
results['official_runtime_integrity']={'pass':True,'files':sorted(checked)}
results['limitations']=['Linux/Wine64 software tests, NOT physical Windows/OnePlus/USB/GPU/audio/controller certification','Fault injection verifies supervision code, not a diagnosis of the user phone','No measured comparative latency, no zero-latency promise','Unsigned; not antivirus-certified; ColorOS/OxygenOS versions not exhaustively tested']
(REPORT/'windows-verification.json').write_text(json.dumps(results,ensure_ascii=False,indent=2)+'\n')
print('ALL WINDOWS SOFTWARE/FAULT TESTS PASSED. Physical-device limitations retained.',flush=True)
