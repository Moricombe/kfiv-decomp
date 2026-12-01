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


def append_resources(template, root, output, names, dry_run=False):
    """Append explicit new members; never relocate or replace existing members."""
    root = root.resolve()
    if not root.is_dir():
        raise ValueError('resource directory not found: ' + str(root))
    if output.exists() or output.is_symlink():
        raise ValueError('output already exists; choose a new file')
    if root == output.resolve() or root in output.resolve().parents:
        raise ValueError('output must be outside resource directory')
    if not names:
        raise ValueError('no append resources specified')
    with template.open('rb') as src:
        toc, rows, total = read_layout(src)
        old_toc_len = len(toc)
        end = old_toc_len + 64 * len(names)
        limit = min(TOC_LIMIT, min(r['offset'] for r in rows))
        if end > limit:
            raise ValueError('insufficient TOC space; append would exceed runtime buffer or overlap payload')
        src.seek(old_toc_len)
        if any(exact(src, end - old_toc_len)):
            raise ValueError('new TOC records would overwrite nonzero reserved bytes')
        used = {r['name'].replace('\\', '/').casefold() for r in rows}
        pos = align(total)
        additions = []
        for name in names:
            name = name.replace('\\', '/')
            raw = name.encode('ascii')
            if not 0 < len(raw) <= 51 or any(c < 32 or c > 126 for c in raw):
                raise ValueError('invalid new archive name: ' + repr(name))
            key = name.casefold()
            if key in used:
                raise ValueError('duplicate archive name: ' + name)
            used.add(key)
            path = safe_path(root, name)
            if not path.is_file():
                raise ValueError('missing append file: ' + str(path))
            size = path.stat().st_size
            padded = align(size)
            if not size or pos + padded > 0xffffffff:
                raise ValueError('empty resource or archive exceeds 32-bit offsets: ' + name)
            toc.extend(raw.ljust(52, b'\0') + struct.pack('<III', size, padded, pos))
            additions.append(dict(name=name, path=path, size=size, padded=padded, offset=pos))
            pos += padded
        struct.pack_into('<II', toc, 0, pos, len(rows) + len(additions))
        print(f'Entries: {len(rows)} -> {len(rows)+len(additions)}; size: {total} -> {pos}')
        print(f'TOC records remaining: {(limit-end)//64} (subject to zero-padding check)')
        for r in additions:
            print(f"  ADD {r['name']}: {r['size']} bytes at 0x{r['offset']:08x}")
        if dry_run:
            return
        created = False
        try:
            with output.open('xb') as dst:
                created = True
                dst.write(toc)
                src.seek(end)
                copy_n(src, dst, total - end)
                zero_n(dst, align(total) - total)
                for r in additions:
                    if dst.tell() != r['offset']:
                        raise ValueError('internal append offset mismatch')
                    with r['path'].open('rb') as f:
                        copy_n(f, dst, r['size'])
                        if f.read(1):
                            raise ValueError('append input changed size: ' + r['name'])
                    zero_n(dst, r['padded'] - r['size'])
                dst.flush()
                os.fsync(dst.fileno())
            with output.open('rb') as fp:
                actual_toc, actual_rows, actual_total = read_layout(fp)
                if actual_toc != toc or actual_total != pos or actual_rows[:len(rows)] != rows:
                    raise ValueError('append TOC verification failed')
                # Verify every original byte outside the intentionally changed TOC.
                src.seek(end)
                fp.seek(end)
                remaining = total - end
                while remaining:
                    n = min(CHUNK, remaining)
                    if exact(src, n) != exact(fp, n):
                        raise ValueError('original archive data changed')
                    remaining -= n
                for r, a in zip(additions, actual_rows[len(rows):]):
                    if not same_payload(fp, a, r['path']):
                        raise ValueError('append payload readback failed: ' + r['name'])
        except BaseException:
            if created:
                output.unlink()
            raise
    print('APPEND OK:', output)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('template', type=Path, help='original KF4.DAT (read only)')
    ap.add_argument('root', type=Path, help='extracted files or overlay folder')
    ap.add_argument('output', type=Path, help='new archive; must not exist')
    ap.add_argument('--overlay', action='store_true', help='missing files are copied from template')
    ap.add_argument('--relayout', action='store_true', help='recompute all offsets for changed allocation sizes')
    ap.add_argument('--append', action='append', metavar='PATH', help='append only this new archive member from root; repeatable')
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    try:
        if args.append:
            if args.overlay or args.relayout:
                raise ValueError('--append is a separate mode; do not combine with --overlay or --relayout')
            append_resources(args.template, args.root, args.output, args.append, args.dry_run)
        else:
            pack(args.template, args.root, args.output, args.overlay, args.relayout, args.dry_run)
    except (ValueError, OSError, struct.error) as e:
        ap.exit(1, 'kf4_dat_pack: ' + str(e) + '\n')


if __name__ == '__main__':
    main()
