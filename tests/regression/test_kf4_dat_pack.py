#!/usr/bin/env python3
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import struct
import tempfile
from pathlib import Path
from kf4_dat_pack import pack, append_resources, read_layout, ALIGN, TOC_LIMIT


def must_fail(fn):
    try:
        fn()
    except (ValueError, OSError):
        return
    raise AssertionError('expected rejection')


def main():
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        archive = root / 'KF4.DAT'
        extracted = root / 'extracted'
        overlay = root / 'overlay'
        for p in (extracted, overlay):
            (p / 'menu').mkdir(parents=True)
        payloads = [('menu/menu.tmx', b'A' * 100), ('menu/option_para.dat', b'B' * 150)]
        data = bytearray(b'\xab' * (TOC_LIMIT + 2 * ALIGN))
        struct.pack_into('<III', data, 0, len(data), 2, 0)
        for i, (name, payload) in enumerate(payloads):
            off = TOC_LIMIT + i * ALIGN
            rec = 64 + i * 64
            data[rec:rec+52] = name.encode().ljust(52, b'\0')
            struct.pack_into('<III', data, rec+52, len(payload), ALIGN, off)
            data[off:off+len(payload)] = payload
            (extracted / name).write_bytes(payload)
        archive.write_bytes(data)
        out = root / 'roundtrip.dat'
        pack(archive, extracted, out)
        assert out.read_bytes() == data
        print('PASS: exact round-trip, including nonzero unknown bytes and padding')
        (overlay / payloads[0][0]).write_bytes(b'C' * 100)
        out = root / 'fixed.dat'
        pack(archive, overlay, out, overlay=True)
        expected = bytearray(data)
        expected[TOC_LIMIT:TOC_LIMIT+100] = b'C'*100
        assert out.read_bytes() == expected
        print('PASS: equal-size replacement changes only resource bytes')
        (overlay / payloads[0][0]).write_bytes(b'D' * 111)
        out = root / 'within.dat'
        pack(archive, overlay, out, overlay=True)
        with out.open('rb') as fp:
            _, rows, size = read_layout(fp)
        assert size == len(data) and rows[0]['size'] == 111 and rows[1]['offset'] == TOC_LIMIT+ALIGN
        print('PASS: logical size change within original allocation')
        big = b'E' * (ALIGN + 1)
        (overlay / payloads[0][0]).write_bytes(big)
        out = root / 'large.dat'
        must_fail(lambda: pack(archive, overlay, out, overlay=True))
        assert not out.exists()
        pack(archive, overlay, out, overlay=True, relayout=True)
        with out.open('rb') as fp:
            _, rows, size = read_layout(fp)
            assert size == len(data) + ALIGN and rows[1]['offset'] == TOC_LIMIT + 2*ALIGN
            fp.seek(rows[0]['offset']); assert fp.read(len(big)) == big
            fp.seek(rows[1]['offset']); assert fp.read(ALIGN) == data[TOC_LIMIT+ALIGN:]
        print('PASS: relayout, alignment, subsequent payload and padding preserved')
        must_fail(lambda: pack(archive, overlay, out, overlay=True, relayout=True))
        must_fail(lambda: pack(archive, overlay, root/'missing.dat'))
        bad = root/'bad.dat'; invalid = bytearray(data)
        struct.pack_into('<I', invalid, 128+60, TOC_LIMIT)
        bad.write_bytes(invalid)
        must_fail(lambda: pack(bad, extracted, root/'badout.dat'))
        assert archive.read_bytes() == data
        print('PASS: existing output, missing files, overlapping extents rejected; source intact')
        # Append uses only explicitly verified zero TOC padding.
        clean = bytearray(data)
        clean[192:320] = bytes(128)
        template = root / 'append-source.dat'
        template.write_bytes(clean)
        names = ['menu/quickhud.bin', 'menu/second.bin']
        contents = [b'Q' * (ALIGN + 1), b'R' * 17]
        for name, payload in zip(names, contents):
            (overlay / name).write_bytes(payload)
        out = root / 'append.dat'
        append_resources(template, overlay, out, names, dry_run=True)
        assert not out.exists()
        append_resources(template, overlay, out, names)
        result = out.read_bytes()
        assert result[8:192] == clean[8:192]
        assert result[320:len(clean)] == clean[320:]
        with out.open('rb') as fp:
            _, rows, size = read_layout(fp)
        assert len(rows) == 4 and size == len(clean) + 3*ALIGN
        for row, name, payload in zip(rows[2:], names, contents):
            assert row['name'] == name and row['size'] == len(payload)
            assert result[row['offset']:row['offset']+row['padded']] == payload.ljust(row['padded'], b'\0')
        assert template.read_bytes() == clean
        print('PASS: append multiple members, dry run, original TOC records, payload and padding preserved')
        for bad_names in ([names[0], names[0].upper()], ['MENU/MENU.TMX'], ['../escape'], ['a'*52], ['missing.bin']):
            must_fail(lambda: append_resources(template, overlay, root/'reject.dat', bad_names))
            assert not (root/'reject.dat').exists()
        (overlay/'empty.bin').touch()
        must_fail(lambda: append_resources(template, overlay, root/'reject.dat', ['empty.bin']))
        must_fail(lambda: append_resources(archive, overlay, root/'reject.dat', names))
        must_fail(lambda: append_resources(template, overlay, out, names))
        must_fail(lambda: append_resources(template, overlay, root/'reject.dat', names*1024))
        assert not (root/'reject.dat').exists()
        print('PASS: duplicate, unsafe, missing, empty, nonzero TOC, full TOC and existing output rejected')


if __name__ == '__main__':
    main()
