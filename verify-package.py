#!/usr/bin/env python3
"""Verify a fresh Original1.0.0 ZIP, including exact source and offline Wine tests.
All extraction/prefix/output is generated under the build cache, never in the
source or an existing app folder. Needs an existing X11 display/window manager.
Use --integrity-only for file/source checks without Wine or compiled harnesses.
"""
raise SystemExit("Historical Original1.0.0 ZIP tooling. For Original1.1.0 use stage-release.py / build-installer.sh / verify-installed.py; recover the old tooling from tag mirror-original-v1.0.0 when auditing that release.")
from pathlib import Path
import argparse, json, os, re, shutil, subprocess, tempfile, zipfile
import release_tools as rt
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('zip',type=Path)
p.add_argument('--report',type=Path,required=True)
p.add_argument('--integrity-only',action='store_true')
p.add_argument('--wine',default='/usr/lib/wine/wine64')
a=p.parse_args()
CACHE=Path(os.environ.get('MIRROR_BUILD_CACHE',str(Path.home()/'.cache/latchi-mirror-original')))
CACHE.mkdir(parents=True,exist_ok=True)
fresh=Path(tempfile.mkdtemp(prefix='fresh-original-',dir=CACHE))
extract=fresh/'حزمة جديدة Original USB Edition';extract.mkdir(parents=True)
with zipfile.ZipFile(a.zip) as z:
    assert z.testzip() is None
    assert len(z.namelist())==len(set(z.namelist()))
    for info in z.infolist():
        rt.safe_file(info.filename,b'')
        assert Path(info.filename).parts[0]==rt.TOP
        assert not info.is_dir()
        assert (info.external_attr>>16)&0o170000!=0o120000
    z.extractall(extract)
app=extract/rt.TOP
manifest=json.loads((app/'MANIFEST.json').read_text())
verification=json.loads((app/'VERIFICATION.json').read_text())
assert manifest['version']==rt.VERSION and manifest['source_tag']==rt.SOURCE_TAG
assert manifest['source_commit']==verification['source_commit']
assert manifest['upstream_commit']==rt.UPSTREAM
actual={str(f.relative_to(app)):f for f in app.rglob('*') if f.is_file()}
expected={}
for line in (app/'SHA256SUMS.txt').read_text().splitlines():
    h,name=line.split('  ',1);assert name not in expected;expected[name]=h
assert set(actual)==set(expected)|{'SHA256SUMS.txt'}
for name,h in expected.items():
    assert rt.file_sha(actual[name])==h,'File hash failed: '+name
source={n[7:]:rt.file_sha(f) for n,f in actual.items() if n.startswith('source/')}
assert source==manifest['source_files'],'Source set/hash differs from manifest'
if (rt.ROOT/'.git').is_dir():
    names=subprocess.check_output(['git','ls-tree','-r','--name-only',manifest['source_commit']],cwd=rt.ROOT,text=True).splitlines()
    assert set(names)==set(source)
    for name in names:
        blob=subprocess.check_output(['git','show',manifest['source_commit']+':'+name],cwd=rt.ROOT)
        assert rt.sha(blob)==source[name],'Committed source mismatch: '+name
for name,h in {**manifest['original_runtime_files'],**manifest['application_binaries']}.items():assert rt.file_sha(app/name)==h
upstream=subprocess.run(['python3',str(app/'source/verify-upstream.py')],capture_output=True,text=True,timeout=30)
assert upstream.returncode==0,upstream.stdout+upstream.stderr
results=[]
bootstrap_note=False
if not a.integrity_only:
    env=dict(os.environ);env.pop('WINEPATH',None)
    env.update(WINEPREFIX=str(fresh/'new-wine-prefix'),WINEARCH='win64',WINEDEBUG='-all',LIBGL_ALWAYS_SOFTWARE='1')
    env['WINEDLLOVERRIDES']='winemenubuilder.exe=d;mscoree=d;mshtml=d'
    env.pop('SDL_VIDEODRIVER',None)
    def win(path):return 'Z:'+str(path.resolve()).replace('/','\\')
    def run(exe,args,expected_code=0):
        global bootstrap_note
        c=subprocess.run([a.wine,str(exe),*args],cwd=exe.parent,env=env,capture_output=True,text=True,errors='replace',timeout=90)
        text=c.stdout+c.stderr;print(text,end='',flush=True)
        if 'syswow64' in text.lower() and 'rundll32' in text.lower():bootstrap_note=True
        assert c.returncode==expected_code,f'{exe.name}: exit {c.returncode}, expected {expected_code}'
        assert not re.search(r'unhandled (?:exception|page fault)|backtrace:',text,re.I),text
        return text
    version=run(app/'scrcpy.exe',['--version']);assert 'scrcpy 5.0.1' in version
    results.append({'name':'actual client/version/dynamic DLL loading','result':'PASS'})
    helptext=run(app/'scrcpy.exe',['--help']);assert '--gamepad' in helptext and '--select-usb' in helptext
    run(app/'scrcpy.exe',['--latchi-does-not-exist'],expected_code=1)
    results.append({'name':'official help and unknown-option rejection','result':'PASS'})
    launcher_report=fresh/'launcher-test.json'
    run(app/'LATCHI Mirror.exe',['--self-test='+win(launcher_report)])
    launcher=json.loads(launcher_report.read_text());assert launcher['failures']==0 and launcher['stock_usb_uhid_only']
    results.append({'name':'launcher quoting/USB-UHID-only/defaults/Unicode path','result':'PASS','checks':launcher['checks']})
    child_log=fresh/'child version.txt';run(app/'LATCHI Mirror.exe',['--test-child='+win(child_log)])
    assert 'scrcpy 5.0.1' in child_log.read_text(errors='replace')
    results.append({'name':'actual launcher -> adjacent real scrcpy child in Unicode/spaces path','result':'PASS'})
    hdir=fresh/'harness';hdir.mkdir()
    for f in app.glob('*.dll'):shutil.copy2(f,hdir/f.name)
    for f in ['scrcpy.png','disconnected.png']:shutil.copy2(app/f,hdir/f)
    env['SCRCPY_ICON_DIR']=win(hdir)
    for name,h in verification['windows_wine64']['harness_sha256'].items():
        source_exe=CACHE/'windows-regressions'/name
        assert rt.file_sha(source_exe)==h,'Stale harness executable: '+name
        shutil.copy2(source_exe,hdir/name)
        text=run(hdir/name,[])
        match=re.search(r'(\d+) checks PASS',text);assert match
        results.append({'name':'fresh DLLs + production-object '+name,'checks':int(match[1]),'result':'PASS'})
# Tests must not silently create or change a delivered file.
after={str(f.relative_to(app)):f for f in app.rglob('*') if f.is_file()}
assert set(after)==set(actual)
assert all(rt.file_sha(after[n])==h for n,h in expected.items())
report={'edition':'Original','version':rt.VERSION,'zip':a.zip.name,'sha256':rt.file_sha(a.zip),
        'bytes':a.zip.stat().st_size,'source_commit':manifest['source_commit'],'files_hashed':len(expected),
        'source_files_verified':len(source),'official_runtime_files_verified':len(manifest['original_runtime_files']),
        'fresh_unicode_and_spaces_path':True,'new_wine_prefix':not a.integrity_only,'no_WINEPATH':True,
        'delivered_files_unchanged_after_tests':True,'tests':results,'integrity':'PASS',
        'physical_hardware_tested':False,'GameHub_tested':False,
        'wine_bootstrap_syswow64_helper_warning':bootstrap_note,
        'limits':['software only, not physical Windows/phone/USB/GPU/audio/controller/GameHub','x86 official ADB helpers hash-verified, not executed by this Wine64 check','no measured latency improvement, universal compatibility, digital signature or AV clearance']}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(rt.dump(report));print(rt.dump(report))
