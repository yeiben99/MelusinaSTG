"""Compile both EX-DOS disk images into the Windows x64 game."""
import os
import shutil
import subprocess as sp
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

src = Path(__file__).resolve().parent
disks = [str(Path(p).resolve()) for p in sys.argv[1:]]
os.chdir(src)
out = src.parent / 'PC'
out.mkdir(exist_ok=True)
build = src / 'build'
build.mkdir(exist_ok=True)
sdk = src / 'sdk'
portable = sdk.is_dir()
if len(sys.argv) != 3:
    raise SystemExit('Usage: python build.py disk0.xdf disk1.xdf')

if 'MINGW_BIN' in os.environ:
    os.environ['PATH'] = os.environ['MINGW_BIN'] + os.pathsep + os.environ['PATH']
compiler = shutil.which('g++')
if not compiler:
    raise SystemExit('Missing x64 C++ compiler. Set MINGW_BIN to its bin directory.')
tool = Path(compiler).parent

def progress(value):
    print(f'PROGRESS {value}', flush=True)

def run(*args, **opts):
    sp.run(args, check=True, **opts)

def generate(target, suffix, start):
    def stage(i):
        result = build / f'{target}{i+1}.{suffix}'
        with result.with_suffix('.log').open('wb') as log:
            run(build / f'extract_{target}.exe', str(i), result, cwd=out,
                stdout=log, stderr=log, timeout=300)
        return result.read_bytes()

    with ThreadPoolExecutor(max_workers=min(4, os.cpu_count() or 1)) as pool:
        jobs = [pool.submit(stage, i) for i in range(7)]
        for count, job in enumerate(as_completed(jobs),1):
            job.result()
            progress(start + 3*count)
        return b''.join(job.result() for job in jobs)

progress(21)
for script in ['prepare.py','compile68.py','i18n/scenes.py','i18n/pack.py']:
    args = disks if script == 'prepare.py' else []
    run(sys.executable, '-X', 'utf8', '-B', script, *args)
progress(25)
flags = ['-std=c++20', '-O2', '-fwrapv']
objects = ['build/ops.o','build/ym.o','build/native.o']
if portable:
    flags += ['-Isdk/include','-Wno-c23-extensions','-DMELUSINA_RELEASE']
    objects += ['-static', 'sdk/lib/libSDL2.dll.a','sdk/lib/libpng.a','sdk/lib/libz.a',
                '-Wl,--no-insert-timestamp']
    for path in (sdk/'runtime').iterdir():
        shutil.copyfile(path, out/path.name)
else:
    objects += ['-static-libgcc','-static-libstdc++','-lSDL2','-Wl,-Bstatic','-lpng','-lz','-Wl,-Bdynamic']
    for name in ['SDL2.dll','libwinpthread-1.dll']:
        shutil.copyfile(tool/name,out/name)
    for name, file in [('SDL2','SDL2/LICENSE.txt'),('winpthread','libwinpthread/COPYING'),
                       ('libpng','libpng/LICENSE'),('zlib','zlib/LICENSE')]:
        shutil.copyfile(tool.parent/'share/licenses'/file,out/(name+'-LICENSE.txt'))
shutil.copyfile('vendor/ymfm/LICENSE',out/'ymfm-LICENSE.txt')
shutil.copyfile('i18n/Fusion-Pixel-LICENSE.txt',out/'Fusion-Pixel-LICENSE.txt')

run(compiler,'-c','build/native.s','-o','build/native.o')
for source, target in [('src/ops.cpp','ops'), ('vendor/ymfm/ymfm_opm.cpp','ym')]:
    run(compiler,*flags,'-c',source,'-o',f'build/{target}.o')
progress(30)
run(compiler,*flags,'extract_maps.cpp',*objects,'-o','build/extract_maps.exe')
progress(36)
maps = generate('maps','map',36)
(out/'Naious.map').write_bytes(b'NAIMAP01'+maps+(build/'maps2.map.layers').read_bytes())
run(compiler,*flags,'extract_arena.cpp',*objects,'-o','build/extract_arena.exe')
progress(63)
(out/'Naious.rush').write_bytes(b'NAIRUSH1'+generate('arena','bin',63))
run(tool/'windres.exe','-i','art/launcher.rc','-O','coff','-o','build/launcher.o')
progress(86)
run(compiler,*flags,'src/main.cpp',*objects,'build/launcher.o','-mwindows','-s','-o','build/Naious.exe')
if not portable and (src.parent/'Soundtrack/MP3/Big Band').is_dir():
    sys.path.insert(0,str(src))
    from prepare_band import build as build_band
    build_band(out)
shutil.copyfile(build/'Naious.exe',out/'Naious.exe')
progress(94)

