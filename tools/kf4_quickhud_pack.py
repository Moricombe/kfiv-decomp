#!/usr/bin/env python3
"""Pack compact KFIV PSMT8 tiles into a sector-aligned QuickHUD v1 resource."""
import argparse
import json
import re
import struct
import zipfile
import zlib
from pathlib import Path

SECTOR = 2048
TILE = 1024
MISSING = 0xffff
HEADER = struct.Struct('<4s15I')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def pack(meta, tiles, clut):
    require(meta['cell'] == 32, 'expected 32x32 cells')
    require(meta['formats'].get('8') == 'PSMT8, CSM1 PSMCT32', 'unexpected palette format')
    count = meta['unique_count']
    require(type(count) is int and 0 < count < MISSING, 'invalid tile count')
    require(len(tiles) == count * TILE and len(clut) == 1024, 'invalid payload size')
    require(all(a <= 128 for a in clut[3::4]), 'invalid GS alpha')
    entries = meta['entries']
    groups = [{}, {}]
    ids = {}
    for e in entries:
        group, prefix, g = (('select2', 'i', 0) if e['group'] == 'select2' else ('select', 'm', 1))
        match = re.fullmatch(prefix + r'([0-9]{4})\.mod', e['source'])
        require(e['group'] == group and match is not None, 'invalid model name')
        n = int(match[1]); slot = e['slot']; ident = group + '/' + e['source']
        require(type(slot) is int and 0 <= slot < count, 'invalid slot')
        require(n not in groups[g] and e['id'] == ident, 'duplicate or invalid ID')
        groups[g][n] = slot; ids[ident] = e
    for e in entries:
        canonical = ids.get(e['canonical_id'])
        require(canonical is not None and canonical['slot'] == e['slot'] and canonical['id'] == canonical['canonical_id'], 'invalid canonical ID')
        require(e.get('alias_of') == (None if e['id'] == e['canonical_id'] else e['canonical_id']), 'invalid alias')
    require(set(e['slot'] for e in entries) == set(range(count)), 'unused tile')
    sizes = [len(g) for g in groups]
    table = b''.join(struct.pack('<HH', i, slot) for g in groups for i, slot in sorted(g.items()))
    require(HEADER.size + len(table) <= SECTOR, 'lookup table exceeds first sector')
    data = tiles + bytes((-len(tiles)) % SECTOR)
    body = table.ljust(SECTOR-HEADER.size, b'\0') + clut.ljust(SECTOR, b'\0') + data
    header = HEADER.pack(b'QHUD', 1, HEADER.size, 32, 0x13, 0, count, *sizes, HEADER.size, SECTOR, 2*SECTOR, TILE, HEADER.size+len(body), zlib.crc32(body), 0)
    return header + body


def load(source):
    if source.is_dir():
        return pack(json.loads((source/'atlas.json').read_bytes()), (source/'tiles8.bin').read_bytes(), (source/'clut8.bin').read_bytes())
    with zipfile.ZipFile(source) as z:
        return pack(json.loads(z.read('atlas.json')), z.read('tiles8.bin'), z.read('clut8.bin'))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source', type=Path, help='compact atlas directory or ZIP with files at root')
    p.add_argument('output', type=Path)
    a = p.parse_args()
    try:
        blob = load(a.source)
        a.output.parent.mkdir(parents=True, exist_ok=True)
        with a.output.open('xb') as f:
            f.write(blob)
    except (ValueError, KeyError, TypeError, OSError, zipfile.BadZipFile) as e:
        p.exit(1, f'ERROR: {e}\n')
    print(f'QHUD v1: {len(blob)} bytes, {len(blob)//SECTOR} sectors; CRC32={zlib.crc32(blob[64:]):08x}')


if __name__ == '__main__':
    main()
