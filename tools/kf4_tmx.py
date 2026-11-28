#!/usr/bin/env python3
"""KFIV TMX: lossless indexed PNG export/import (PSMT8/4, CSM1 PSMCT32)."""
import argparse, hashlib, json, sys
from pathlib import Path
from inspect_native_menu import blocks
from PIL import Image

def sha(x): return hashlib.sha256(x).hexdigest()
def require(ok,msg):
    if not ok: raise ValueError(msg)
def all_blocks(data):
    result=list(blocks(data))
    require(len({m['offset'] for m,b in result})==len(result),'duplicate block offsets')
    return result
def decode(data,index):
    bs=all_blocks(data); require(0<=index<len(bs),'invalid block index')
    m,b=bs[index]; psm=m['psm']; n=m['w']*m['h']; count=256 if psm==19 else 16
    require(psm in (19,20) and m['cpsm']==0 and m['csm']==0 and m['csa']==0,'unsupported indexed format')
    size=n if psm==19 else (n+1)//2
    require(m['size']==size and len(b)>=32+size+count*4,'unexpected block layout')
    order=[(i&0xe7)|((i&8)<<1)|((i&16)>>1) if psm==19 else i for i in range(count)]
    pixels=b[32:32+size]; clut=b[32+size:32+size+count*4]
    indices=pixels if psm==19 else bytes(v for x in pixels for v in (x&15,x>>4))[:n]
    palette=[clut[i*4:i*4+4] for i in order]
    return m,indices,palette,order

def rgb_alpha(pal):
    return [v for c in pal for v in c[:3]], bytes(min(255,2*c[3]) for c in pal)
def export(data,index,path):
    m,indices,pal,_=decode(data,index); rgb,alpha=rgb_alpha(pal)
    im=Image.frombytes('P',(m['w'],m['h']),indices); im.putpalette(rgb+[0]*(768-len(rgb)))
    require(not path.exists(),'output already exists')
    with path.open('xb') as f: im.save(f,format='PNG',transparency=alpha,bits=8 if m['psm']==19 else 4)

def import_png(data,index,path,replace_palette=False):
    m,old,pal,order=decode(data,index); rgb,alpha=rgb_alpha(pal); count=len(pal)
    with Image.open(path) as im:
        require(im.format=='PNG' and im.mode=='P','use an indexed PNG (mode P), not RGB/RGBA')
        require(im.size==(m['w'],m['h']),'dimensions differ')
        require(im.palette is not None and im.palette.mode=='RGB','expected RGB PNG palette')
        indices=im.tobytes(); require(max(indices)<count,'index outside GS palette')
        prgb=im.getpalette(); require(prgb is not None and len(prgb)>=count*3,'PNG palette too short')
        t=im.info.get('transparency',b'')
        if isinstance(t,int): t=bytes(0 if i==t else 255 for i in range(count))
        require(isinstance(t,bytes),'unsupported transparency'); pa=t.ljust(count,b'\xff')[:count]
        prgb=prgb[:count*3]
        require(replace_palette or (prgb==rgb and pa==alpha),'palette differs; use --replace-palette intentionally')
        newpal=[]
        for i,c in enumerate(pal):
            a=c[3] if pa[i]==alpha[i] else (pa[i]+1)//2
            newpal.append(bytes(prgb[i*3:i*3+3])+bytes([a]))
    out=bytearray(data); base=m['offset']+32
    if m['psm']==19: out[base:base+m['size']]=indices
    else:
        packed=bytearray(out[base:base+m['size']]);
        for i,v in enumerate(indices):
            j=i//2; packed[j]=(packed[j]& (0x0f if i&1 else 0xf0)) | (v<<4 if i&1 else v)
        out[base:base+m['size']]=packed
    for i,c in enumerate(newpal):
        p=base+m['size']+order[i]*4; out[p:p+4]=c
    return bytes(out)

def main():
    p=argparse.ArgumentParser(description=__doc__); s=p.add_subparsers(dest='cmd',required=True)
    q=s.add_parser('list'); q.add_argument('tmx',type=Path)
    q=s.add_parser('export'); q.add_argument('tmx',type=Path); q.add_argument('index',type=int); q.add_argument('png',type=Path)
    q=s.add_parser('import'); q.add_argument('tmx',type=Path); q.add_argument('index',type=int); q.add_argument('png',type=Path); q.add_argument('output',type=Path); q.add_argument('--replace-palette',action='store_true')
    q=s.add_parser('roundtrip'); q.add_argument('tmx',type=Path)
    a=p.parse_args(); data=a.tmx.read_bytes()
    if a.cmd=='list':
        for m,b in all_blocks(data): print(f"{m['index']:2d} {m['w']:4d}x{m['h']:<4d} PSM=0x{m['psm']:02x} offset=0x{m['offset']:x} TEX0={m['tex0']}")
    elif a.cmd=='export': export(data,a.index,a.png); print('EXPORT OK:',a.png)
    elif a.cmd=='import':
        new=import_png(data,a.index,a.png,a.replace_palette)
        require(len(new)==len(data),'size changed');
        with a.output.open('xb') as f: f.write(new)
        print('IMPORT OK:',a.output,'changed bytes:',sum(x!=y for x,y in zip(data,new)))
    else:
        import tempfile
        with tempfile.TemporaryDirectory() as d:
            for m,_ in all_blocks(data):
                png=Path(d)/f"{m['index']}.png"; export(data,m['index'],png)
                require(import_png(data,m['index'],png)==data,f"roundtrip mismatch block {m['index']}")
            print(f'ROUNDTRIP OK: {len(all_blocks(data))} blocks; SHA256 {sha(data)}')
if __name__=='__main__':
    try: main()
    except (ValueError,OSError) as e: sys.exit('kf4_tmx: '+str(e))
