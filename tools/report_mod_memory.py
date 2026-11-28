#!/usr/bin/env python3
"""Read-only report for a successful KFIV extended build; standard library only."""
import argparse, re, struct
from pathlib import Path
from elf_pack import Elf, EH, SH, check_mapping
ROOT=Path(__file__).resolve().parents[1]
SYM=struct.Struct('<IIIBBH')

def object_text_size(path):
    b=path.read_bytes(); h=EH.unpack_from(b)
    if h[0][:7]!=b'\x7fELF\x01\x01\x01' or h[1]!=1 or h[2]!=8 or h[11]!=SH.size:
        raise ValueError(f'Not an EE ELF32 object: {path}')
    if not (0<h[13]<h[12]) or h[6]+h[12]*SH.size>len(b):
        raise ValueError(f'Bad section table: {path}')
    ss=[SH.unpack_from(b,h[6]+i*SH.size) for i in range(h[12])]
    s=ss[h[13]]; names=b[s[4]:s[4]+s[5]]
    for s in ss:
        end=names.find(b'\0',s[0])
        if end>=0 and names[s[0]:end]==b'.text': return s[5]
    return 0

def symbols(e):
    result={}
    for i,s in enumerate(e.sh):
        if s[1]!=2: continue # SHT_SYMTAB
        if s[9]!=SYM.size or s[5]%SYM.size or not 0<s[6]<len(e.sh):
            raise ValueError('Unexpected ELF symbol table')
        strings=e.payload(s[6])
        for name,value,size,info,other,index in SYM.iter_unpack(e.payload(i)):
            end=strings.find(b'\0',name)
            if end<0: raise ValueError('Invalid ELF symbol name')
            if not name or not index: continue
            n=strings[name:end].decode('ascii',errors='replace')
            result.setdefault(n,[]).append((value,size,info,index))
    return result

def symvalue(s,name):
    vals={v[0] for v in s.get(name,[])}
    if len(vals)!=1: raise ValueError('Missing/ambiguous symbol: '+name)
    return vals.pop()

def describe(elf, baseline, limit):
    e=Elf(elf); old=Elf(baseline); check_mapping(e); check_mapping(old)
    s=symbols(e); old_s=symbols(old)
    if len(e.loaded())!=2: raise ValueError('Expected extended ELF (two LOADs)')
    end=symvalue(s,'_end'); start=symvalue(old_s,'_end'); clear=symvalue(s,'_mod_clear_end')
    x=e.loaded()[1][2]
    if not start<=clear<x<end<=limit: raise ValueError('Unexpected extension boundaries')
    print(f'ELF: {elf} ({len(e.blob):,} bytes)')
    print(f'Retail heap start: 0x{start:08x}; mod heap start: 0x{end:08x}')
    print(f'Extension LOAD start: 0x{x:08x}; clear end: 0x{clear:08x}')
    print(f'Heap displacement: {end-start:,} bytes ({(end-start)/1024:.2f} KiB)')
    print(f'MEM_END: 0x{limit:08x}; remaining: {limit-end:,} bytes ({(limit-end)/1024:.2f} KiB)')
    print('Allocated extension sections:')
    for i,n,sec in e.allocated():
        if n.startswith('.mod_'): print(f'  {n:12} 0x{sec[3]:08x} {sec[5]:9,} bytes')
    print('Largest named extension symbols (nonzero sizes, aliases may overlap):')
    rows=[]
    for name,records in s.items():
        for addr,size,info,idx in records:
            if size and idx<len(e.names) and e.names[idx].startswith('.mod_') and info&15 in (1,2):
                rows.append((size,addr,e.names[idx],name))
    for size,addr,sec,n in sorted(set(rows),reverse=True)[:20]:
        print(f'  {size:9,} {addr:08x} {sec:12} {n}')
    if not rows: print('  No sized object/function symbols emitted by linker.')

def report_inputs(script):
    text=script.read_text(); m=re.search(r'\.mod_text\s+\.\s*:\s*\{([^}]+)\}',text)
    if not m: raise ValueError('No .mod_text input list in linker script')
    paths=re.findall(r'([^\s{}()]+)\(\.text\)',m[1]); rows=[]
    for p in paths:
        path=ROOT/p; size=object_text_size(path)
        rows.append((size,p))
    print('Actual .mod_text input objects (from generated linker script):')
    for size,p in sorted(rows,reverse=True): print(f'  {size:9,} bytes  {p}')
    print(f'  Sum: {sum(x[0] for x in rows):,} bytes (excludes alignment)')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--elf',type=Path,default=ROOT/'build/mod/kfiv.elf')
    p.add_argument('--baseline',type=Path,default=ROOT/'build/mod/baseline/kfiv.elf')
    p.add_argument('--sections-only',action='store_true',help='skip current linker inputs when inspecting a saved ELF')
    a=p.parse_args()
    m=re.search(r'^MEM_END\s*=\s*(0x[0-9a-fA-F]+)',(ROOT/'tools/modbuild.py').read_text(),re.M)
    if not m: p.error('Cannot read MEM_END from modbuild.py')
    try:
        describe(a.elf,a.baseline,int(m[1],16))
        if not a.sections_only: report_inputs(ROOT/'build/mod/kfiv.ld')
    except (OSError,ValueError,struct.error) as exc: raise SystemExit('memory report: '+str(exc))
if __name__=='__main__': main()
