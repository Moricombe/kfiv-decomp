#!/usr/bin/env python3
"""Generate exact second-difference packed Q15 tables from Movement v1 source."""
import re, struct, hashlib, sys
from pathlib import Path

TABLE_SHA = 'f8e72fe6a39dd03f5f7d6e302a53c8eaaf4c41ba78814f7e1e81e7fa5c0f5d84'

def rows_from_source(text):
    a=text.index('static const u16 camera_curves[51][CURVE_STEPS+1] = {')
    b=text.index('\n};',a)+3
    body=re.sub(r'/\*.*?\*/','',text[a:b],flags=re.S).split('=',1)[1]
    rows=[list(map(int,re.findall(r'\d+',row))) for row in re.findall(r'\{([^{}]+)\}',body)]
    if len(rows)!=51 or any(len(r)!=257 or r[0]!=0 or r[-1]!=32767 or any(x>y for x,y in zip(r,r[1:])) for r in rows):
        raise ValueError('Unexpected Q15 table')
    return a,b,rows

def pack(rows):
    offsets=[]; data=bytearray()
    for r in rows:
        offsets.append(len(data))
        data.extend(struct.pack('<H',r[1]))
        nibbles=[]
        for i in range(2,257):
            d=r[i]-2*r[i-1]+r[i-2]
            if -7<=d<=7:
                nibbles.append(d+7)
            else:
                if not -32768<=d<=32767: raise ValueError('second difference overflow')
                nibbles.append(15)
                nibbles.extend((d>>shift)&15 for shift in (0,4,8,12))
        if len(nibbles)%2: nibbles.append(0)
        data.extend(nibbles[i]|nibbles[i+1]<<4 for i in range(0,len(nibbles),2))
    offsets.append(len(data))
    if len(data)>=65536: raise ValueError('offset overflow')
    return offsets,data

def array(values,cols=16,hexval=False):
    return '\n'.join('    '+', '.join(f'0x{x:02x}' if hexval else str(x) for x in values[i:i+cols])+',' for i in range(0,len(values),cols))

CODE='''/* Exact second differences, one byte-aligned stream per curve.
 * First sample is zero, first difference is a LE u16. Subsequent signed
 * second differences are low-nibble first: codes 0..14 -> -7..7;
 * 15 -> four nibbles containing a signed LE 16-bit second difference.
 * A single active curve is decoded lazily. No per-frame decompression. */
static const u16 camera_curve_offsets[52] = {
@OFFSETS@
};
static const u8 camera_curve_packed[@SIZE@] = {
@DATA@
};
static u16 camera_curve_cache[CURVE_STEPS+1];
/* zero means invalid (also safe with the game's startup BSS clear). */
static int camera_curve_cached_id;

static int camera_curve_nibble(const u8 *data, int *pos) {
    int p = *pos;
    *pos = p+1;
    return (data[p>>1] >> ((p&1)*4)) & 15;
}

static const u16 *camera_curve_get(int row) {
    const u8 *data;
    int pos, i, slope, value, code, d, shift;
    if (camera_curve_cached_id == row+1) return camera_curve_cache;
    data = camera_curve_packed + camera_curve_offsets[row];
    slope = (int)data[0] | ((int)data[1]<<8);
    data += 2;
    camera_curve_cache[0] = 0;
    camera_curve_cache[1] = (u16)slope;
    value = slope;
    pos = 0;
    for (i=2; i<=CURVE_STEPS; i++) {
        code = camera_curve_nibble(data,&pos);
        if (code == 15) {
            d = 0;
            for (shift=0; shift<16; shift+=4)
                d |= camera_curve_nibble(data,&pos)<<shift;
            if (d >= 32768) d -= 65536;
        } else {
            d = code-7;
        }
        slope += d;
        value += slope;
        camera_curve_cache[i] = (u16)value;
    }
    camera_curve_cached_id = row+1;
    return camera_curve_cache;
}'''

def transform(text):
    a,b,rows=rows_from_source(text)
    sha=hashlib.sha256(b''.join(struct.pack('<257H',*r) for r in rows)).hexdigest()
    if sha!=TABLE_SHA: raise ValueError('Q15 reference hash mismatch: '+sha)
    offsets,data=pack(rows)
    code=CODE.replace('@OFFSETS@',array(offsets,12)).replace('@SIZE@',str(len(data))).replace('@DATA@',array(data,16,True))
    result=text[:a]+code+text[b:]
    needle='camera_curves[(settings[SET_CURVE]-50)/5]'
    if result.count(needle)!=1: raise ValueError('unexpected curve callsite')
    return result.replace(needle,'camera_curve_get((settings[SET_CURVE]-50)/5)'), len(data)

if __name__=='__main__':
    if len(sys.argv)!=3: raise SystemExit('usage: pack_curves.py OLD_ANALOG_C NEW_ANALOG_C')
    old=Path(sys.argv[1]); new=Path(sys.argv[2]); result,n=transform(old.read_text())
    with new.open('x') as f: f.write(result)
    print(f'Packed stream: {n} bytes; offsets: 104 bytes; cache: 514 bytes + 4-byte ID')
