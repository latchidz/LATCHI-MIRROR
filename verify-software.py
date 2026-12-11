#!/usr/bin/env python3
"""Compile/run software regressions without changing the official test sources.
Native: installed SDL/FFmpeg (not the shipped Windows ABI).
Windows: production x64 objects + exact bundled official DLLs, executed via
Wine64. Requires an existing X11 display WITH a window manager for fullscreen.
No phone, physical gamepad, USB, audio output or GameHub test is performed.
"""
from pathlib import Path
import argparse, json, os, re, shlex, shutil, subprocess
import release_tools as rt
ROOT = Path(__file__).resolve().parent
CACHE = Path(os.environ.get('MIRROR_BUILD_CACHE', str(Path.home()/'.cache/latchi-mirror-original')))
PACK = CACHE/'package/LATCHI-Mirror-Original-x64'
PKGS = ['sdl3','libavformat','libavcodec','libavutil','libswresample','libusb-1.0']
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('platform',choices=['native','windows'])
p.add_argument('--report',type=Path,required=True,help='local test receipt (outside the release source is recommended)')
p.add_argument('--wine',default='/usr/lib/wine/wine64')
p.add_argument('--build-only',action='store_true',help='compile harnesses only, do not claim execution')
a = p.parse_args()
env = dict(os.environ)
env['SCRCPY_ICON_DIR'] = str(PACK)
env.setdefault('LIBGL_ALWAYS_SOFTWARE','1')
records=[]
def run(cmd, **kwargs):
    result=subprocess.run([str(x) for x in cmd],capture_output=True,text=True,errors='replace',timeout=120,**kwargs)
    text=result.stdout+result.stderr
    print(text,end='',flush=True)
    if result.returncode:
        raise SystemExit(f'FAILED {cmd[0]}: code {result.returncode}')
    return text
if a.platform=='native':
    build=CACHE/'native'
    if not (build/'build.ninja').exists():
        run(['meson','setup',build,ROOT/'scrcpy','--buildtype=debug','-Dcompile_server=false','-Dv4l2=false','-Dvaapi=false','-Dportable=true'],env=env)
    run(['ninja','-C',build,'-j2'],env=env)
    text=run(['meson','test','-C',build,'--print-errorlogs'],env=env)
    records.append({'name':'unchanged upstream suites','result':'PASS','output':text})
    cc='cc';objdir=build/'app/scrcpy.p';suffix='*.o';ext=''
    env['SDL_VIDEODRIVER']='x11'
else:
    build=CACHE/'win64'
    if not (PACK/'scrcpy.exe').exists():raise SystemExit('Run build-win64.sh first')
    cc='x86_64-w64-mingw32-gcc';objdir=build/'app/scrcpy.exe.p';suffix='*.obj';ext='.exe'
    env['PKG_CONFIG_LIBDIR']=str(CACHE/'sdk/lib/pkgconfig')
    env.pop('PKG_CONFIG_PATH',None)
    env.setdefault('WINEPREFIX',str(CACHE/'wine-tests'))
    env['WINEDEBUG']='-all';env['WINEARCH']='win64'
    env['SCRCPY_ICON_DIR']=str(PACK) # converted to Z: below for Windows process
    env.pop('SDL_VIDEODRIVER',None)
objs=[str(f) for f in sorted(objdir.glob(suffix)) if f.name not in ['src_main.c.o','src_main.c.obj']]
if not objs:raise SystemExit('Missing compiled production objects')
flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','--libs']+PKGS,env=env,text=True))
results_dir=CACHE/(a.platform+'-regressions');results_dir.mkdir(exist_ok=True)
for name in ['panel','effects','screen_gamepad']:
    out=results_dir/('test_latchi_'+name+ext)
    cmd=[cc,'-std=c11','-D_GNU_SOURCE','-DSC_TEST','-g','-O0','-Wall','-Wextra','-Werror',
         '-I'+str(ROOT/'scrcpy/app/src'),'-I'+str(build/'app'),'-I'+str(build),
         str(ROOT/f'scrcpy/app/tests/test_latchi_{name}.c')]
    # Official sc_screen/sc_mutex contain debug-only fields: the harness must
    # use the same NDEBUG ABI as the production release objects. CHECK remains
    # active because it is deliberately not the C assert() macro.
    if a.platform=='windows':cmd+=['-DNDEBUG','-D_FILE_OFFSET_BITS=64','-D_WIN32_WINNT=0x0600','-DWINVER=0x0600']
    cmd+=([str(ROOT/'scrcpy/app/src/latchi_panel.c')] if name=='panel' else objs)
    cmd+=flags+['-lm']
    if a.platform=='windows':cmd+=['-static-libgcc','-lws2_32','-lmingw32']
    cmd+=['-o',str(out)]
    run(cmd,env=env)
    if a.build_only:continue
    if a.platform=='windows':
        # Adjacent DLLs: no WINEPATH, PATH injection, installed scrcpy or old ZIP.
        for dll in PACK.glob('*.dll'):shutil.copy2(dll,results_dir/dll.name)
        for image in ['scrcpy.png','disconnected.png','latchi-icon.png','gamecontrollerdb.txt']:shutil.copy2(PACK/image,results_dir/image)
        childenv=dict(env);childenv.pop('WINEPATH',None)
        childenv['SCRCPY_ICON_DIR']='Z:'+str(results_dir).replace('/','\\')
        text=run([a.wine,out],env=childenv,cwd=results_dir)
    else:text=run([out],env=env,cwd=results_dir)
    match=re.search(r'(\d+) checks PASS',text)
    if not match:raise SystemExit(f'Missing PASS record: {name}')
    records.append({'name':name,'checks':int(match[1]),'result':'PASS','output':text})
a.report.parent.mkdir(parents=True,exist_ok=True)
a.report.write_text(json.dumps({'edition':'Original','version':'1.1.0','platform':a.platform,
    'compiled_only':a.build_only,'build_inputs_digest':rt.input_digest(),
    'binary_sha256':{f.name:rt.file_sha(f) for f in PACK.glob('*.exe') if f.name!='adb.exe'},
    'results':records,'limits':['software tests only','not physical Windows/phone/USB/controller/GameHub/audio output','no measured end-to-end latency or universal compatibility claim']},indent=2)+'\n')
print('COMPILED ONLY (not executed):' if a.build_only else 'PASS receipt:',a.report)
