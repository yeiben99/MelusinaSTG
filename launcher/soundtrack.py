"""Pack the prepared 48 kHz Big Band album independently of the game build."""
from pathlib import Path
import hashlib
import io
import os
import zipfile
from package import src, stage, stamp

tracks = [i for i in range(1,23) if i != 19]
names = ['album.txt', *(f'{i:02}.mp3' for i in tracks)]

def audio_frames(data):
    # Keep MPEG frames, including the gapless playback header, byte for byte.
    if data.startswith(b'ID3'):
        n = 0
        for b in data[6:10]:
            if b > 127:
                raise ValueError('Bad ID3 size')
            n = n * 128 + b
        data = data[10+n:]
    if data[-128:-125] == b'TAG':
        data = data[:-128]
    rates = (0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0)
    pos = 0
    while pos < len(data):
        frame = data[pos:pos+4]
        if (len(frame) != 4 or frame[0] != 255 or frame[1] & 254 != 250 or
                frame[2] & 12 != 4 or frame[3] >> 6 == 3 or not rates[frame[2] >> 4]):
            raise ValueError(f'Expected stereo 48 kHz MPEG-1 Layer III at {pos}')
        pos += 3 * rates[frame[2] >> 4] + ((frame[2] >> 1) & 1)
    if pos != len(data) or not pos:
        raise ValueError('Incomplete MP3')
    return data

def manifest(files):
    return ''.join(f'{hashlib.sha256(files[n]).hexdigest()}|{n}\n' for n in names).encode('ascii')

def validate(data):
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        if z.namelist() != names or z.comment or any(
                i.date_time != stamp or i.extra or i.comment for i in z.infolist()):
            raise ValueError('Unexpected album layout')
        files = {n:z.read(n) for n in names}
    rows = files['album.txt'].decode('ascii').splitlines()
    if len(rows) != len(tracks):
        raise ValueError('Missing album entries')
    for track,row in zip(tracks,rows):
        number,frames,gain = row.split()
        audio = files[f'{track:02}.mp3']
        if (int(number) != track or not 0 < int(frames) <= 14400000 or
                not 0 < float(gain) <= 4 or audio != audio_frames(audio)):
            raise ValueError(f'Invalid Big Band track {track}')
    lock = manifest(files)
    if hashlib.sha256(lock).hexdigest() != 'a20ab194928c5fe1942ec447fc9fd2d84a7b6eba448f8926772b26b4965d6452':
        raise ValueError('The prepared tracks do not match the Big Band album.')
    return lock

def build():
    if 'MELUSINA_ALBUM' in os.environ:
        folder = Path(os.environ['MELUSINA_ALBUM'])
    else:
        folder = Path(os.environ['LOCALAPPDATA'])/'MelusinaSTG/PC/Music/Big Band'
    if not (folder/'album.txt').is_file():
        raise SystemExit('Set MELUSINA_ALBUM to the prepared Big Band folder containing album.txt.')
    stage.mkdir(exist_ok=True,parents=True)
    bundle = stage/'BigBand.zip'
    with zipfile.ZipFile(bundle,'w') as z:
        for name in names:
            data = (folder/name).read_bytes()
            info = zipfile.ZipInfo(name,stamp)
            info.create_system = 0
            z.writestr(info, audio_frames(data) if name.endswith('.mp3') else data.replace(b'\r\n',b'\n'))
    lock = validate(bundle.read_bytes())
    (stage/'BigBand.lock').write_bytes(lock)
    print(f'Big Band: {len(tracks)} tracks')

if __name__ == '__main__':
    build()
