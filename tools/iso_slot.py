#!/usr/bin/env python3
"""Reserve a fixed-size KFIV executable slot and update only changed sectors."""
import argparse, hashlib, io, os, struct, sys
from pathlib import Path

SECTOR = 2048
CAPACITY = 8 * 1024 * 1024
ISO_PATH = '/SLUS_203.18;1'
UDF_PATH = '/SLUS_203.18'

def require(ok, message):
    if not ok: raise ValueError(message)

def sha(data): return hashlib.sha256(data).hexdigest()

def validate_elf(data):
    require(len(data) >= 52 and data[:7] == b'\x7fELF\x01\x01\x01', 'not an ELF32 little-endian binary')
    typ, machine, version, entry, phoff, shoff, flags, ehsize, phsize, phnum, shsize, shnum, shstr = struct.unpack_from('<HHIIIIIHHHHHH',data,16)
    require(typ==2 and machine==8 and version==1 and entry==0x100008 and ehsize==52 and phsize==32 and 1<=phnum<=16 and phoff+phnum*phsize<=len(data), 'unexpected KFIV ELF header')
    require(not shnum or (shsize==40 and shoff+shnum*shsize<=len(data)), 'truncated section table')
    loads=[]
    for i in range(phnum):
        t,o,v,p,f,m,fl,a=struct.unpack_from('<8I',data,phoff+i*32)
        if t!=1: continue
        require(f<=m and o+f<=len(data) and p==v and 0x100000<=v and v+m<=0x2000000,'invalid LOAD bounds')
        require(a in (0,1) or (a&(a-1)==0 and o%a==v%a), 'invalid LOAD alignment')
        loads.append((v,v+m,fl))
    loads.sort()
    require(loads and any(a<=entry<b and fl&1 for a,b,fl in loads) and all(a[1]<=b[0] for a,b in zip(loads,loads[1:])), 'entry or overlapping LOADs')

def pad(data, size=CAPACITY):
    validate_elf(data)
    require(len(data)<=size, f'ELF {len(data)} exceeds reserved {size} bytes; no change made')
    return data.ljust(size,b'\0')

class TraceReader:
    """Fallback for older PyCdlib: record the actual reads of a file payload."""
    def __init__(self, fp):
        self.fp = fp
        self.trace = None
    def __getattr__(self, name): return getattr(self.fp, name)
    def read(self, n=-1):
        off = self.fp.tell(); data = self.fp.read(n)
        if self.trace is not None and data: self.trace.append((off,len(data)))
        return data
    def readinto(self, buf):
        data = self.read(len(buf)); buf[:len(data)] = data; return len(data)
    def close(self): pass  # caller owns fp

def traced_extent(iso, reader, **kw):
    buf=io.BytesIO(); reader.trace=[]
    try: iso.get_file_from_iso_fp(buf, blocksize=1024*1024, **kw)
    finally: reads=reader.trace; reader.trace=None
    require(reads and buf.tell()==CAPACITY, f'cannot verify payload size for {kw!r}')
    start=reads[0][0]; end=start
    for off,n in reads:
        require(off==end, f'noncontiguous or ambiguous read for {kw!r}')
        end+=n
    require(end-start==CAPACITY, f'cannot prove one contiguous extent for {kw!r}')
    return [(start,CAPACITY)]

def slot(fp):
    import pycdlib
    from pycdlib.pycdlibexception import PyCdlibInvalidInput
    iso=pycdlib.PyCdlib(); reader=TraceReader(fp)
    iso.open_fp(reader)
    try:
        require(iso.has_udf(),'expected MKPS2ISO UDF hybrid image')
        def extent(**kw):
            if hasattr(iso,'get_file_byte_extents'):
                return list(iso.get_file_byte_extents(**kw))
            return traced_extent(iso,reader,**kw)
        x=extent(iso_path=ISO_PATH)
        try: y=extent(udf_path=UDF_PATH)
        except PyCdlibInvalidInput: y=extent(udf_path=UDF_PATH.lower())
        require(len(x)==1 and x==y, f'ISO9660/UDF extents disagree: {x!r} / {y!r}')
        off,size=x[0]
        require(off%SECTOR==0 and size==CAPACITY, f'not an {CAPACITY}-byte reserved slot (size={size}); prepare once first')
        fp.seek(0,2); require(off>=16*SECTOR and off+size<=fp.tell(),'slot outside image')
        # Verify boot config via both views. Accept case differences in UDF names.
        for kw in ({'iso_path':'/SYSTEM.CNF;1'}, {'udf_path':'/system.cnf'}):
            buf=io.BytesIO()
            try: iso.get_file_from_iso_fp(buf,**kw)
            except PyCdlibInvalidInput:
                if 'udf_path' not in kw: raise
                buf=io.BytesIO(); iso.get_file_from_iso_fp(buf,udf_path='/SYSTEM.CNF')
            require(b'SLUS_203.18' in buf.getvalue().upper(),'unexpected SYSTEM.CNF')
        return off,size
    finally: iso.close()

def ranges(old,new):
    require(len(old)==len(new) and len(old)%SECTOR==0,'slot size mismatch')
    start=None
    for pos in range(0,len(old),SECTOR):
        diff=old[pos:pos+SECTOR]!=new[pos:pos+SECTOR]
        if diff and start is None: start=pos
        if not diff and start is not None:
            yield start,pos; start=None
    if start is not None: yield start,len(old)

def update(fp,off,old,new,apply=False):
    spans=list(ranges(old,new)); count=sum(b-a for a,b in spans)
    print(f'Changed: {count:,} bytes ({count//SECTOR} sectors), {len(spans)} runs')
    if apply:
        for a,b in spans:
            fp.seek(off+a); require(fp.write(new[a:b])==b-a,'short write')
        fp.flush(); os.fsync(fp.fileno())
        fp.seek(off); require(fp.read(len(new))==new,'readback mismatch; restore backup before booting')
    return count

def main():
    p=argparse.ArgumentParser(description=__doc__); s=p.add_subparsers(dest='cmd',required=True)
    q=s.add_parser('prepare'); q.add_argument('elf',type=Path); q.add_argument('output',type=Path)
    q=s.add_parser('patch'); q.add_argument('iso',type=Path); q.add_argument('elf',type=Path); q.add_argument('--apply',action='store_true'); q.add_argument('--backup',type=Path); q.add_argument('--recover',action='store_true',help='restore a trusted backup after an interrupted write')
    a=p.parse_args()
    if a.cmd=='prepare':
        require(a.elf.resolve()!=a.output.resolve(),'input and output must differ')
        data=pad(a.elf.read_bytes()); temp=a.output.with_name(a.output.name+'.slot.tmp')
        with temp.open('xb') as f: f.write(data)
        os.replace(temp,a.output); print(f'Prepared {a.output}: {len(data):,} bytes'); return
    new=pad(a.elf.read_bytes())
    require(not a.apply or a.backup is not None,'--apply requires a new --backup file (store locally, not on Pi)')
    with a.iso.open('r+b' if a.apply else 'rb',buffering=0) as fp:
        off,size=slot(fp); fp.seek(off); old=fp.read(size)
        require(len(old)==size,'short read')
        if not a.recover: validate_elf(old)
        else: require(a.apply, '--recover requires --apply')
        print(f'Slot: LBA={off//SECTOR}, offset={off:#x}, capacity={size:,} bytes')
        print('Old slot SHA256:',sha(old)); print('New slot SHA256:',sha(new))
        if old==new: print('Already current; no writes'); return
        if a.apply:
            require(a.backup.resolve()!=a.iso.resolve() and a.backup.resolve()!=a.elf.resolve(),'backup must be separate')
            with a.backup.open('xb') as f: f.write(old); f.flush(); os.fsync(f.fileno())
            print('Backup:',a.backup)
        update(fp,off,old,new,a.apply)
        print('PATCH OK (readback verified)' if a.apply else 'DRY RUN: no writes; stop OPL before applying')

if __name__=='__main__':
    try: main()
    except (ValueError,OSError,ImportError) as e: sys.exit('iso_slot: '+str(e))
