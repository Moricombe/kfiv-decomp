#!/usr/bin/env python3
"""Experimental Controls title: reuse raster letters from retail TMX, no new font.
Produces indexed PNG for review, does not modify DAT or ISO.
"""
import argparse, hashlib
from pathlib import Path
from PIL import Image
from kf4_tmx import decode, rgb_alpha, require
ORIGINAL_SHA='771cbae3a59caa573c659d670275bfd6f4d6331730cc1257095b901cdf4a0c51'
# Glyph strips, from original words Key Config, Settings, Journal, Brightness.
# Ranges exclude the neighboring glyph; common baseline (all 256x64).
GLYPHS=[(18,118,138),(18,139,155),(18,155,170),(17,106,117),(31,126,138),(18,139,155),(31,170,176),(26,188,199)]

def make(data):
    require(hashlib.sha256(data).hexdigest()==ORIGINAL_SHA,'expected original USA menu.tmx')
    original={}
    for i in range(14,34):
        m,p,pal,_=decode(data,i); require((m['w'],m['h'])==(256,64),'unexpected title geometry')
        original[i]=(p,pal)
    old,pal=original[18]; out=bytearray(old)
    # Select the lower median of sampled retail pixels, omitting bright glyphs.
    # This reconstructs only the obscured part of the blue glow.
    def near(c):
        return min(range(len(pal)), key=lambda j:sum((c[k]-pal[j][k])**2 for k in range(4)))
    def at(i,x,y):
        p,c=original[i]; return c[p[y*256+x]]
    for y in range(18,48):
        for x in range(54,205):
            samples=sorted((at(i,x,y) for i in original),key=lambda c:c[0])
            out[y*256+x]=near(samples[len(samples)//4])
    # Bright raster glyph pixels are preserved with their original antialias
    # colors mapped to block 18's existing GS palette. No new palette needed.
    width=sum(b-a for _,a,b in GLYPHS)+2*(len(GLYPHS)-1)
    xdest=(256-width)//2
    for i,a,b in GLYPHS:
        for y in range(18,48):
            for x in range(a,b):
                c=at(i,x,y)
                if c[0]>110 and c[0]*10>=c[2]*7:
                    out[y*256+xdest+x-a]=near(c)
        xdest+=b-a+2
    im=Image.frombytes('P',(256,64),bytes(out)); rgb,alpha=rgb_alpha(pal); im.putpalette(rgb); return im,alpha

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('tmx',type=Path); p.add_argument('png',type=Path); a=p.parse_args()
    im,alpha=make(a.tmx.read_bytes());
    with a.png.open('xb') as f: im.save(f,format='PNG',transparency=alpha)
    print('DRAFT indexed title:',a.png)
if __name__=='__main__': main()
