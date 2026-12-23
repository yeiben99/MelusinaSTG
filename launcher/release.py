"""Verify the embedded build inputs and make the Windows distribution."""
import hashlib
import io
import os
from pathlib import Path
import struct
import zipfile

from package import archive, src, stage, stamp
from soundtrack import validate

output = src/'build/release'
launcher = src/'launcher'
exe = stage/'MelusinaSTG.exe'
package = output/'MelusinaSTG-Windows-x64.zip'
fixed_time = 1577836800

def check(condition, message):
    if not condition:
        raise ValueError(message)

def scan(name, data):
    if name.endswith(('.png','.ico')):
        for chunk in (b'eXIf',b'tEXt',b'iTXt',b'zTXt',b'tIME'):
            check(chunk not in data, f'Image metadata in {name}')
    if name.endswith(('.dll','.exe')):
        check(data.startswith(b'MZ'),name)
        offset=struct.unpack_from('<I',data,60)[0]
        check(data[offset:offset+4]==b'PE\0\0',name)
        if name.endswith('.exe'):
            check(b'Rich' not in data[:offset],name)
            check(b'RSDS' not in data and b'NB10' not in data,name)

def verify(z):
    check(not z.comment and z.testzip() is None,'Invalid ZIP')
    check(len(set(z.namelist()))==len(z.infolist()),'Duplicate entry')
    for item in z.infolist():
        name=item.filename
        check(not item.extra and not item.comment and item.date_time==stamp,name)
        check(not name.startswith('/') and '\\' not in name and ':' not in name and
              '..' not in name.split('/'),name)
        check(Path(name).suffix.lower() not in {
            '.xdf','.img','.hdm','.d88','.rom','.dat','.mp3','.wav','.map','.rush',
            '.sav','.ini','.pdb','.log','.lnk','.pyc','.zip','.bak','.tmp','.bin'},name)
        check(Path(name).name.lower() not in ('rankings.txt','install.txt','language.txt'),name)
        scan(name,z.read(item))

def main():
    source=(stage/'source.zip').read_bytes()
    app=exe.read_bytes()
    check('yeiben99'.encode('utf-16le') in app,'Missing Windows author metadata')
    album=(stage/'BigBand.zip').read_bytes()
    tracklist=validate(album)
    check(album in app and tracklist in app,'Big Band is missing or out of date')
    print('Verified 21 embedded Big Band tracks')
    check(source in app,'The executable has a different source package')
    check(hashlib.sha256(source).hexdigest().upper().encode() in app,'Mismatched revision')
    for path in [launcher/'Naious.png',launcher/'Melusina.png',launcher/'tools.lock',src/'disks.txt']:
        check(path.read_bytes() in app,f'Rebuild the launcher with {path.name}')
    with zipfile.ZipFile(io.BytesIO(source)) as z:
        verify(z)
        print(f'Checked {len(z.namelist())} embedded files')
        check(not any(n.endswith('.exe') for n in z.namelist()),'Unexpected executable')
        check({n for n in z.namelist() if n.endswith('.dll')}=={'sdk/runtime/SDL2.dll'},'Unexpected DLL')
        files={'MelusinaSTG.exe':exe,'README.txt':launcher/'Readme.txt',
               'disks.txt':src/'disks.txt','tools.lock':launcher/'tools.lock'}
        for name in ['SDL2','libpng','zlib','ymfm','Fusion-Pixel']:
            key=name+'-LICENSE.txt'
            path=stage/key
            entry={'Fusion-Pixel':'i18n/'+key,'ymfm':'vendor/ymfm/LICENSE'}.get(name,'sdk/runtime/'+key)
            path.write_bytes(z.read(entry))
            files['Licenses/'+key]=path
        mp3=stage/'dr_mp3-LICENSE.txt'
        block=z.read('vendor/dr_mp3.h').rsplit(b'ALTERNATIVE 2 - MIT No Attribution',1)
        check(len(block)==2,'Missing dr_mp3 notice')
        mp3.write_bytes(b'dr_mp3 - MIT No Attribution\n'+block[1].replace(b'*/',b'').replace(b'/*',b''))
        files['Licenses/'+mp3.name]=mp3
    # The executable already contains a compressed SDK and source archive.
    archive(package,files,zipfile.ZIP_STORED)
    with zipfile.ZipFile(package) as z:
        verify(z)
        check(z.read('MelusinaSTG.exe')==app,'Wrong executable')
    sums=output/'SHA256SUMS.txt'
    sums.write_bytes(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n'
                            for p in (package,exe)).encode('ascii'))
    for path in (package,sums):
        os.utime(path,(fixed_time,fixed_time))
    print(sums.read_text())

if __name__=='__main__':
    main()
