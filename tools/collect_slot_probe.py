#!/usr/bin/env python3
"""Collect EE assembler evidence without rebuilding or modifying any object."""
import argparse
from pathlib import Path
import traceback
import zipfile
from retail_slots import Obj, slots, predict_sections, verify


def differences(base, raw, fixed):
    b, r, f = map(Obj, (base,raw,fixed))
    pos = slots(b,r)
    predicted, _ = predict_sections(r,pos,len(b.section('.text')))
    lines = []
    for sec, expect in predicted.items():
        got = f.section(sec)
        if got == expect:
            lines.append(f'{sec}: exact match ({len(got)} bytes)')
            continue
        lines.append(f'{sec}: expected {len(expect)} bytes, actual {len(got)} bytes')
        mismatch = 0
        for off in range(0,max(len(got),len(expect)),4):
            a, c = expect[off:off+4], got[off:off+4]
            if a == c: continue
            mismatch += 1
            if mismatch > 200: continue
            fn = '-'; original_off = off
            if sec == '.text':
                try:
                    fn, delta = f.locate(off)
                    original_off = r.funcs[fn][0]+delta
                    fn += f'+0x{delta:x}'
                except ValueError:
                    fn = 'padding/outside function'; original_off = -1
            def rel(obj, offset):
                return ', '.join(f'{t}:{obj.symkey(i)}' for o,i,t in obj.rels.get(sec,[]) if o == offset) or '-'
            lines.append(f'  {off:#06x} {fn} raw_off={original_off:#x} '
                         f'expected={int.from_bytes(a,"little"):08x} actual={int.from_bytes(c,"little"):08x} '
                         f'raw_rel={rel(r,original_off)} fixed_rel={rel(f,off)}')
        lines.append(f'  {mismatch} differing words (first 200 shown)')
    try:
        verify(b,r,f)
    except Exception as e:
        lines.append(f'STRICT VERIFY: FAIL: {e}')
    else:
        lines.append('STRICT VERIFY: PASS')
    return '\n'.join(lines)+'\n'


def collect(src='src/game/player/player_update.c', output=None, reason='manual collection'):
    if not src.startswith('src/game/') or '..' in Path(src).parts or not src.endswith('.c'):
        raise ValueError('expected a retail game C path')
    root = Path('build/mod')
    raw = root/'objects'/(src+'.o')
    base = root/'baseline/objects'/(src+'.o')
    fixed = raw.with_name(raw.stem+'.fixed.o')
    output = Path(output) if output else root/(Path(src).stem+'-slot-probe.zip')
    files = [base,raw,raw.with_suffix('.s'),fixed,fixed.with_suffix('.s'),Path(src),Path('tools/retail_slots.py'),Path('tools/modbuild.py')]
    missing = [str(p) for p in files if not p.is_file()]
    report = 'Reason: '+str(reason)+'\nMissing: '+str(missing)+'\n'
    try:
        report += differences(base,raw,fixed)
    except Exception:
        report += traceback.format_exc()
    output.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(output,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for p in files:
            if p.is_file(): z.write(p,str(p))
        z.writestr('slot-diff.txt',report)
    print(report, end='')
    print('SLOT PROBE:',output)
    return output


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',default='src/game/player/player_update.c')
    p.add_argument('--output')
    a=p.parse_args()
    collect(a.source,a.output)
