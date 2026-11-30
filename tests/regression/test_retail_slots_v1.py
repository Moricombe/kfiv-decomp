#!/usr/bin/env python3
"""Host tests using user's actual EE objects (do before rebuilding)."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import zipfile
import argparse
import os
import subprocess
from retail_slots import Obj, asm_pad, predict, verify, slots, require


def fixture(obj, path, positions, size):
    # Test-only writer, not used by production linker. It makes a shifted
    # fixture to exercise inverse prediction on thousands of real relocs.
    text,ro,_=predict(obj,positions,size)
    buf=bytearray(obj.buf)
    h=struct.unpack_from('<16sHHIIIIIHHHHHH',buf)
    def section(name, data):
        i=obj.names.index(name); sh=obj.sh[i]; a=max(1,sh[8])
        at=(len(buf)+a-1)//a*a;buf.extend(b'\0'*(at-len(buf)));buf.extend(data)
        struct.pack_into('<II',buf,h[6]+40*i+16,at,len(data))
    section('.text',text);section('.rodata',ro)
    sy=[]
    for n,x in zip(obj.sn,obj.sy):
        x=list(x)
        if x[5]==obj.t and x[3]&15==2:x[1]=positions[n]
        sy.append(struct.pack('<IIIBBH',*x))
    section('.symtab',b''.join(sy))
    for sec,rr in obj.rels.items():
        data=[]
        for o,i,t in rr:
            if sec=='.text':n,d=obj.locate(o);o=positions[n]+d
            data.append(struct.pack('<II',o,(i<<8)|t))
        section('.rel'+sec,b''.join(data))
    path.write_bytes(buf)
    return Obj(path)


def check(base,mod,work):
    for x in (base,mod):
        verify(x,x,x)
        # Add eight bytes per preceding function and round-trip into the
        # real EE object layout; covers J26, HI/LO, R32 jump-table targets.
        pos={n:o+8*i for i,(n,o) in enumerate(zip(x.order,x.starts))}
        shifted=fixture(x,work/'shifted.o',pos,len(x.section('.text'))+8*len(pos))
        verify(shifted,x,shifted)
        verify(x,shifted,x)
        print('PASS: identity and inverse layout verification:',x.path.name,len(x.funcs),'functions',sum(map(len,x.rels.values())),'relocations')
        asm=''.join('\t.ent '+n+'\n'+n+':\n\t.end '+n+'\n' for n in x.order)
        assert asm_pad(asm,pos).count('.org ')==len(pos)
        try:asm_pad(asm.replace('.ent ','.unknown ',1),pos)
        except ValueError:pass
        else:raise AssertionError('missing directive accepted')
    try:slots(base,mod)
    except ValueError as e:print('PASS: original oversized probe rejected:',e)
    else:print('Current object already fits original slots')
    # Corrupt code in a function without altering its size or relocations.
    broken=bytearray(mod.buf); o=mod.sh[mod.t][4];broken[o]^=1
    p=work/'bad.o';p.write_bytes(broken)
    try:verify(mod,mod,Obj(p))
    except ValueError:print('PASS: instruction mutation rejected')
    else:raise AssertionError('changed machine code accepted')


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--probe',type=Path,help='original relocation_probe.zip');a=p.parse_args()
    root=Path(__file__).resolve().parents[2]
    name='build/mod/objects/src/game/ui/menu_screens.c.o'
    bname=name.replace('/mod/','/mod/baseline/',1)
    with TemporaryDirectory() as temp:
        w=Path(temp)
        if a.probe:
            with zipfile.ZipFile(a.probe) as z:
                (w/'base.o').write_bytes(z.read(bname));(w/'mod.o').write_bytes(z.read(name))
            base,mod=Obj(w/'base.o'),Obj(w/'mod.o')
        else:base,mod=Obj(root/bname),Obj(root/name)
        check(base,mod,w)
        if (root/'src/mod/fov.c').is_file():
            exe=w/'test_fov'
            subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2','-Wall','-Wextra','-Werror',
                            '-I'+str(root/'src/mod'),str(root/'tests/host/retail_slots_v1/test_fov.c'),'-lm','-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
if __name__=='__main__':main()
