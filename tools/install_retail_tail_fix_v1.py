#!/usr/bin/env python3
"""Apply/clear exact retail_slots.py tail-padding correction."""
import argparse
import hashlib
import os
from pathlib import Path
import tempfile

ROOT=Path(__file__).resolve().parents[1]
KIT=ROOT/'tools/retail_tail_fix_v1'
TARGET=ROOT/'tools/retail_slots.py'

def sha(data):return hashlib.sha256(data).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=('apply','clear','status'));a=p.parse_args().action
    old=(KIT/'retail_slots.original.py').read_bytes();new=(KIT/'retail_slots.py').read_bytes()
    assert sha(old)=='7956dcc1cab7d5c2dd1bf3e5605b0b73554274ab52208fbcebd6e313a93cf8c2','invalid original payload'
    assert sha(new)=='eb23969343f03a6cd30088f13e2275d29503bbf09062914bf3b3f2ea42ed6374','invalid corrected payload'
    cur=TARGET.read_bytes()
    if cur not in (old,new):raise SystemExit('Unexpected retail_slots.py revision; no files changed')
    if a=='status':print('RETAIL TAIL FIX V1:', 'installed' if cur==new else 'not installed');return
    dest=new if a=='apply' else old
    if cur==dest:print('RETAIL TAIL FIX V1: already in requested state');return
    compile(dest,str(TARGET),'exec')
    mode=TARGET.stat().st_mode&0o777
    with tempfile.NamedTemporaryFile(dir=TARGET.parent,delete=False) as f:
        tmp=Path(f.name);f.write(dest)
    try:
        os.chmod(tmp,mode);os.replace(tmp,TARGET)
    finally:tmp.unlink(missing_ok=True)
    if TARGET.read_bytes()!=dest:raise RuntimeError('write verification failed')
    print('RETAIL TAIL FIX V1:',a,'OK; strict verifier, game sources, cache and frozen baseline unchanged')

if __name__=='__main__':main()
