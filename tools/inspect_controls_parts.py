#!/usr/bin/env python3
"""Read only menu part metadata from a locally extracted DATA/KF4.DAT.
No textures, raw resources or output files are copied or modified.
"""
import argparse
import struct
from pathlib import Path
NAMES=('menu/system_para.dat','menu/option_para.dat','menu/keyconf_para.dat')
def read_records(f,size):
    h=f.read(0x40)
    if len(h)!=0x40: raise ValueError('truncated archive header')
    n=struct.unpack_from('<I',h,4)[0]
    if not 0<n<=min(100000,(size-64)//64): raise ValueError('invalid archive table count')
    files={}
    for _ in range(n):
        e=f.read(64)
        if len(e)!=64: raise ValueError('truncated archive table')
        name=e[:52].split(b'\0')[0].decode('ascii').lower()
        length,_,offset=struct.unpack_from('<III',e,52)
        if name in NAMES:
            if name in files or offset+length>size or length>0x2800: raise ValueError('invalid part file '+name)
            files[name]=(offset,length)
    for name in NAMES:
        if name not in files: raise ValueError('missing '+name)
        offset,length=files[name];f.seek(offset);data=f.read(length)
        if len(data)<16: raise ValueError('short '+name)
        used=struct.unpack_from('<I',data)[0]
        if not 16<=used<=length or (used-16)%96: raise ValueError('invalid part records '+name)
        yield name,[data[i:i+96] for i in range(16,used,96)]
def describe(r):
    x,y=struct.unpack_from('<HH',r,0);x1,y1=struct.unpack_from('<HH',r,16)
    kind,word=r[0x31:0x33];handler=r[0x3e];slot=struct.unpack_from('<b',r,0x3f)[0];blend=r[0x42];cursor=r[0x43]
    return f'kind={kind:2d} handler={handler:2d} slot={slot:3d} word={word:3d} blend={blend} cursor={cursor} alpha={r[0x23]:3d} xy=({(x-0x6c00)/16:6.1f},{(y-0x7900)/16:6.1f}) wh=({(x1-x)/16:6.1f},{(y1-y)/16:6.1f})'
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('archive',type=Path);args=p.parse_args()
    try:
        with args.archive.open('rb') as f:
            for name,records in read_records(f,args.archive.stat().st_size):
                print(name, len(records),'parts')
                for i,r in enumerate(records): print(f'{i:3d}:',describe(r))
    except (OSError,ValueError,struct.error) as e: raise SystemExit('inspect_controls_parts: '+str(e))
if __name__=='__main__': main()
