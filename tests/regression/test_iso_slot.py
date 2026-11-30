#!/usr/bin/env python3
"""Synthetic tests for the ISO updater; optional full hybrid test if pycdlib is installed."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import io, os, struct, tempfile, sys
from pathlib import Path
import iso_slot as m

def elf():
    b=bytearray(4096+64); b[:16]=b'\x7fELF\x01\x01\x01'+bytes(9)
    struct.pack_into('<HHIIIIIHHHHHH',b,16,2,8,1,0x100008,52,0,0,52,32,1,40,0,0)
    struct.pack_into('<8I',b,52,1,4096,0x100000,0x100000,64,64,7,4096)
    return b

def main():
    b=elf(); old=m.pad(bytes(b)); b[-1]=5; new=m.pad(bytes(b))
    assert list(m.ranges(old,new))==[(4096,6144)]
    with tempfile.TemporaryFile() as f:
        f.write(b'X'*2048+old+b'Y'*2048); f.flush()
        assert m.update(f,2048,old,new,False)==2048
        f.seek(2048); assert f.read(len(old))==old
        assert m.update(f,2048,old,new,True)==2048
        f.seek(0); assert f.read()==b'X'*2048+new+b'Y'*2048
        assert not list(m.ranges(new,new))
    # Fallback read tracer: contiguous data, reject a fragmented/ambiguous view.
    class FakeISO:
        def __init__(self, reader, contiguous): self.reader=reader; self.contiguous=contiguous
        def get_file_from_iso_fp(self,out,**kw):
            self.reader.seek(2048); out.write(self.reader.read(m.CAPACITY//2))
            if not self.contiguous: self.reader.seek(0)
            out.write(self.reader.read(m.CAPACITY//2))
    f=io.BytesIO(b'X'*2048+old+b'Y'*2048); r=m.TraceReader(f)
    assert m.traced_extent(FakeISO(r,True),r,iso_path=m.ISO_PATH)==[(2048,m.CAPACITY)]
    try: m.traced_extent(FakeISO(r,False),r,iso_path=m.ISO_PATH)
    except ValueError: pass
    else: raise AssertionError('accepted fragmented read')
    print('ISO write core + fallback trace: synthetic tests OK')
    try: import pycdlib
    except ImportError:
        print('SKIP: no pycdlib; run this test in project .venv for hybrid test'); return
    with tempfile.TemporaryDirectory() as td:
        p=Path(td)/'test.iso'; iso=pycdlib.PyCdlib(); iso.new(interchange_level=3, udf='2.60')
        cnf=b'BOOT2 = cdrom0:\\SLUS_203.18;1\r\n'
        iso.add_fp(io.BytesIO(cnf),len(cnf),iso_path='/SYSTEM.CNF;1',udf_path='/system.cnf')
        iso.add_fp(io.BytesIO(old),len(old),iso_path=m.ISO_PATH,udf_path=m.UDF_PATH)
        iso.write(str(p)); iso.close()
        with p.open('r+b',buffering=0) as f:
            off,size=m.slot(f); f.seek(off); assert f.read(size)==old
            f.seek(0); before=f.read()
            assert m.update(f,off,old,new,True)==2048
            f.seek(0); assert f.read()==before[:off]+new+before[off+size:]
        print('ISO/UDF hybrid test OK')
if __name__=='__main__': main()
