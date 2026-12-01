#!/usr/bin/env python3
import struct
import sys
import zlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools'))
from kf4_quickhud_pack import pack, load


def check(blob, meta, tiles, clut):
    h = struct.unpack_from('<4s15I', blob)
    assert h[:6] == (b'QHUD', 1, 64, 32, 0x13, 0)
    count, ni, nm, lut, pal, tex, stride, size, crc, reserved = h[6:]
    assert (lut, pal, tex, stride, size, reserved) == (64, 2048, 4096, 1024, len(blob), 0)
    assert len(blob)%2048 == 0 and zlib.crc32(blob[64:]) == crc
    assert blob[pal:pal+1024] == clut
    assert blob[tex:tex+count*stride] == tiles
    pairs = list(struct.iter_unpack('<HH', blob[lut:lut+4*(ni+nm)]))
    maps = [dict(pairs[:ni]), dict(pairs[ni:])]
    assert ni+nm == len(meta['entries'])
    for e in meta['entries']:
        slot = maps[e['group']=='select'][int(e['source'][1:5])]
        assert slot == e['slot']
        sector = tex + (slot//2)*2048
        assert blob[sector+(slot%2)*1024:sector+(slot%2+1)*1024] == tiles[slot*1024:(slot+1)*1024]
    assert not any(blob[tex+count*stride:])


def main():
    meta = dict(cell=32, formats={'8':'PSMT8, CSM1 PSMCT32'}, unique_count=1, entries=[])
    for group, source in [('select2','i0002.mod'), ('select','m0000.mod')]:
        ident = group+'/'+source
        e = dict(group=group, source=source, id=ident, canonical_id='select2/i0002.mod', slot=0)
        if ident != e['canonical_id']: e['alias_of']=e['canonical_id']
        meta['entries'].append(e)
    tiles=bytes(range(256))*4; clut=bytes(1024)
    blob=pack(meta,tiles,clut); check(blob,meta,tiles,clut)
    assert struct.unpack_from('<HH',blob,64)==(2,0)
    for bad_tiles,bad_clut in [(tiles[:-1],clut),(tiles,clut[:-1]),(tiles,bytes([255])*1024)]:
        try: pack(meta,bad_tiles,bad_clut)
        except ValueError: pass
        else: raise AssertionError('invalid payload accepted')
    print('PASS: lookup holes, aliases, sector reads, odd tile padding, CRC and malformed payload rejection')
    if len(sys.argv)>1:
        import json
        p=Path(sys.argv[1]); check(load(p),json.loads((p/'atlas.json').read_bytes()),(p/'tiles8.bin').read_bytes(),(p/'clut8.bin').read_bytes())
        print('PASS: real compact atlas, all IDs and exact tile/CLUT bytes')

if __name__=='__main__': main()
