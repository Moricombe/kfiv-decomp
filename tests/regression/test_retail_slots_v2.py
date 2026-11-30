#!/usr/bin/env python3
"""Verify real EE object relocation predictions and extracted C helpers."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile
import os
from retail_slots import Obj, slots, predict_sections, verify, SlotOverflow, asm_pad, word
ROOT=Path(__file__).resolve().parents[2]
UNITS=['src/game/core/game_loop.c.o','src/game/player/player_update.c.o','src/game/player/magic_ladder.c.o','src/game/input/input.c.o','src/game/core/game.c.o']

def fixture(obj, path, pos, size):
    # Test-only synthetic writer. Production uses the EE assembler.
    payloads,_=predict_sections(obj,pos,size)
    buf=bytearray(obj.buf)
    h=struct.unpack_from('<16sHHIIIIIHHHHHH',buf)
    def section(name,data):
        i=obj.names.index(name); a=max(1,obj.sh[i][8]); at=(len(buf)+a-1)//a*a
        buf.extend(b'\0'*(at-len(buf)));buf.extend(data)
        struct.pack_into('<II',buf,h[6]+40*i+16,at,len(data))
    for n,data in payloads.items():section(n,data)
    sy=[]
    for n,x in zip(obj.sn,obj.sy):
        x=list(x)
        if x[5]==obj.t and x[3]&15==2:x[1]=pos[n]
        sy.append(struct.pack('<IIIBBH',*x))
    section('.symtab',b''.join(sy))
    for sec,rr in obj.rels.items():
        data=[]
        for o,i,t in rr:
            if sec=='.text':n,d=obj.locate(o);o=pos[n]+d
            data.append(struct.pack('<II',o,(i<<8)|t))
        section('.rel'+sec,b''.join(data))
    path.write_bytes(buf)
    return Obj(path)

def check_table(obj, shifted, pos):
    # Independently check section-text pointers in the data/jump tables.
    for sec in ('.data','.rodata'):
        for off,i,t in obj.rels.get(sec,[]):
            if obj.sy[i][5]!=obj.t:continue
            assert t==2
            target=word(obj.section(sec),off)
            match=[(n,o) for n,(o,z) in obj.funcs.items() if o<=target<o+z]
            assert len(match)==1
            n,o=match[0]
            assert word(shifted.section(sec),off)==pos[n]+target-o

def reject(fn):
    try:fn()
    except ValueError:return
    raise AssertionError('corruption accepted')

def check_obj(obj,w):
    verify(obj,obj,obj)
    pos={n:o+8*i for i,(n,o) in enumerate(zip(obj.order,obj.starts))}
    shifted=fixture(obj,w/'shift.o',pos,len(obj.section('.text'))+8*len(pos))
    check_table(obj,shifted,pos)
    verify(shifted,obj,shifted);verify(obj,shifted,obj)
    for sec in ('.text','.data','.rodata'):
        if sec not in obj.names or not obj.section(sec):continue
        broken=bytearray(shifted.buf);off=shifted.sh[shifted.names.index(sec)][4];broken[off]^=1
        (w/'bad.o').write_bytes(broken)
        reject(lambda:verify(shifted,obj,Obj(w/'bad.o')))
    asm=''.join('\t.ent '+n+'\n'+n+':\n\t.end '+n+'\n' for n in obj.order)
    assert asm_pad(asm,pos).count('.org ')==len(pos)
    print('PASS:',obj.path.name,len(obj.funcs),'functions;',sum(map(len,obj.rels.values())),'relocations')

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--probe',type=Path);ap.add_argument('--helpers-only',action='store_true');a=ap.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        w=Path(temp)
        if not a.helpers_only:
            z=zipfile.ZipFile(a.probe) if a.probe else None
            try:
                def load(name,label):
                    if z:
                        if name not in z.namelist():return None
                        p=w/(label+'-'+Path(name).name);p.write_bytes(z.read(name))
                    else:
                        p=ROOT/name
                        if not p.exists():return None
                    return Obj(p)
                for unit in UNITS:
                    b=load('build/mod/baseline/objects/'+unit,'base');m=load('build/mod/objects/'+unit,'mod')
                    assert b is not None,unit
                    check_obj(b,w)
                    if m is None:
                        assert unit.endswith('/game.c.o'),unit
                        continue
                    check_obj(m,w)
                    try:pos=slots(b,m)
                    except SlotOverflow as exc:print('SIZE-ONLY FALLBACK:',unit,exc)
                    else:
                        fixed=fixture(m,w/'fixed.o',pos,len(b.section('.text')))
                        verify(b,m,fixed);check_table(m,fixed,pos)
                        print('PASS: retail layout for',unit)
            finally:
                if z:z.close()
        exe=w/'helpers'
        subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2','-Wall','-Wextra','-Werror','-I'+str(ROOT/'src/mod'),str(ROOT/'tests/host/retail_slots_v2/test_helpers.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
if __name__=='__main__':main()
