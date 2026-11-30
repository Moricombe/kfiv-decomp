import tempfile,struct,contextlib,io,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2] / "tools"))
from elf_pack import EH,PH,SH
from report_mod_memory import describe

def make(path,extended):
    names=['','.text','.bss']+(['.mod_bss','.mod_text','.mod_data'] if extended else [])+['.symtab','.strtab','.shstrtab']
    ns=b'\0'; nidx=[0]
    for n in names[1:]: nidx.append(len(ns)); ns+=n.encode()+b'\0'
    sn=b'\0_end\0_mod_clear_end\0probe\0'; si=struct.Struct('<IIIBBH')
    syms=bytes(16)+si.pack(1,0x1e59530 if extended else 0x1e57c70,0,0x10,0,0xfff1)
    if extended: syms+=si.pack(6,0x1e58ff0,0,0x10,0,0xfff1)+si.pack(21,0x1e59000,16,0x12,0,names.index('.mod_text'))
    sections=[(1,6,0x100000,0x1000,0x10,0,0,16,0),(8,3,0x100010,0x1010,0x1d57c60,0,0,16,0)]
    if extended: sections += [(8,3,0x1e58000,0x1010,0x204,0,0,4,0),(1,6,0x1e59000,0x2000,0x20,0,0,16,0),(1,3,0x1e59020,0x2020,0x510,0,0,16,0)]
    off=0x3000; sections += [(2,0,0,off,len(syms),names.index('.strtab'),1,4,16),(3,0,0,off+len(syms),len(sn),0,0,1,0),(3,0,0,off+len(syms)+len(sn),len(ns),0,0,1,0)]
    shoff=0x4000; b=bytearray(shoff+len(names)*40)
    for i,s in enumerate(sections,1): SH.pack_into(b,shoff+i*40,nidx[i],*s)
    EH.pack_into(b,0,b'\x7fELF\x01\x01\x01'+b'\0'*9,2,8,1,0x100008,52,shoff,0,52,32,2 if extended else 1,40,len(names),names.index('.shstrtab'))
    PH.pack_into(b,52,1,0x1000,0x100000,0x100000,0x10,0x1d59000 if extended else 0x1d57c70,7,0x1000)
    if extended: PH.pack_into(b,84,1,0x2000,0x1e59000,0x1e59000,0x530,0x530,7,0x1000)
    b[off:off+len(syms)+len(sn)+len(ns)]=syms+sn+ns; path.write_bytes(b)
with tempfile.TemporaryDirectory() as d:
    base=Path(d)/'base.elf'; mod=Path(d)/'mod.elf'; make(base,False);make(mod,True)
    out=io.StringIO()
    with contextlib.redirect_stdout(out): describe(mod,base,0x1e80000)
    assert 'remaining: 158,416' in out.getvalue() and 'probe' in out.getvalue()
    print('PASS: memory report on synthetic extended MIPS ELF')
