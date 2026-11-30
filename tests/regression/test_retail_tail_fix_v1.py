#!/usr/bin/env python3
"""Test the tail fix against real user EE objects; no EE code is executed.
The synthetic section extension is ONLY a fixture for strict verification.
"""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import zipfile
from retail_slots import Obj, slots, asm_pad, predict_sections, verify

SRC='src/game/player/player_update.c'
BASE='build/mod/baseline/objects/'+SRC+'.o'
RAW='build/mod/objects/'+SRC+'.o'
ASM=RAW[:-2]+'.s'
FIX=RAW[:-2]+'.fixed.o'


def rejected(fn):
    try: fn()
    except ValueError: return
    raise AssertionError('strict verifier accepted corrupted data')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--probe',type=Path,required=True,help='archive from before tail fix')
    args=p.parse_args()
    with TemporaryDirectory() as t, zipfile.ZipFile(args.probe) as z:
        w=Path(t)
        def load(n,label):
            p=w/label;p.write_bytes(z.read(n));return Obj(p)
        b,r,f=load(BASE,'base.o'),load(RAW,'raw.o'),load(FIX,'fixed.o')
        pos=slots(b,r);size=len(b.section('.text'))
        data,rels=predict_sections(r,pos,size)
        actual=f.section('.text');missing=size-len(actual)
        assert missing==144 and len(pos)==25
        assert data['.text']==actual+b'\0'*missing
        assert all(f.section(s)==v for s,v in data.items() if s!='.text')
        rejected(lambda:verify(b,r,f))
        asm=z.read(ASM).decode();old=asm_pad(asm,pos);new=asm_pad(asm,pos,size)
        assert new==old+'\n\t.text\n\t.org 0x%x,0\n'%size
        assert old.count('.org ')==len(pos)
        assert old==z.read(FIX[:-2]+'.s').decode()
        print('PASS: real EE probe: 25 functions, 144 missing zero bytes, exact existing assembler output; explicit terminal .org')
        # Add a synthetic .text payload at EOF (test only). No machine code,
        # symbol, relocation or other section is modified.
        buf=bytearray(f.buf);align=f.sh[f.t][8];at=(len(buf)+align-1)//align*align
        buf.extend(b'\0'*(at-len(buf)));buf.extend(actual+b'\0'*missing)
        shoff=struct.unpack_from('<I',buf,32)[0]
        struct.pack_into('<II',buf,shoff+40*f.t+16,at,size)
        fixed=w/'synthetic-tail.o';fixed.write_bytes(buf)
        verify(b,r,Obj(fixed))
        print('PASS: full unchanged strict verifier accepts zero-extended fixture: %d relocations, all symbols and allocated sections'%sum(map(len,f.rels.values())))
        for off in (0,len(actual),size-1):
            bad=bytearray(buf);bad[at+off]^=1;fixed.write_bytes(bad)
            rejected(lambda:verify(b,r,Obj(fixed)))
        print('PASS: instruction and padding corruption still rejected; original truncated object still rejected')
        # No change to the historical 2-arg API. Exact-fit units also receive
        # a terminal .org at their already correct size (zero additional bytes).
        ident={n:b.funcs[n][0] for n in b.order}
        assert asm_pad(asm,ident,size).endswith('\t.org 0x%x,0\n'%size)
        rejected(lambda:asm_pad(asm,pos,size-1))
        print('PASS: backward-compatible API, exact-fit terminal size and invalid size rejection')

if __name__=='__main__':main()
