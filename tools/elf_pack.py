#!/usr/bin/env python3
"""Canonical ELF32 little-endian load packing for KFIV's extended native build.
No instruction or relocation is modified here. Only file offsets, padding,
section headers and program headers are rebuilt from linked section payloads.
"""
import struct
from pathlib import Path

EH = struct.Struct('<16sHHIIIIIHHHHHH')
PH = struct.Struct('<8I')
SH = struct.Struct('<10I')
SHF_ALLOC = 2
SHT_NOBITS = 8
PT_LOAD = 1


def need(ok, msg):
    if not ok:
        raise ValueError('ELF packing: ' + msg)


def align(n, a):
    return (n + a - 1) // a * a


class Elf:
    def __init__(self, path):
        self.blob = Path(path).read_bytes()
        b = self.blob
        self.h = list(EH.unpack_from(b))
        h = self.h
        need(h[0][:7] == b'\x7fELF\x01\x01\x01' and h[1] == 2 and h[2] == 8, 'expected little-endian ELF32 MIPS executable')
        need(h[8] == EH.size and h[9] == PH.size and h[11] == SH.size, 'unsupported header sizes')
        need(h[10] and h[12] and 0 < h[13] < h[12], 'unsupported extended numbering')
        need(h[5]+h[10]*PH.size <= len(b) and h[6]+h[12]*SH.size <= len(b), 'truncated header tables')
        self.ph = [list(PH.unpack_from(b, h[5]+i*PH.size)) for i in range(h[10])]
        self.sh = [list(SH.unpack_from(b, h[6]+i*SH.size)) for i in range(h[12])]
        strings = self.payload(h[13]); self.names = []
        for s in self.sh:
            n = s[0]; end = strings.find(b'\0', n)
            need(0 <= n <= end, 'invalid section name')
            self.names.append(strings[n:end].decode('ascii'))

    def payload(self, i):
        s = self.sh[i]; off, size = s[4:6]
        if s[1] == SHT_NOBITS or not size:
            return b''
        need(off+size <= len(self.blob), 'truncated section payload')
        return self.blob[off:off+size]

    def loaded(self):
        need(all(p[0] == PT_LOAD for p in self.ph), 'unexpected non-LOAD program header')
        return sorted(self.ph, key=lambda p:p[2])

    def allocated(self):
        return [(i, self.names[i], s) for i,s in enumerate(self.sh) if s[2] & SHF_ALLOC and s[5]]


def check_mapping(e):
    loads=e.loaded()
    previous_end=0
    for p in loads:
        _, off, va, pa, fs, ms, flags, a=p
        need(va >= previous_end and va == pa and fs <= ms and off+fs <= len(e.blob), 'invalid/overlapping LOAD ranges')
        need(a and (a & (a-1)) == 0 and off%a == va%a, 'invalid LOAD alignment')
        previous_end=va+ms
    for i,n,s in e.allocated():
        addr,off,size=s[3:6]
        matches=[p for p in loads if p[2] <= addr and addr+size <= p[2]+p[5]]
        need(len(matches)==1, 'section not uniquely mapped: '+n)
        p=matches[0]; delta=addr-p[2]
        if s[1] == SHT_NOBITS:
            need(delta >= p[4], 'NOBITS overlaps file-backed memory: '+n)
        else:
            need(delta+size <= p[4] and off == p[1]+delta, 'wrong file-to-memory mapping: '+n)


def repack_extended(baseline, linked, output, clear, end, limit):
    base=Elf(baseline); src=Elf(linked)
    check_mapping(base)
    need(len(base.loaded())==1, 'expected one retail LOAD')
    p=base.loaded()[0]
    _, bo, rv, rp, rf, rm, flags, a=p
    need(a >= 16 and rv%a==0, 'unexpected retail alignment')
    need(base.h[1:5]==src.h[1:5] and base.h[7]==src.h[7], 'ELF identity changed')
    ba={n:s for i,n,s in base.allocated()}
    sa={n:s for i,n,s in src.allocated()}
    need(len(ba)==len(base.allocated()) and len(sa)==len(src.allocated()), 'duplicate allocated section names')
    need(set(sa)-set(ba) <= {'.mod_bss','.mod_text','.mod_data'}, 'unexpected allocated sections')
    need(set(ba)<=set(sa), 'missing retail section')
    for n,s in ba.items():
        t=sa[n]
        need((s[1],s[2],s[3],s[5],s[8]) == (t[1],t[2],t[3],t[5],t[8]), 'retail section shape/flags changed: '+n)
    need('.mod_text' in sa, 'missing extension text')
    xv=sa['.mod_text'][3]
    need(rv+rm <= clear and clear+16==xv and xv%a==0 and xv < end <= limit and end%16==0, 'unsafe clear/extension/heap bounds')
    # The crt0 clear loop stores 16 bytes at the clear symbol, inclusively.
    # Cover that entire cleared range in retail LOAD memory, never on disk.
    retail=bytearray(base.blob[bo:bo+rf]); extension=bytearray(end-xv)
    off0=align(EH.size+2*PH.size,a); off1=align(off0+rf,a)
    sh=[s.copy() for s in src.sh]
    memory_ranges=[]; file_ranges=[]
    for i,n,s in src.allocated():
        addr,off,size=s[3:6]
        memory_ranges.append((addr,addr+size,n))
        if n in ba:
            need(rv <= addr and addr+size <= rv+rm, 'retail outside original memory: '+n)
            if s[1]==SHT_NOBITS:
                need(addr>=rv+rf, 'retail NOBITS in file-backed bytes: '+n)
                sh[i][4]=off0+rf
                continue
            target, start, dst=retail,rv,off0
        elif n=='.mod_bss':
            need(s[1]==SHT_NOBITS and rv+rm<=addr and addr+size<=xv, 'bad extension BSS')
            sh[i][4]=off0+rf
            continue
        else:
            need(s[1]!=SHT_NOBITS and xv<=addr and addr+size<=end, 'bad extension file-backed section: '+n)
            target,start,dst=extension,xv,off1
        delta=addr-start
        need(0<=delta and delta+size<=len(target), 'section outside backing buffer: '+n)
        payload=src.payload(i)
        need(len(payload)==size, 'section size mismatch: '+n)
        file_ranges.append((off,off+size,n))
        target[delta:delta+size]=payload
        sh[i][4]=dst+delta
    for ranges,desc in ((memory_ranges,'virtual'),(file_ranges,'linked file')):
        ranges.sort()
        for l,r in zip(ranges,ranges[1:]):
            need(l[1]<=r[0], f'overlapping {desc} sections: {l[2]} and {r[2]}')
    out=bytearray(off0); out.extend(retail); out.extend(b'\0'*(off1-len(out))); out.extend(extension)
    # Preserve section indices, symbol/string/debug contents and ELF metadata.
    # Non-allocated data (.reginfo, .symtab, etc.) must not enter either LOAD.
    for i,s in enumerate(src.sh):
        if not i or (s[2]&SHF_ALLOC and s[5]):
            continue
        if s[1]==SHT_NOBITS:
            sh[i][4]=len(out); continue
        if not s[5]:
            sh[i][4]=0; continue
        pos=align(len(out),max(1,s[8])); out.extend(b'\0'*(pos-len(out)))
        sh[i][4]=pos; out.extend(src.payload(i))
    shoff=align(len(out),4); out.extend(b'\0'*(shoff-len(out)))
    for s in sh:
        out.extend(SH.pack(*s))
    h=src.h.copy(); h[5]=EH.size; h[6]=shoff; h[10]=2
    EH.pack_into(out,0,*h)
    PH.pack_into(out,EH.size,PT_LOAD,off0,rv,rp,rf,xv-rv,flags,a)
    PH.pack_into(out,EH.size+PH.size,PT_LOAD,off1,xv,xv,len(extension),len(extension),7,a)
    output=Path(output); output.write_bytes(out)
    final=Elf(output); check_mapping(final)
    need(final.names==src.names,'section indices changed')
    for i,s in enumerate(src.sh):
        need(final.payload(i)==src.payload(i), 'section bytes changed: '+src.names[i])
        need(final.sh[i][:4]==s[:4] and final.sh[i][5:]==s[5:], 'section metadata changed: '+src.names[i])
    print(f'ELF PACK: retail filesz={rf:#x}; extension={xv:#010x}..{end:#010x}; {len(out):,} bytes',flush=True)
