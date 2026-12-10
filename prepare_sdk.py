#!/usr/bin/env python3
"""Prepare exact headers + import libraries for verified official x64 DLLs.
No upstream binaries are executed. Sources and downloads stay in the build cache.
"""
from pathlib import Path
import hashlib, json, os, shutil, subprocess, tarfile, urllib.request, zipfile
ROOT = Path(__file__).resolve().parent
CACHE = Path(os.environ.get('MIRROR_BUILD_CACHE', str(Path.home() / '.cache/latchi-mirror-original')))
SDK = CACHE / 'sdk'
ASSETS = [
    ('https://ffmpeg.org/releases/ffmpeg-9.0.2.tar.xz', 'ffmpeg-9.0.2.tar.xz', '8c3850283eb25fa026482078a04051e0be17347b09ef81a0849bec15a96e002e'),
    ('https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.18.tar.gz', 'sdl-3.4.18.tar.gz', 'c4b08b950bd29d83caae0ab8d884298d27046a9d30700fb42841c50992665c90'),
    ('https://github.com/libusb/libusb/archive/refs/tags/v1.0.30.tar.gz', 'libusb-1.0.30.tar.gz', '2ae28adb0bb9558c86135c4e1c11b320b0805461e207a64a6e520a114094bf07'),
    ('https://github.com/Genymobile/scrcpy/releases/download/v5.0.1/scrcpy-win64-v5.0.1.zip', 'scrcpy-win64-v5.0.1.zip', 'b12a2c4ee8be317422451fc7dcf8ee20a71b5ea7ef9ad73ddd825a25316227a5'),
    ('https://github.com/Genymobile/scrcpy/releases/download/v5.0.1/scrcpy-server-v5.0.1', 'scrcpy-server-v5.0.1', '764eb6f79811d5211fe9df341120882ba9994c7a61b897d7bf3fb662e53bc536'),
]
CACHE.mkdir(parents=True, exist_ok=True)
receipts=[]
for url, name, expected in ASSETS:
    path=CACHE/name
    if not path.exists():
        with urllib.request.urlopen(url, timeout=90) as response, path.open('wb') as out:
            shutil.copyfileobj(response, out)
    digest=hashlib.sha256(path.read_bytes()).hexdigest()
    if digest!=expected:
        raise SystemExit(f'SHA256 mismatch: {name}')
    receipts.append({'name':name,'url':url,'sha256':digest,'bytes':path.stat().st_size})
    print('Verified',name,flush=True)
    if name.endswith(('.tar.xz','.tar.gz')):
        with tarfile.open(path) as tar:
            tar.extractall(CACHE/'sources',filter='data')
    elif name.endswith('.zip'):
        with zipfile.ZipFile(path) as z:
            for item in z.namelist():
                if '..' in Path(item).parts or Path(item).is_absolute():
                    raise SystemExit('Unsafe ZIP path')
            z.extractall(CACHE/'official')

inc=SDK/'include'; lib=SDK/'lib'; pc=lib/'pkgconfig'
inc.mkdir(parents=True, exist_ok=True); pc.mkdir(parents=True, exist_ok=True)
ff=CACHE/'sources/ffmpeg-9.0.2'
if not (ff/'libavutil/avconfig.h').exists():
    subprocess.run(['./configure','--target-os=mingw32','--arch=x86_64','--enable-cross-compile','--cross-prefix=x86_64-w64-mingw32-','--disable-everything','--disable-programs','--disable-doc','--disable-x86asm','--disable-network'],cwd=ff,check=True)
for folder in ['libavformat','libavcodec','libavutil','libswresample']:
    dst=inc/folder; dst.mkdir(exist_ok=True)
    for header in (ff/folder).glob('*.h'): shutil.copy2(header,dst/header.name)
shutil.copytree(CACHE/'sources/SDL-release-3.4.18/include/SDL3',inc/'SDL3',dirs_exist_ok=True)
(inc/'libusb-1.0').mkdir(exist_ok=True)
shutil.copy2(CACHE/'sources/libusb-1.0.30/libusb/libusb.h',inc/'libusb-1.0/libusb.h')
OFFICIAL=CACHE/'official/scrcpy-win64-v5.0.1'
libs=[('SDL3.dll','SDL3','sdl3','3.4.18',''),('avformat-63.dll','avformat','libavformat','63.0.100',''),('avcodec-63.dll','avcodec','libavcodec','63.0.100',''),('avutil-61.dll','avutil','libavutil','61.0.100',''),('swresample-7.dll','swresample','libswresample','7.0.100',''),('libusb-1.0.dll','usb-1.0','libusb-1.0','1.0.30','/libusb-1.0')]
for dll,name,pkg,version,extra in libs:
    deffile=lib/(name+'.def')
    with deffile.open('wb') as output:
        subprocess.run(['gendef','-',str(OFFICIAL/dll)],stdout=output,check=True)
    subprocess.run(['x86_64-w64-mingw32-dlltool','-d',str(deffile),'-D',dll,'-l',str(lib/('lib'+name+'.dll.a'))],check=True)
    (pc/(pkg+'.pc')).write_text(f'prefix={SDK}\nlibdir=${{prefix}}/lib\nincludedir=${{prefix}}/include\n\nName: {pkg}\nDescription: Verified official scrcpy runtime ABI import library\nVersion: {version}\nLibs: -L${{libdir}} -l{name}\nCflags: -I${{includedir}}{extra}\n')
(SDK/'sdk-receipt.json').write_text(json.dumps({'assets':receipts,'method':'exact source headers; import libraries generated from verified official x64 DLL exports'},indent=2)+'\n')
print('SDK READY:',SDK,flush=True)
