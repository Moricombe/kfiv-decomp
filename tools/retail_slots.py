#!/usr/bin/env python3
"""Strict fixed-slot verification for EE GCC 2.9 game objects.
The period assembler performs actual relocations. This module independently
predicts the relocated object bytes and verifies its output; never edits ELF.
"""
import argparse
from bisect import bisect_right
from pathlib import Path
import re
import struct
import subprocess


def require(test, message):
    if not test:
        raise ValueError(message)


class SlotOverflow(ValueError):
    """A proved size-only incompatibility, eligible for whole-unit fallback."""


def word(buf, at):
    return struct.unpack_from('<I', buf, at)[0]


def put(buf, at, v):
    struct.pack_into('<I', buf, at, v)


def signed16(v):
    return (v & 0xffff) - (0x10000 if v & 0x8000 else 0)


class Obj:
    def __init__(self, path):
        self.path = Path(path)
        self.buf = self.path.read_bytes()
        h = struct.unpack_from('<16sHHIIIIIHHHHHH', self.buf)
        require(h[0][:6] == b'\x7fELF\x01\x01' and h[1:3] == (1, 8) and h[11] == 40, 'not little-endian MIPS ELF32 relocatable')
        self.flags = h[7]
        self.sh = [struct.unpack_from('<10I', self.buf, h[6] + 40*i) for i in range(h[12])]
        self.names = [self.string(self.data(h[13]), x[0]) for x in self.sh]
        self.t = self.names.index('.text')
        si = self.names.index('.symtab')
        self.sy = list(struct.iter_unpack('<IIIBBH', self.data(si)))
        self.sn = [self.string(self.data(self.sh[si][6]), x[0]) for x in self.sy]
        self.funcs = {}
        for n, x in zip(self.sn, self.sy):
            if x[5] != self.t:
                continue
            if x[3] & 15 == 2:
                require(n and n not in self.funcs and x[2] > 0, 'duplicate/empty text function')
                self.funcs[n] = (x[1], x[2])
            else:
                require(x[1] == 0 and x[2] == 0 and x[3] & 15 in (0, 3), 'unsupported non-function text symbol: ' + n)
        require(self.funcs, 'no text functions')
        self.order = sorted(self.funcs, key=lambda n: self.funcs[n][0])
        self.starts = [self.funcs[n][0] for n in self.order]
        text = self.section('.text')
        end = 0
        for n in self.order:
            o, z = self.funcs[n]
            require(o >= end and o % 4 == z % 4 == 0 and o+z <= len(text), 'bad function range: '+n)
            require(not any(text[end:o]), 'nonzero text gap before '+n)
            end = o+z
        require(not any(text[end:]), 'nonzero text tail')
        self.rels = {}
        for i, sh in enumerate(self.sh):
            if sh[1] not in (4, 9):
                continue
            require(sh[1] == 9 and sh[6] == si and sh[9] == 8, 'unsupported relocation format')
            sec = self.names[sh[7]]
            require(sec not in self.rels, 'duplicate relocation section')
            self.rels[sec] = [(o, k >> 8, k & 255) for o,k in struct.iter_unpack('<II',self.data(i))]
        require(set(self.rels) <= {'.text','.rodata','.data'}, 'unexpected relocation target sections')
        r = {o: t for o, _, t in self.rels.get('.text', [])}
        require(len(r) == len(self.rels.get('.text', [])), 'duplicate text relocation offsets')
        for n in self.order:
            o, z = self.funcs[n]
            for pc in range(o, o+z, 4):
                v = word(text, pc); op = v >> 26; rs = (v >> 21) & 31; rt = (v >> 16) & 31
                if op in (2,3):
                    require(r.get(pc) == 4 and pc+4 < o+z, 'unrelocated jump or missing delay slot: '+n)
                if op in (4,5,6,7,20,21,22,23) or (op == 1 and rt in (0,1,2,3,16,17,18,19)) or (op in (16,17,18,19) and rs == 8):
                    target = pc+4+4*signed16(v)
                    require(o <= target < o+z and pc+4 < o+z and pc not in r, 'cross-function/relocated branch: '+n)

    @staticmethod
    def string(b, o):
        return b[o:b.index(b'\0',o)].decode('ascii')

    def data(self, i):
        h = self.sh[i]
        return self.buf[h[4]:h[4]+h[5]]

    def section(self, name):
        return self.data(self.names.index(name))

    def locate(self, off):
        i = bisect_right(self.starts, off)-1
        require(i >= 0, 'reference before first function')
        n = self.order[i]; o,z = self.funcs[n]
        require(o <= off < o+z and off % 4 == 0, 'reference to text padding/outside function: %#x' % off)
        return n, off-o

    def symkey(self, i):
        x = self.sy[i]; sec = self.names[x[5]] if x[5] < len(self.names) else x[5]
        return (self.sn[i], sec, x[3], x[4])


def slots(base, mod):
    require(base.flags == mod.flags and base.order == mod.order, 'function set/order or ELF flags changed')
    result = {}
    for i,n in enumerate(base.order):
        o,z = base.funcs[n]
        limit = base.starts[i+1] if i+1 < len(base.starts) else len(base.section('.text'))
        if mod.funcs[n][1] > limit-o:
            raise SlotOverflow('%s needs %d bytes, slot has %d' % (n,mod.funcs[n][1],limit-o))
        result[n] = o
    return result


def predict_sections(obj, positions, size):
    """Rebuild text/rodata bytes, preserving every relocation and addend."""
    src = obj.section('.text')
    dst = bytearray(size)
    sections = {n:bytearray(obj.section(n)) for n in ('.rodata','.data') if n in obj.names}
    sections['.text'] = dst
    def mapoff(off):
        n,d = obj.locate(off)
        return positions[n]+d
    for n in obj.order:
        o,z = obj.funcs[n]; p = positions[n]
        require(0 <= p <= size-z, 'output bounds')
        dst[p:p+z] = src[o:o+z]
    result = {}
    for sec, rels in obj.rels.items():
        old = obj.section(sec); out = sections[sec]
        pending = {}; previous = {}; newrels = []
        for o,i,t in rels:
            require(o % 4 == 0 and o+4 <= len(old), 'invalid relocation offset')
            p = mapoff(o) if sec == '.text' else o
            newrels.append((p,obj.symkey(i),t))
            sym = obj.sy[i]
            if sym[5] != obj.t:
                require(t in (2,4,5,6,7,8), 'unknown non-text relocation type')
                continue
            require(sym[3]&15 == 3 and sym[1] == 0, 'unsupported named text relocation')
            v = word(old,o)
            if t == 4:
                require(v >> 26 in (2,3), 'R_MIPS_26 is not J/JAL')
                target = mapoff((v & 0x03ffffff)*4)
                put(out,p,(v & 0xfc000000) | (target >> 2))
            elif t == 2:
                put(out,p,mapoff(v))
            elif t == 5:
                require(v>>26 == 15, 'HI16 is not LUI')
                pending.setdefault(i,[]).append((p,v))
            elif t == 6:
                high = pending.pop(i,[])
                low = signed16(v)
                if high:
                    lows = set()
                    for q,w in high:
                        target = mapoff(((w & 65535)<<16)+low)
                        put(out,q,(w&0xffff0000) | (((target+0x8000)>>16)&65535))
                        lows.add(target&65535)
                    require(len(lows)==1,'HI16 group maps to different low parts')
                    newlow = lows.pop(); previous[i] = (low,newlow)
                else:
                    require(i in previous and previous[i][0]==low,'unproved standalone text LO16')
                    newlow = previous[i][1]
                put(out,p,(v&0xffff0000)|newlow)
            else:
                raise ValueError('unsupported text relocation type %d' % t)
        require(not pending,'unpaired section-text HI16')
        result[sec] = sorted(newrels)
    return {n:bytes(v) for n,v in sections.items()}, result


def predict(obj, positions, size):
    # Compatibility with the v1 menu fixture API. Production verifies .data too.
    data, rels = predict_sections(obj, positions, size)
    return data['.text'], data.get('.rodata', b''), rels


def verify(base, original, pinned):
    positions = slots(base, original)
    require(pinned.flags == original.flags and pinned.order == original.order, 'pinned function inventory changed')
    require(all(pinned.funcs[n] == (positions[n],original.funcs[n][1]) for n in original.order), 'pinned function address/size differs')
    data, rels = predict_sections(original, positions, len(base.section('.text')))
    for sec, payload in data.items():
        require(pinned.section(sec) == payload, 'pinned '+sec+' differs from independent relocation prediction')
    require({sec:sorted((o,pinned.symkey(i),t) for o,i,t in rs) for sec,rs in pinned.rels.items()} == rels, 'pinned relocations differ')
    def allocated(obj):
        return {n:(h[1],h[2],h[5],h[8]) for n,h in zip(obj.names,obj.sh) if h[2]&2}
    expected = allocated(original)
    t = expected['.text']; expected['.text'] = (t[0],t[1],len(data['.text']),t[3])
    require(allocated(pinned)==expected, 'allocated section layout differs')
    for sec,info in expected.items():
        if sec not in data and info[0]!=8: # SHT_NOBITS has no payload
            require(pinned.section(sec)==original.section(sec),'unexpected change in '+sec)
    # Verify the full symbol inventory, including local data and undefined refs.
    def symbols(obj, mapped):
        res=[]
        for i,x in enumerate(obj.sy):
            n=obj.sn[i]; v=x[1]
            if x[5] == obj.t and x[3]&15==2 and mapped: v=positions[n]
            res.append((obj.symkey(i),v,x[2]))
        return sorted(res,key=repr)
    require(symbols(original,True)==symbols(pinned,False),'pinned symbols differ')
    # HI/LO ordering is semantic: compare groups in native assembler order,
    # not just a multiset. The source offsets have been mapped above.
    for sec, rr in original.rels.items():
        def ordered(obj, rs, relocate):
            out=[]
            for o,i,t in rs:
                if relocate and sec=='.text':
                    n,d=obj.locate(o);o=positions[n]+d
                out.append((o,obj.symkey(i),t))
            return out
        require(ordered(original,rr,True)==ordered(pinned,pinned.rels[sec],False),'relocation order changed in '+sec)


def asm_pad(text, positions, text_size=None):
    # Match exactly the period compiler's .ent directive. Insert before .ent,
    # leaving existing .align and all instructions/directives untouched.
    seen=[]
    def insert(m):
        n=m.group(2)
        require(n in positions and n not in seen,'unexpected/duplicate .ent '+n)
        seen.append(n)
        return '\t.org 0x%x,0\n'%positions[n]+m.group(0)
    result=re.sub(r'(?m)^([ \t]*\.ent[ \t]+)([A-Za-z_.$][\w.$]*)(?:[ \t]*,[ \t]*\d+)?[ \t]*(?:#.*)?$',insert,text)
    require(seen==list(positions),'assembly .ent inventory/order mismatch; no output used')
    # The last function may shrink; unlike intermediate gaps there is no
    # following .ent to force the original section end. Ask the assembler
    # to emit the missing zero fill, never normalize the verified ELF bytes.
    if text_size is not None:
        require(isinstance(text_size, int) and text_size % 4 == 0 and
                text_size > max(positions.values()), 'invalid retail text size')
        result += '\n\t.text\n\t.org 0x%x,0\n' % text_size
    return result


def pin(basepath, currentpath, asm, output, assembler, env):
    base, mod=Obj(basepath),Obj(currentpath)
    pos=slots(base,mod)
    predict_sections(mod,pos,len(base.section('.text')))
    padded=Path(output).with_suffix('.s')
    padded.write_text(asm_pad(Path(asm).read_text(),pos,len(base.section('.text'))))
    subprocess.run([str(env),str(assembler),'-EL','-mcpu=5900','-mabi=eabi','-G','8','-o',str(output),str(padded)],check=True)
    verify(base,mod,Obj(output))
    print('RETAIL SLOTS: verified %d functions; %d bytes remain in retail .text' % (len(pos),len(base.section('.text'))),flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('baseline');p.add_argument('object');a=p.parse_args()
    b,m=Obj(a.baseline),Obj(a.object)
    print('Functions:',len(b.funcs),len(m.funcs),'text bytes:',len(b.section('.text')),len(m.section('.text')))
    for i,n in enumerate(b.order):
        o,z=b.funcs[n]; q,w=m.funcs[n]; limit=b.starts[i+1] if i+1<len(b.starts) else len(b.section('.text'))
        if q!=o or w!=z:print('%-32s %05x -> %05x   %d -> %d   slot %d%s' % (n,o,q,z,w,limit-o,' OVERFLOW' if w>limit-o else ''))
    for sec,r in m.rels.items():print(sec,len(r),'relocations')
    try: slots(b,m)
    except ValueError as e: print('NOT FIT:',e);return
    print('All slots fit')

if __name__=='__main__':main()
