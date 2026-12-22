"""Assemble a clean, runnable Windows pack, free of local data and prior assets."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import gzip, hashlib, re, shutil, sys
import PyInstaller

project=Path(__file__).resolve().parent
dist=Path(sys.argv[1]).resolve()
node_license=Path(sys.argv[2]).resolve()
destination=Path(sys.argv[3]).resolve()
assert (dist/'HaeonCraft.exe').is_file()
assert node_license.stat().st_size>100000
site=project/'site'
html=(site/'index.html').read_bytes()
name=re.search(rb'const filename="\./(game-[a-f0-9]{12})"',html)[1].decode()
data=(site/(name+'.bin')).read_bytes()
assert name=="game-"+hashlib.sha256(data).hexdigest()[:12]
assert gzip.decompress((site/(name+'.gz')).read_bytes())==data
files={n:project/n for n in ('play.cmd','host.cjs','README.md','PARTS.md','src/room.js','src/room.wasm',
        'site/index.html','site/'+name+'.bin','site/'+name+'.gz',*[f'site/story-{n}.webp' for n in range(4)])}
files['licenses/Node.txt']=node_license
files['licenses/Python.txt']=Path(sys.base_prefix)/'LICENSE.txt'
files['licenses/PyInstaller.txt']=Path(PyInstaller.__file__).parent.parent/('pyinstaller-'+PyInstaller.__version__+'.dist-info')/'licenses'/'COPYING.txt'
files['runtime/node.exe']=Path(shutil.which('node.exe'))
files.update({'licenses/'+f.name:f for f in (project/'licenses').glob('*.txt')})
for rel,source in files.items():
    target=dist/rel
    target.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(source,target)
with ZipFile(destination,'w',compression=ZIP_DEFLATED,compresslevel=6) as z:
    for file in sorted(dist.rglob('*')):
        if not file.is_file():continue
        rel=file.relative_to(dist).as_posix()
        if rel in files or rel=='HaeonCraft.exe' or rel.startswith('_internal/'):
            assert not re.search(r'\.sqlite|\.log|\.key|\.pem$|\.env',rel)
            z.write(file,'HaeonCraft/'+rel)
with ZipFile(destination) as z:assert z.testzip() is None
print(destination.name,destination.stat().st_size,hashlib.sha256(destination.read_bytes()).hexdigest())
