#!/usr/bin/env python3
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import argparse, struct, tempfile
from pathlib import Path
from kf4_tmx import all_blocks, export, import_png, decode
from kf4_iso_resource import patch, ALIGN
from PIL import Image
from make_controls_title import make, ORIGINAL_SHA
import hashlib

def main():
    p=argparse.ArgumentParser(); p.add_argument('tmx',type=Path); a=p.parse_args(); data=a.tmx.read_bytes()
    with tempfile.TemporaryDirectory() as d:
        d=Path(d)
        for m,_ in all_blocks(data):
            png=d/f"{m['index']}.png"; export(data,m['index'],png); assert import_png(data,m['index'],png)==data
        print('PASS: byte-identical PNG roundtrip for every block')
        idx=18; m,pix,pal,_=decode(data,idx); png=d/'18.png'; edited=d/'edit.png'
        with Image.open(png) as im:
            im.load(); im.putpixel((0,0),(pix[0]+1)%len(pal)); im.save(edited,transparency=im.info['transparency'])
        new=import_png(data,idx,edited); diff=[i for i,(x,y) in enumerate(zip(data,new)) if x!=y]; assert diff==[m['offset']+32]
        print('PASS: single pixel edit affects exactly one byte of original TMX')
        if hashlib.sha256(data).hexdigest()==ORIGINAL_SHA:
            title,alpha=make(data); title_path=d/'controls.png'; title.save(title_path,transparency=alpha)
            modified=import_png(data,18,title_path); changed=[i for i,(x,y) in enumerate(zip(data,modified)) if x!=y]
            assert len(modified)==len(data) and changed and all(m['offset']+32<=i<m['offset']+32+m['size'] for i in changed)
            print('PASS: Controls draft alters only block 18 pixel indices; original palette preserved')
        alloc=(len(data)+ALIGN-1)//ALIGN*ALIGN; total=ALIGN+alloc+ALIGN
        raw=bytearray(b'\xA5'*total); raw[:128]=bytes(128); struct.pack_into('<III',raw,0,total,1,0); raw[64:64+13]=b'menu/menu.tmx'; struct.pack_into('<III',raw,64+52,len(data),alloc,ALIGN); raw[ALIGN:ALIGN+len(data)]=data
        ref=d/'ref.dat'; ref.write_bytes(raw); iso=d/'test.bin'; prefix=b'\x11'*65536; suffix=b'\x33'*8192; iso.write_bytes(prefix+raw+suffix)
        before=iso.read_bytes(); backup=d/'backup.tmx'
        with iso.open('r+b') as f: assert patch(f,len(prefix),total,ref,'menu/menu.tmx',new,apply=False)==2048
        assert iso.read_bytes()==before
        with iso.open('r+b') as f: assert patch(f,len(prefix),total,ref,'menu/menu.tmx',new,backup=backup,apply=True)==2048
        want=bytearray(before); want[len(prefix)+ALIGN:len(prefix)+ALIGN+len(data)]=new; assert iso.read_bytes()==want and backup.read_bytes()==data
        try:
            with iso.open('r+b') as f: patch(f,len(prefix),total,ref,'menu/menu.tmx',data[:-1]+b'\x00',backup=d/'bad',apply=True)
        except ValueError: pass
        else: raise AssertionError('unknown current accepted')
        assert iso.read_bytes()==want and not (d/'bad').exists()
        with iso.open('r+b') as f: patch(f,len(prefix),total,ref,'menu/menu.tmx',data,expected=new,backup=d/'restore.tmx',apply=True)
        assert iso.read_bytes()==before
        print('PASS: dry run, exact sector patch, backup, unexpected version rejection, restoration')
if __name__=='__main__': main()
