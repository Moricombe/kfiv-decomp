#!/usr/bin/env python3
"""Exercise the actual audit function without requiring EE GCC or pyelftools."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import ast
import copy
from pathlib import Path
import struct
import tempfile


path = Path(__file__).resolve().parents[2] / 'tools' / 'modbuild.py'
source = path.read_bytes()
parsed = ast.parse(source)
selected = [n for n in parsed.body if (
    isinstance(n, ast.FunctionDef) and n.name in ('audit', 'die')
) or (isinstance(n, ast.Assign) and any(isinstance(t, ast.Name) and t.id == 'AUDIT_DATA_EXCEPTIONS' for t in n.targets))]
assert len(selected) == 3
with tempfile.TemporaryDirectory() as d:
    env = {'struct': struct, 'MOD': Path(d)}
    exec(compile(ast.Module(body=selected, type_ignores=[]), str(path), 'exec'), env)
    exceptions = env['AUDIT_DATA_EXCEPTIONS']
    assert len(exceptions) == 11
    sections = {'.sdata': (0x00446B18,), '.text': (0x00200000,)}
    color = struct.pack('<I', 0x00101010)
    old = {'data': {'.sdata': color, '.text': bytes(4)}, 'sections': sections, 'abs': {}}
    ranges = [(0x00101000, 0x00102000)]
    audit = env['audit']
    audit(old, copy.deepcopy(old), ranges)
    report = (Path(d) / 'address-audit.txt').read_text()
    assert '.sdata 0x00446b18: 0x00101010 -- backdrop_shade_color' in report
    print('PASS: exact backdrop color accepted')
    def rejected(a,b,label):
        try:
            audit(a,b,ranges)
        except SystemExit:
            print('PASS: ' + label)
        else:
            raise AssertionError(label + ' was not rejected')
    a = copy.deepcopy(old)
    a['sections']['.sdata'] = (0x00446B1C,)
    rejected(a,copy.deepcopy(a),'same word at unknown address blocked')
    a = copy.deepcopy(old)
    a['data']['.sdata'] = struct.pack('<I',0x00101014)
    rejected(a,copy.deepcopy(a),'different unchanged pointer-like word blocked')
    b = copy.deepcopy(old)
    b['abs']['unexpected'] = 0x00101010
    rejected(old,b,'ABS symbol blocked')
    b = copy.deepcopy(old)
    b['data']['.text'] = struct.pack('<I',0x0C000000 | (0x00101010 >> 2))
    rejected(old,b,'JAL to old code blocked')
    b = copy.deepcopy(old)
    b['data']['.sdata'] = bytes(4)
    audit(old,b,ranges)
    assert 'backdrop_shade_color' not in (Path(d)/'address-audit.txt').read_text()
    print('PASS: changed retail word does not receive exception (existing audit semantics)')
