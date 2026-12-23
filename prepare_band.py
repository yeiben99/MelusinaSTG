"""Prepare portable MP3 copies. Requires ffmpeg when rebuilding the optional album."""
from pathlib import Path
import re, shutil, subprocess as sp, sys
from concurrent.futures import ThreadPoolExecutor

root = Path(__file__).resolve().parents[1]
source = root / 'Soundtrack/MP3/Big Band'
cut = {2,5,6,7,8,9,10,12,13,14}
tracks = [i for i in range(1,23) if i!=19]

def analyse(path):
    # Count decoded samples rather than relying on rounded MP3/ID3 durations.
    r = sp.run(['ffmpeg','-hide_banner','-nostats','-i',path,'-map','0:a:0',
                '-af','aresample=48000,ebur128=peak=true:framelog=verbose',
                '-ac','2','-f','s16le','-'],capture_output=True,check=True)
    stats = r.stderr.decode('utf8','replace').split('Summary:')[-1]
    return (len(r.stdout)//4, float(re.search(r'I:\s+(-?[.0-9]+) LUFS',stats)[1]),
            float(re.search(r'Peak:\s+(-?[.0-9]+) dBFS',stats)[1]))

def prepare(out, i):
    matches = list(source.glob(f'{i:02}*.mp3'))
    if len(matches)!=1: raise ValueError(f'Expected one MP3 for track {i}: {matches}')
    path, dest = matches[0], out/f'{i:02}.mp3'
    frames, level, peak = analyse(path)
    original = frames
    if i in cut:
        frames -= 4*48000
        assert frames > 96000
        sp.run(['ffmpeg','-v','error','-y','-i',path,'-map','0:a:0','-map_metadata','-1',
                '-af',f'aresample=48000,atrim=end_sample={frames},afade=t=out:ss={frames-96000}:ns=96000',
                '-ac','2','-c:a','libmp3lame','-b:a','320k',dest],check=True)
        measured, level, peak = analyse(dest)
        if measured != frames: raise ValueError((path,frames,measured))
    else:
        shutil.copyfile(path,dest)
    gain = 10**(min(-19-level,-4-peak)/20)
    print(f'{i:02}: {original/48000:.3f}s -> {frames/48000:.3f}s  {level:.1f} LUFS  gain {gain:.4f}',flush=True)
    return f'{i} {frames} {gain:.7f}\n'

def build(folder):
    if not source.is_dir():return
    out=folder/'Music/Big Band'
    if out.resolve()==source.resolve():raise ValueError('Source is read-only')
    out.mkdir(parents=True,exist_ok=True)
    with ThreadPoolExecutor(4) as pool:
        rows=list(pool.map(lambda i:prepare(out,i),tracks))
    (out/'album.txt').write_text(''.join(rows),encoding='ascii')
if __name__=='__main__':
    build(Path(sys.argv[1]) if len(sys.argv)>1 else root/'PC')
