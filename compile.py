"""Incremental WebAssembly build. Set EMSDK to a configured Emscripten SDK."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os,subprocess,sys

root=Path(__file__).resolve().parent
src=root/'engine'
sdk=Path(os.environ['EMSDK'])
os.environ['EM_CONFIG']=str(sdk/'.emscripten')
out=Path(os.environ.get('CRAFT_BUILD',root/'build')).resolve()
out.mkdir(exist_ok=True,parents=True)
em=[sys.executable,'-X','utf8','-B',str(sdk/'upstream'/'emscripten'/'em++.py'),'-std=c++20','-O3','-fexceptions']
targets='physics model stream virtual animation matching replica world geometry room_web web'.split()
def compile_file(name):
    f=src/(name+'.cpp')
    obj=out/(name+'.o')
    deps=out/(name+'.d')
    if obj.exists() and deps.exists():
        line=deps.read_text().replace(chr(92)+'\n',' ')
        items=line.split(': ',1)[-1].split()
        if items and all((src/p).exists() and (src/p).stat().st_mtime <= obj.stat().st_mtime for p in items):
            return obj
    print('Building',name,flush=True)
    subprocess.run([*em,'-MMD','-MF',str(deps),'-c',f.name,'-o',str(obj)],cwd=src,check=True)
    return obj

with ThreadPoolExecutor(max_workers=3) as pool:
    objects=list(pool.map(compile_file,targets))
flags=['-sALLOW_MEMORY_GROWTH','-sMODULARIZE','-sEXPORT_NAME=Haeon','-sEXPORTED_FUNCTIONS=_malloc,_free,_hn',
       '-sEXPORTED_RUNTIME_METHODS=FS,UTF8ToString,HEAPU8','-sSTACK_SIZE=2097152','-sENVIRONMENT=web,node','-sFILESYSTEM=1','--no-entry']
subprocess.run([*em,*map(str,objects[:-1]),*flags,'-o',str(out/'room.js')],cwd=src,check=True)
subprocess.run([*em,*map(str,objects[:-2]),str(objects[-1]),*flags,'-o',str(out/'haeon.js')],cwd=src,check=True)
for filename in ('haeon.js','haeon.wasm','room.js','room.wasm'):
    (root/'src'/filename).write_bytes((out/filename).read_bytes())
    print(filename,(out/filename).stat().st_size)
