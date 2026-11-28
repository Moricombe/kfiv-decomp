#!/usr/bin/env python3
"""Read-only KFIV US menu metadata and approximate texture crops. Python stdlib only."""
import argparse
import base64
import hashlib
import html
import json
import math
import struct
import zlib
from pathlib import Path

HANDLERS = {0:'Keep',1:'PulseYellow',2:'OnlySlot',3:'OnlySlot',4:'OnlySlotNudged',5:'ExceptSlotNudged',6:'Hide',7:'Fade',20:'ShowIfBitSet',21:'ShowIfOptionChosen',22:'SizeToLevel',23:'ShowIfFlagSet',24:'ColorFromNumber',25:'DimSlot',28:'OnlySlot',29:'OnlySlot',30:'SetBlendNormal',31:'PulseBlue',32:'SetColumn',33:'MoveDownRows'}
PREVIEW = {'menu/option_para.dat','menu/system_para.dat','menu/keyconf_para.dat','menu/main_para.dat'}

PART_FILES = {'menu/shop_a_para.dat', 'menu/item_para.dat', 'menu/status_para.dat', 'menu/tune_mess_para.dat', 'menu/equip_para.dat', 'menu/tune_para.dat', 'menu/shop_g2_para.dat', 'menu/equip_g2_para.dat', 'menu/equip_a_para.dat', 'menu/recol_g2_para.dat', 'menu/slot_para.dat', 'menu/recol_a_para.dat', 'menu/item_sel_para.dat', 'menu/equip_m2_para.dat', 'menu/shop_mess_para.dat', 'menu/shop_para.dat', 'menu/mc_mess_para.dat', 'menu/equip_m_para.dat', 'menu/mc_para.dat', 'menu/magic_para.dat', 'menu/preshop_para.dat', 'menu/pretune_para.dat', 'menu/recol_para.dat', 'menu/keyconf_para.dat', 'menu/tune_s_para.dat', 'menu/equip_s_para.dat', 'menu/option_para.dat', 'menu/image_para.dat', 'menu/main_para.dat', 'menu/system_para.dat', 'menu/keylist_para.dat', 'menu/data_para.dat', 'menu/bright_para.dat', 'menu/shop_g_para.dat', 'menu/recol_g_para.dat', 'menu/equip_g_para.dat'}

def u32(data, offset): return struct.unpack_from('<I',data,offset)[0]
def u64(data, offset): return struct.unpack_from('<Q',data,offset)[0]
def f32(data, offset): return struct.unpack_from('<f',data,offset)[0]

def read_archive(path):
    size=path.stat().st_size
    with path.open('rb') as f:
        header=f.read(64)
        if len(header)!=64: raise ValueError('short KF4.DAT header')
        n=u32(header,4)
        if not 0<n<=min(100000,(size-64)//64): raise ValueError('invalid file count')
        entries={}
        for i in range(n):
            r=f.read(64)
            name=r[:52].split(b'\0')[0].decode('ascii').lower()
            length,_,off=struct.unpack_from('<III',r,52)
            if name in PART_FILES or name=='menu/menu.tmx':
                if name in entries or off+length>size or length>4*1024*1024: raise ValueError('invalid resource '+name)
                entries[name]=(off,length)
        if not PREVIEW.issubset(entries) or 'menu/menu.tmx' not in entries: raise ValueError('required menu resources missing')
        data={}
        for name,(off,length) in entries.items():
            f.seek(off); data[name]=f.read(length)
            if len(data[name])!=length: raise ValueError('short resource '+name)
        return data

def records(data):
    if len(data)<16: raise ValueError('short part header')
    used=u32(data,0)
    if not 16<=used<=len(data) or (used-16)%96: raise ValueError('bad part size')
    for i,off in enumerate(range(16,used,96)):
        p=data[off:off+96]
        x,y,z=struct.unpack_from('<HHI',p,0); xx,yy,zz=struct.unpack_from('<HHI',p,16)
        yield dict(index=i,kind=p[0x31],word=p[0x32],handler=p[0x3e],slot=struct.unpack_from('<b',p,0x3f)[0],blend=p[0x42],cursor=p[0x43],rgba=list(p[0x20:0x24]),xy=[(x-0x6c00)/16,(y-0x7900)/16,(xx-0x6c00)/16,(yy-0x7900)/16],z=[z,zz],uv=[f32(p,8),f32(p,12),f32(p,24),f32(p,28)],q=f32(p,36),tex0=f'{u64(p,40):016X}',raw_hex=p.hex())

def tex_fields(t):
    return dict(tbp=t&0x3fff,psm=(t>>20)&63,w=1<<((t>>26)&15),h=1<<((t>>30)&15),cbp=(t>>37)&0x3fff,cpsm=(t>>51)&15,csm=(t>>55)&1,csa=(t>>56)&31)

def blocks(data):
    if len(data)<16: raise ValueError('short TMX header')
    n=u32(data,4)
    if not 0<n<=66 or 16+16*n>len(data): raise ValueError('bad TMX count')
    offsets=[u32(data,16+16*i) for i in range(n)]
    if any(o<16+16*n or o+32>len(data) for o in offsets): raise ValueError('bad TMX block offset')
    for i,o in enumerate(offsets):
        end=min([v for v in offsets if v>o]+[len(data)])
        b=data[o:end]; t=u64(b,16); size=u32(b,4)
        if size>len(b)-32: raise ValueError('short TMX image '+str(i))
        yield dict(index=i,offset=o,tex0=f'{t:016X}',size=size,**tex_fields(t)),b

def rgba_image(meta,b):
    w,h,psm,size=meta['w'],meta['h'],meta['psm'],meta['size']
    if w*h>1024*1024: raise ValueError('large texture')
    pixels=b[32:32+size]; clut=b[32+size:]; n=w*h
    def color(c): return bytes((c[0],c[1],c[2],min(255,c[3]*2)))
    if psm in (0x13,0x14):
        if meta['cpsm']!=0 or meta['csm']!=0: raise ValueError('unsupported CLUT format')
        colors=256 if psm==0x13 else 16
        if len(clut)<colors*4 or len(pixels)<(n if psm==0x13 else (n+1)//2): raise ValueError('short pixels or CLUT')
        if psm==0x13:
            palette=[color(clut[j*4:j*4+4]) for j in ((i&0xe7)|((i&8)<<1)|((i&16)>>1) for i in range(colors))]
            indices=pixels[:n]
        else:
            palette=[color(clut[i*4:i*4+4]) for i in range(colors)]
            indices=(v for byte in pixels[:(n+1)//2] for v in (byte&15,byte>>4))
        return b''.join(palette[i] for i in indices)[:n*4]
    if psm==0 and len(pixels)>=n*4: return b''.join(color(pixels[i:i+4]) for i in range(0,n*4,4))
    if psm==1 and len(pixels)>=n*3: return b''.join(pixels[i:i+3]+b'\xff' for i in range(0,n*3,3))
    raise ValueError('unsupported pixel format or truncated image')

def png(w,h,rgba):
    def chunk(k,d): return struct.pack('>I',len(d))+k+d+struct.pack('>I',zlib.crc32(k+d)&0xffffffff)
    raw=b''.join(b'\0'+rgba[y*w*4:(y+1)*w*4] for y in range(h))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b'')

def crop(p, textures, cache):
    # Raw ST/Q sampling preview, without GS blending, tint, or handlers.
    t=tex_fields(int(p['tex0'],16)); key=(t['tbp'],t['psm'],t['w'],t['h'],t['cbp'] if t['psm'] in (19,20) else None)
    matches=[(m,b) for m,b in textures if (m['tbp'],m['psm'],m['w'],m['h'],m['cbp'] if m['psm'] in (19,20) else None)==key]
    if len(matches)!=1: raise ValueError('no unique TEX0 texture block')
    m,b=matches[0]; w,h=m['w'],m['h']; q=p['q']
    if not math.isfinite(q) or q<=0 or not all(math.isfinite(v) for v in p['uv']): raise ValueError('invalid ST/Q')
    s0,t0,s1,t1=(v/q for v in p['uv'])
    if min(s0,s1,t0,t1)<-0.01 or max(s0,s1,t0,t1)>1.01: raise ValueError('UV outside atlas')
    x0,x1=sorted((round(s0*w),round(s1*w))); y0,y1=sorted((round(t0*h),round(t1*h)))
    x0=max(0,x0); x1=min(w,x1); y0=max(0,y0); y1=min(h,y1)
    if x1<=x0 or y1<=y0: raise ValueError('empty texture crop')
    if m['index'] not in cache: cache[m['index']]=rgba_image(m,b)
    pix=cache[m['index']]; xs=range(x0,x1) if s0<=s1 else range(x1-1,x0-1,-1); ys=range(y0,y1) if t0<=t1 else range(y1-1,y0-1,-1)
    out=b''.join(pix[(y*w+x)*4:(y*w+x+1)*4] for y in ys for x in xs)
    return m['index'],png(x1-x0,y1-y0,out)

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('archive',type=Path); ap.add_argument('output',type=Path); a=ap.parse_args()
    data=read_archive(a.archive); atlas=data.pop('menu/menu.tmx'); textures=list(blocks(atlas))
    parts={name:list(records(b)) for name,b in sorted(data.items())}
    a.output.mkdir(parents=True,exist_ok=True)
    report=dict(format='KFIV native menu metadata v1',parts=parts,resource_sha256={name:hashlib.sha256(b).hexdigest() for name,b in data.items()},texture_blocks=[m for m,b in textures],atlas_sha256=hashlib.sha256(atlas).hexdigest())
    # JSON permits no nonfinite numbers, so preserve abnormal float fields as strings.
    def finite(o):
        if isinstance(o,float) and not math.isfinite(o): return str(o)
        if isinstance(o,list): return [finite(v) for v in o]
        if isinstance(o,dict): return {k:finite(v) for k,v in o.items()}
        return o
    (a.output/'menu-parts.json').write_text(json.dumps(finite(report),indent=2),encoding='utf-8')
    cache={}; pages=['<!doctype html><meta charset="utf-8"><title>KFIV native sprites</title><style>body{background:#181a1e;color:#eee;font:14px monospace}article{display:inline-flex;vertical-align:top;flex-direction:column;width:310px;min-height:130px;margin:4px;padding:8px;border:1px solid #777}img{object-fit:contain;object-position:left top;max-width:300px;max-height:120px;image-rendering:pixelated;background:#050505}</style><h1>Native menu sprite inventory</h1><p>Raw texture crops: no GS blend, tint, or dynamic handlers. Missing previews are reported, never substituted.</p>']
    for name in sorted(PREVIEW):
        pages.append('<h2>'+html.escape(name)+'</h2>')
        for p in parts[name]:
            label=f"#{p['index']} kind={p['kind']} handler={p['handler']} {HANDLERS.get(p['handler'],'')} slot={p['slot']} word={p['word']} blend={p['blend']} xy={p['xy']}"
            pages.append('<article><b>'+html.escape(label)+'</b>')
            if p['kind']==0:
                try:
                    block,img=crop(p,textures,cache); pages.append(f'<small>TMX block {block}</small><img src="data:image/png;base64,{base64.b64encode(img).decode()}">')
                except ValueError as e: pages.append('<small>'+html.escape(str(e))+'</small>')
            else: pages.append('<small>Original font word or number; no texture crop</small>')
            pages.append('</article>')
    (a.output/'menu-preview.html').write_text('\n'.join(pages),encoding='utf-8')
    print(f'OK: {len(parts)} part files, {len(textures)} texture blocks; report in {a.output}')

if __name__=='__main__':
    try: main()
    except (ValueError,OSError,struct.error) as e: raise SystemExit('inspect_native_menu: '+str(e))
