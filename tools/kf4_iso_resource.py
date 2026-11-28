#!/usr/bin/env python3
"""Patch a same-size KF4.DAT member inside a hybrid ISO, without rewriting the DAT."""
import argparse, hashlib, os, struct, sys
from pathlib import Path
from iso_slot import TraceReader, slot as elf_slot, ranges
SECTOR=2048
ALIGN=0x8000
LIMIT=16*1024*1024

def require(ok,msg):
    if not ok: raise ValueError(msg)
def read_at(fp,off,n):
    fp.seek(off); data=fp.read(n); require(len(data)==n,'short read at '+hex(off)); return data
def digest(data): return hashlib.sha256(data).hexdigest()
def archive_index(fp,base,size):
    hdr=read_at(fp,base,64); total,n,lba=struct.unpack_from('<III',hdr)
    require(total==size and lba==0 and 0<n<=100000 and 64+n*64<=size,'invalid KF4.DAT header')
    toc=hdr+read_at(fp,base+64,n*64); entries={}; spans=[]
    for i in range(n):
        r=toc[64+i*64:128+i*64]; name=r[:52].split(b'\0',1)[0].decode('ascii').replace('\\','/').lower()
        length,padded,off=struct.unpack_from('<III',r,52)
        require(name and name not in entries,'duplicate or empty name')
        require(off%ALIGN==0 and padded%ALIGN==0 and length<=padded and off>=len(toc) and off+padded<=size,'invalid allocation: '+name)
        entries[name]=(off,length,padded)
        if padded: spans.append((off,off+padded))
    spans.sort(); require(all(a[1]<=b[0] for a,b in zip(spans,spans[1:])),'overlapping DAT extents')
    return toc,entries

def dat_extent(fp):
    import pycdlib
    from pycdlib.pycdlibexception import PyCdlibInvalidInput
    # Check executable slot and boot serial using existing tested implementation.
    eo,es=elf_slot(fp)
    iso=pycdlib.PyCdlib(); reader=TraceReader(fp); fp.seek(0); iso.open_fp(reader)
    try:
        require(iso.has_udf(),'expected hybrid ISO')
        require(hasattr(iso,'get_file_byte_extents'),'installed pycdlib lacks get_file_byte_extents; use a version supporting this API. No full DAT scan fallback.')
        x=list(iso.get_file_byte_extents(iso_path='/DATA/KF4.DAT;1'))
        try: y=list(iso.get_file_byte_extents(udf_path='/data/kf4.dat'))
        except PyCdlibInvalidInput: y=list(iso.get_file_byte_extents(udf_path='/DATA/KF4.DAT'))
        require(len(x)==1 and x==y,'KF4.DAT ISO9660/UDF extent mismatch')
        off,size=x[0]; fp.seek(0,2)
        require(off%SECTOR==0 and size>0 and off>=16*SECTOR and off+size<=fp.tell(),'DAT outside ISO')
        require(off+size<=eo or eo+es<=off,'DAT overlaps ELF slot')
        return off,size
    finally: iso.close()

def patch(fp,base,size,reference,name,new,expected=None,backup=None,apply=False):
    with reference.open('rb') as ref:
        ref.seek(0,2); rs=ref.tell(); require(rs==size,'reference DAT size differs')
        rt,entries=archive_index(ref,0,rs); it,_=archive_index(fp,base,size)
        require(rt==it,'DAT table differs from original; relayout not supported')
        require(name in entries,'member not found: '+name)
        off,length,alloc=entries[name]
        require(0<length<=LIMIT and len(new)==length,'replacement must have same logical size (max 16 MiB)')
        baseline=read_at(ref,off,length)
    if expected is None: expected=baseline
    require(len(expected)==length,'expected member size differs')
    start=base+off; sector_len=(length+SECTOR-1)//SECTOR*SECTOR
    require(sector_len<=alloc,'sector write outside member allocation')
    old=read_at(fp,start,sector_len); old_member=old[:length]
    print(f'{name}: offset={start:#x}, LBA={start//SECTOR}, size={length:,}')
    print('Current SHA256:',digest(old_member)); print('Target  SHA256:',digest(new))
    if old_member==new: print('Already current; no writes'); return 0
    require(old_member==expected,'current resource is not the expected version; use --expect with exact current resource, never guess')
    target=new+old[length:]; spans=list(ranges(old,target)); changed=sum(b-a for a,b in spans)
    print(f'Changed: {changed:,} bytes ({changed//SECTOR} sectors), {len(spans)} runs')
    if not apply: print('DRY RUN: no writes'); return changed
    require(backup is not None,'--apply requires local --backup path')
    with backup.open('xb') as f:
        require(f.write(old_member)==length,'short backup write'); f.flush(); os.fsync(f.fileno())
    print('Backup:',backup)
    require(read_at(fp,start,sector_len)==old,'resource changed during backup; no writes')
    for a,b in spans:
        fp.seek(start+a); require(fp.write(target[a:b])==b-a,'short ISO write; restore backup before boot')
    fp.flush(); os.fsync(fp.fileno())
    require(read_at(fp,start,sector_len)==target,'readback mismatch; do not boot')
    print('PATCH OK (readback verified)'); return changed

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('iso',type=Path); p.add_argument('reference',type=Path); p.add_argument('member'); p.add_argument('replacement',type=Path); p.add_argument('--expect',type=Path); p.add_argument('--apply',action='store_true'); p.add_argument('--backup',type=Path)
    a=p.parse_args(); require(not a.apply or a.backup is not None,'--apply requires local --backup path')
    require(a.iso.resolve()!=a.reference.resolve() and a.iso.resolve()!=a.replacement.resolve(),'ISO and inputs must differ')
    if a.backup: require(not a.backup.exists(),'backup must be a new file')
    require(a.replacement.stat().st_size<=LIMIT,'replacement exceeds safety limit')
    if a.expect: require(a.expect.stat().st_size<=LIMIT,'expected resource exceeds safety limit')
    new=a.replacement.read_bytes(); expected=a.expect.read_bytes() if a.expect else None
    with a.iso.open('r+b' if a.apply else 'rb',buffering=0) as fp:
        base,size=dat_extent(fp)
        patch(fp,base,size,a.reference,a.member.replace('\\','/').lower(),new,expected,a.backup,a.apply)
if __name__=='__main__':
    try: main()
    except (ValueError,OSError,ImportError) as e: sys.exit('kf4_iso_resource: '+str(e))
