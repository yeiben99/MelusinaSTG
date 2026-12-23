"""Stage the launcher inputs from source, excluding all player and game data."""
from pathlib import Path
import os, shutil, zipfile

src = Path(__file__).resolve().parents[1]
stage = src/'build/setup'
stamp = (2020,1,1,0,0,0)

def archive(target, entries, compression=zipfile.ZIP_DEFLATED):
    target.parent.mkdir(exist_ok=True,parents=True)
    with zipfile.ZipFile(target,'w',compression=compression) as z:
        for name,path in sorted(entries.items()):
            info = zipfile.ZipInfo(name,stamp)
            info.create_system = 0
            data = path.read_bytes()
            z.writestr(info, data, compress_type=compression)

def inputs():
    prefix = Path(os.environ.get('MINGW_BIN') or Path(shutil.which('g++')).parent).parent
    files = {}
    for pattern in ['disks.txt','build.py','prepare.py','compile68.py','extract_maps.cpp','extract_arena.cpp',
                    'src/*.h','src/*.cpp','vendor/ymfm/*','vendor/dr_mp3.h',
                    'art/launcher.rc','art/Naious.ico','art/controls/*.png',
                    'i18n/*.json','i18n/*.py','i18n/Fusion-Pixel-LICENSE.txt',
                    'i18n/fonts/OFL.txt','i18n/fonts/LICENSES/*/*.txt']:
        for p in src.glob(pattern):
            if p.is_file():files[p.relative_to(src).as_posix()]=p
    for face in ['latin','ja','zh_hans','zh_hant','ko']:
        name=f'i18n/fonts/fusion-pixel-12px-monospaced-{face}.bdf'
        files[name]=src/name
    for name in ['include/SDL2/*.h','include/png*.h','include/zconf.h','include/zlib.h',
                 'lib/libSDL2.dll.a','lib/libpng.a','lib/libz.a']:
        for p in prefix.glob(name):
            files['sdk/'+p.relative_to(prefix).as_posix()]=p
    files['sdk/runtime/SDL2.dll']=prefix/'bin/SDL2.dll'
    for name,path in [('SDL2','SDL2/LICENSE.txt'),('libpng','libpng/LICENSE'),('zlib','zlib/LICENSE')]:
        files[f'sdk/runtime/{name}-LICENSE.txt']=prefix/'share/licenses'/path
    return files

if __name__=='__main__':
    entries=inputs()
    archive(stage/'source.zip',entries)
