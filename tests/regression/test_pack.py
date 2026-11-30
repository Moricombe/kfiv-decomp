import sys, tempfile, subprocess
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'tools'))
from elf_pack import *

def synth(path, bad):
    names=['','.text','.reginfo','.data','.vudata','.rodata','.lit4','.sdata','.sbss','.bss'] + (['.mod_bss','.mod_text','.mod_data'] if bad else []) + ['.shstrtab']
    st=b'\0'; offsets=[0]
    for n in names[1:]: offsets.append(len(st)); st+=n.encode()+b'\0'
    sections=[(1,6,0x100000,0x1000,0x149680,64),(0x70000006,0,0x249668,0x14a680 if bad else 0x348000,24,4),(1,3,0x249680,0x14a698 if bad else 0x14a680,0x1f1b48,64),(1,3,0x43b1d0,0x33c1e0 if bad else 0x33c1d0,0x27b0,16),(1,2,0x43d980,0x33e990 if bad else 0x33e980,0x71d8,16),(1,0x10000003,0x444b80,0x345b80,0x1b74,4),(1,0x10000003,0x446700,0x347700,0x8e4,16),(8,0x10000003,0x447000,0x348018,0x480,16),(8,3,0x447480,0x348018,0x1a107f0,64)]
    if bad: sections += [(8,3,0x1e58000,0x3483a8,0x10,8),(1,6,0x1e59000,0x1d5d000,0x518,8),(1,3,0x1e59520,0x1d5d520,0x10,8)]
    stringoff=0x1d5d530 if bad else 0x348020
    sections += [(3,0,0,stringoff,len(st),1)]
    shoff=align(stringoff+len(st),4); b=bytearray(shoff+len(names)*40)
    for i,(typ,flags,addr,off,size,a) in enumerate(sections,1):
        SH.pack_into(b,shoff+i*40,offsets[i],typ,flags,addr,off,size,0,0,a,0)
        if typ!=8: b[off:off+size]=st if typ==3 else bytes([i+(10 if bad and i==1 else 0)])*size
    EH.pack_into(b,0,b'\x7fELF\x01\x01\x01'+b'\0'*9,2,8,1,0x100008,52,shoff,0x20924001,52,32,2 if bad else 1,40,len(names),len(names)-1)
    PH.pack_into(b,52,1,0x1000,0x100000,0x100000,0x346fcc if bad else 0x346fe4,0x1d58028 if bad else 0x1d57c70,7,0x1000)
    if bad: PH.pack_into(b,84,1,0x348b60,0x444b60,0x444b60,0x1a149d0,0x1a149d0,7,0x1000)
    path.write_bytes(b)
with tempfile.TemporaryDirectory() as d:
    a,b,c=(Path(d)/n for n in ['base.elf','bad.elf','fixed.elf'])
    synth(a,False); synth(b,True)
    try: check_mapping(Elf(b))
    except ValueError as e: print('Bad mapping correctly rejected:',e)
    else: raise AssertionError('expected reject')
    repack_extended(a,b,c,0x1e58ff0,0x1e59530,0x1e70000)
    subprocess.run(['readelf','-lW',str(c)],check=True)
    assert c.stat().st_size<4*1024*1024
    print('Synthetic regression test OK')
