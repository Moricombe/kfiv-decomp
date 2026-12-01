#!/usr/bin/env python3
"""Rebuild a KFIV DVD with a replacement DAT, preserving the existing ELF."""
import argparse
import hashlib
import itertools
from pathlib import Path
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
DAT = 'data/kf4.dat'
ELF = 'SLUS_203.18'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def layout(xml):
    tree = ET.parse(xml)
    root = tree.getroot()
    require(root.tag == 'iso_project' and root.get('serial') == 'SLUS-20318',
            'expected KFIV US ISO project')
    layers = root.findall('layer')
    require(len(layers) == 1, 'expected single-layer project')
    dirs = layers[0].findall('directory_tree')
    require(len(dirs) == 1, 'expected one directory tree')
    names = []

    def visit(node, prefix=''):
        for child in node:
            name = child.get('name', '')
            require(name and name not in ('.', '..') and not any(c in name for c in '/\\:;'),
                    'invalid XML path component')
            require('source' not in child.attrib, 'per-entry source overrides unsupported')
            path = prefix + name
            if child.tag == 'dir':
                visit(child, path + '/')
            elif child.tag == 'file':
                require(len(child) == 0, 'unexpected file children')
                names.append(path)
            else:
                raise ValueError('unsupported XML entry: ' + child.tag)
    visit(dirs[0])
    require(len(set(n.lower() for n in names)) == len(names), 'duplicate file paths')
    require({DAT, ELF.lower(), 'system.cnf'} <= {n.lower() for n in names}, 'missing required files')
    # Use a private staging tree and output; never honor external XML source/output paths.
    require(all(n.tag in ('identifiers', 'layer') for n in root), 'unsupported project metadata')
    require(all(n.tag == 'directory_tree' for n in layers[0]), 'unsupported layer metadata')
    root.set('image_name', 'rebuilt.iso')
    dirs[0].set('source', 'original')
    return tree, names


class DigestWriter:
    def __init__(self):
        self.hash = hashlib.sha256()
        self.size = 0

    def write(self, data):
        self.hash.update(data)
        self.size += len(data)
        return len(data)

    def result(self):
        return self.size, self.hash.hexdigest()


def digest(path):
    sink = DigestWriter()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            sink.write(block)
    return sink.result()


def iso_read(iso, name, sink, udf=False):
    from pycdlib.pycdlibexception import PyCdlibInvalidInput
    if not udf:
        iso.get_file_from_iso_fp(sink, iso_path='/' + name.upper() + ';1', blocksize=1024*1024)
        return
    variants = [tuple(dict.fromkeys((p, p.lower(), p.upper()))) for p in name.split('/')]
    for parts in itertools.product(*variants):
        path = '/' + '/'.join(parts)
        try:
            iso.get_record(udf_path=path)
        except PyCdlibInvalidInput:
            continue
        iso.get_file_from_iso_fp(sink, udf_path=path, blocksize=1024*1024)
        return
    raise ValueError('UDF file missing: ' + name)


def verify(iso, names, expected):
    require(iso.has_udf(), 'expected ISO9660/UDF hybrid')
    for name in names:
        for udf in (False, True):
            sink = DigestWriter()
            iso_read(iso, name, sink, udf)
            require(sink.result() == expected[name],
                    f'{"UDF" if udf else "ISO9660"} mismatch: {name}')
        print('PASS ISO9660/UDF:', name, expected[name][0], expected[name][1])


def rebuild(source, dat, output, xml, builder):
    import pycdlib
    source, dat, output, xml = (Path(p).resolve() for p in (source, dat, output, xml))
    require(source.is_file() and dat.is_file(), 'source ISO or DAT missing')
    require(not output.exists() and output not in (source, dat, xml), 'output already exists or aliases input')
    require(output.parent.is_dir(), 'output directory must exist')
    executable = shutil.which(builder)
    require(executable is not None, 'mkps2iso not found; supply --mkps2iso')
    executable = str(Path(executable).resolve())
    tree, names = layout(xml)
    with tempfile.TemporaryDirectory(prefix='kf4-iso-', dir=output.parent) as tmp:
        work = Path(tmp)
        extracted = work / 'original'
        expected = {}
        iso = pycdlib.PyCdlib()
        iso.open(str(source))
        try:
            require(iso.has_udf(), 'source is not an ISO9660/UDF hybrid')
            for name in names:
                path = extracted / name
                path.parent.mkdir(parents=True, exist_ok=True)
                with path.open('xb') as f:
                    iso_read(iso, name, f)
                old = digest(path)
                sink = DigestWriter()
                iso_read(iso, name, sink, True)
                require(sink.result() == old, 'source ISO9660/UDF mismatch: ' + name)
                if name.lower() == DAT:
                    shutil.copyfile(dat, path)
                expected[name] = digest(path)
                if name.lower() == ELF.lower():
                    from iso_slot import validate_elf
                    validate_elf(path.read_bytes())
                    print('ELF preserved:', old[0], old[1])
                if name.lower() == 'system.cnf':
                    require(b'SLUS_203.18' in path.read_bytes().upper(), 'unexpected SYSTEM.CNF')
        finally:
            iso.close()
        project = work / 'project.xml'
        tree.write(project, encoding='utf-8', xml_declaration=True)
        subprocess.run([executable, project.name], cwd=work, check=True)
        rebuilt = work / 'rebuilt.iso'
        require(rebuilt.is_file(), 'mkps2iso did not produce rebuilt.iso')
        iso = pycdlib.PyCdlib()
        iso.open(str(rebuilt))
        try:
            verify(iso, names, expected)
        finally:
            iso.close()
        # Exclusive creation protects existing output, including a concurrent build.
        with output.open('xb') as dst:
            try:
                with rebuilt.open('rb') as src:
                    shutil.copyfileobj(src, dst, 1024*1024)
            except BaseException:
                dst.close()
                output.unlink()
                raise
        print('ISO BUILD OK:', output)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source_iso', type=Path)
    p.add_argument('dat', type=Path)
    p.add_argument('output_iso', type=Path)
    p.add_argument('--xml', type=Path, default=ROOT / 'config/iso/compact.xml')
    p.add_argument('--mkps2iso', default='mkps2iso')
    a = p.parse_args()
    try:
        rebuild(a.source_iso, a.dat, a.output_iso, a.xml, a.mkps2iso)
    except (ValueError, OSError, subprocess.CalledProcessError) as e:
        p.exit(1, f'ISO BUILD FAILED: {e}\n')


if __name__ == '__main__':
    main()
