#!/usr/bin/env python3
"""Template-based KF4.DAT packer for the verified USA archive layout."""
import argparse
import os
import struct
from pathlib import Path

ALIGN = 0x8000
TOC_LIMIT = 0x20000
CHUNK = 1024 * 1024


def align(n):
    return (n + ALIGN - 1) & ~(ALIGN - 1)


def exact(fp, n):
    b = fp.read(n)
    if len(b) != n:
        raise ValueError('unexpected EOF')
    return b


def safe_path(root, name):
    name = name.replace('\\', '/')
    parts = name.split('/')
    if any(not x or x in ('.', '..') or ':' in x for x in parts):
        raise ValueError('unsafe archive path: ' + name)
    p = root.joinpath(*parts).resolve()
    if root not in p.parents:
        raise ValueError('resource outside input directory: ' + name)
    return p


def read_layout(fp):
    fp.seek(0, os.SEEK_END)
    actual = fp.tell()
    fp.seek(0)
    header = exact(fp, 64)
    total, count, base = struct.unpack_from('<III', header)
    if total != actual or total < TOC_LIMIT or base != 0:
        raise ValueError('not a full on-disc archive with zero base LBA')
    if not 0 < count <= (TOC_LIMIT - 64) // 64:
        raise ValueError('TOC exceeds original runtime buffer')
    toc = bytearray(header + exact(fp, count * 64))
    rows = []
    names = set()
    for i in range(count):
        rec = 64 + i * 64
        raw = bytes(toc[rec:rec + 52])
        if b'\0' not in raw:
            raise ValueError('unterminated path in entry ' + str(i))
        name = raw.split(b'\0', 1)[0].decode('ascii')
        key = name.replace('\\', '/').casefold()
        if not key or key in names:
            raise ValueError('empty or duplicate archive name: ' + name)
        names.add(key)
        size, padded, offset = struct.unpack_from('<III', toc, rec + 52)
        if not size or padded != align(size) or offset % ALIGN or offset < len(toc) or offset + padded > total:
            raise ValueError('unsupported allocation: ' + name)
        rows.append(dict(name=name, size=size, padded=padded, offset=offset, rec=rec))
    ordered = sorted(rows, key=lambda r: r['offset'])
    for a, b in zip(ordered, ordered[1:]):
        if a['offset'] + a['padded'] > b['offset']:
            raise ValueError('overlapping allocations')
    return toc, rows, total


def copy_n(src, dst, n):
    while n:
        chunk = exact(src, min(n, CHUNK))
        dst.write(chunk)
        n -= len(chunk)


def zero_n(dst, n):
    while n:
        k = min(n, CHUNK)
        dst.write(bytes(k))
        n -= k


def same_payload(src, row, path):
    if path.stat().st_size != row['size']:
        return False
    src.seek(row['offset'])
    remaining = row['size']
    with path.open('rb') as f:
        while remaining:
            k = min(remaining, CHUNK)
            if exact(src, k) != exact(f, k):
                return False
            remaining -= k
        return f.read(1) == b''


def plan(src, root, overlay, relayout):
    toc, rows, total = read_layout(src)
    changes = 0
    for r in rows:
        path = safe_path(root, r['name'])
        if not path.exists() and overlay:
            r['path'] = None
        else:
            if not path.is_file():
                raise ValueError('missing file: ' + str(path))
            r['path'] = None if same_payload(src, r, path) else path
        r['new_size'] = r['path'].stat().st_size if r['path'] else r['size']
        if not 0 < r['new_size'] <= 0xffffffff:
            raise ValueError('invalid resource size: ' + r['name'])
        r['new_pad'] = align(r['new_size'])
        r['new_offset'] = r['offset']
        if r['path']:
            changes += 1
    if relayout:
        # Only relocate a canonical, contiguous template; preserve its TOC gap.
        pos = rows[0]['offset']
        for r in rows:
            if r['offset'] != pos:
                raise ValueError('non-contiguous template; relayout not supported')
            pos += r['padded']
        if pos != total:
            raise ValueError('template has trailing data; relayout not supported')
        pos = rows[0]['offset']
        for r in rows:
            r['new_offset'] = pos
            pos += r['new_pad']
        new_total = pos
    else:
        for r in rows:
            if r['new_pad'] != r['padded']:
                raise ValueError('allocation size changed for ' + r['name'] + '; use --relayout')
        new_total = total
    if new_total > 0xffffffff:
        raise ValueError('archive exceeds 32-bit offsets')
    struct.pack_into('<I', toc, 0, new_total)
    for r in rows:
        struct.pack_into('<III', toc, r['rec'] + 52, r['new_size'], r['new_pad'], r['new_offset'])
    return toc, rows, total, new_total, changes


def write_payload(src, dst, r):
    if r['path'] is None:
        src.seek(r['offset'])
        copy_n(src, dst, r['padded'])
        return
    with r['path'].open('rb') as f:
        copy_n(f, dst, r['new_size'])
        if f.read(1):
            raise ValueError('resource changed size during packing: ' + r['name'])
    if r['new_size'] == r['size']:
        src.seek(r['offset'] + r['size'])
        copy_n(src, dst, r['padded'] - r['size'])
    else:
        zero_n(dst, r['new_pad'] - r['new_size'])


def pack(template, root, output, overlay=False, relayout=False, dry_run=False):
    root = root.resolve()
    if not root.is_dir():
        raise ValueError('resource directory not found: ' + str(root))
    if output.exists() or output.is_symlink():
        raise ValueError('output already exists; choose a new file')
    if root == output.resolve() or root in output.resolve().parents:
        raise ValueError('output must be outside resource directory')
    with template.open('rb') as src:
        toc, rows, total, new_total, changes = plan(src, root, overlay, relayout)
        print(f'Entries: {len(rows)}; changed: {changes}; size: {total} -> {new_total}')
        for r in rows:
            if r['path']:
                print(f"  {r['name']}: {r['size']} -> {r['new_size']} bytes")
        if dry_run:
            return
        created = False
        try:
            with output.open('xb') as dst:
                created = True
                dst.write(toc)
                old_pos = len(toc)
                for r in sorted(rows, key=lambda r: r['offset']):
                    src.seek(old_pos)
                    copy_n(src, dst, r['offset'] - old_pos)
                    if dst.tell() != r['new_offset']:
                        raise ValueError('internal offset mismatch')
                    write_payload(src, dst, r)
                    old_pos = r['offset'] + r['padded']
                src.seek(old_pos)
                copy_n(src, dst, total - old_pos)
                if dst.tell() != new_total:
                    raise ValueError('internal total size mismatch')
                dst.flush()
                os.fsync(dst.fileno())
            with output.open('rb') as fp:
                actual_toc, actual_rows, actual_total = read_layout(fp)
                if actual_toc != toc or actual_total != new_total:
                    raise ValueError('output TOC verification failed')
                for r, a in zip(rows, actual_rows):
                    if r['path'] and not same_payload(fp, a, r['path']):
                        raise ValueError('output readback failed: ' + r['name'])
        except BaseException:
            if created:
                output.unlink()
            raise
    print('PACK OK:', output)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('template', type=Path, help='original KF4.DAT (read only)')
    ap.add_argument('root', type=Path, help='extracted files or overlay folder')
    ap.add_argument('output', type=Path, help='new archive; must not exist')
    ap.add_argument('--overlay', action='store_true', help='missing files are copied from template')
    ap.add_argument('--relayout', action='store_true', help='recompute all offsets for changed allocation sizes')
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    try:
        pack(args.template, args.root, args.output, args.overlay, args.relayout, args.dry_run)
    except (ValueError, OSError, struct.error) as e:
        ap.exit(1, 'kf4_dat_pack: ' + str(e) + '\n')


if __name__ == '__main__':
    main()
