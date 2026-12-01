#!/usr/bin/env python3
"""Host test of dynamic QuickHUD reader and queued draw/restore (not a GS emulator)."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]


def fixtures(path):
    gage = bytearray(110192)
    struct.pack_into('<4I', gage, 0, len(gage), 6, 0, 0)
    off = 0x9f70
    struct.pack_into('<I', gage, 64, off)
    struct.pack_into('<I', gage, 80, off + 0x8500)
    # Synthetic packet control words: no original image or palette data.
    struct.pack_into('<4I', gage, off, 0x7000084f, 0, 0, 0)
    struct.pack_into('<I', gage, off + 0x1c, 0x5100084e)
    for pos, dbp, dbw, psm, w, h, n, eop in (
        (0x20, 0x3640, 4, 0x13, 256, 128, 2048, 0),
        (0x8090, 0x3ed4, 1, 0, 16, 16, 64, 0x8000),
    ):
        q = off + pos
        struct.pack_into('<2Q', gage, q, 0x1000000000000005, 0xe)
        for k, (value, reg) in enumerate(((0xffffffff, 0x3f),
            ((dbp | dbw << 16 | psm << 24) << 32, 0x50), (0, 0x51),
            (w | h << 32, 0x52), (0, 0x53))):
            struct.pack_into('<2Q', gage, q + 16*(k+1), value, reg)
        struct.pack_into('<2Q', gage, q+96, n | eop | (2 << 58), 0)
    body = bytearray(2048-64)
    for i in range(29):
        struct.pack_into('<HH', body, 4*i, i+1, i)
    for i in range(3):
        struct.pack_into('<HH', body, 4*(29+i), i*3+1, 29+i)
    body += bytes((i*37+11)&255 for i in range(1024)) + bytes(1024)
    body += bytes((i//1024*13+i//32+i*3)&255 for i in range(32*1024))
    header = struct.pack('<4s15I', b'QHUD', 1, 64, 32, 0x13, 0, 32,
                         29, 3, 64, 2048, 4096, 1024, len(body)+64, zlib.crc32(body), 0)
    a, b = path/'gage.tx2', path/'quickhud.bin'
    a.write_bytes(gage); b.write_bytes(header+body)
    return a, b


def font_fixture(path):
    # Synthetic font layout only: exact native header/control fields, arbitrary pixels.
    font = bytearray(0x20210)
    for offset, value in ((0, len(font)), (4, 1), (16, 32), (32, 0x7000201e),
        (60, 0x5100201d), (0x64, 0x14083b40), (0x68, 0x50), (0x78, 0x51),
        (0x80, 512), (0x84, 512), (0x88, 0x52), (0x98, 0x53),
        (0xa0, 0x2000), (0xa4, 0x08000000), (0x20184, 0x00013fe1),
        (0x20188, 0x50), (0x201a0, 8), (0x201a4, 2), (0x201a8, 0x52),
        (0x201b8, 0x53), (0x201c0, 0x8004), (0x201c4, 0x08000000)):
        struct.pack_into('<I', font, offset, value)
    font[0xb0:0x200b0] = bytes((i*37+i//256)&255 for i in range(0x20000))
    font[0x201d0:] = bytes((i*13)&255 for i in range(64))
    output = path/'font.tmr'
    output.write_bytes(font)
    return output


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--gage', type=Path)
    p.add_argument('--font', type=Path, help='original root font.tmr (not required for synthetic test)')
    p.add_argument('--qhud', dest='qhud', type=Path)
    a = p.parse_args()
    if bool(a.gage) != bool(a.qhud):
        p.error('--gage and --qhud must be supplied together')
    with tempfile.TemporaryDirectory() as td:
        td = Path(td)
        exe = td/'probe'
        subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu89', '-fno-builtin', '-fno-pie', '-no-pie',
                        '-I', str(ROOT/'src/game'), '-I', str(ROOT/'src/sce/libcdvd'),
                        '-I', str(ROOT/'src/mod'),
                        str(ROOT/'tests/host/quick_hud_probe/test_probe.c'), '-o', str(exe)], check=True)
        synthetic = fixtures(td)
        font = font_fixture(td)
        subprocess.run([str(exe), *map(str, synthetic), str(font)], check=True)
        if a.gage or a.font:
            assets = (a.gage.resolve(), a.qhud.resolve()) if a.gage else synthetic
            subprocess.run([str(exe), *map(str, assets), str(a.font.resolve() if a.font else font)], check=True)


if __name__ == '__main__':
    main()
