#!/usr/bin/env python3
"""Apply or revert the reviewed ModBuild cache/probe update."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import tempfile

ROOT=Path(__file__).resolve().parents[1]
KIT=ROOT/'tools/build_repair_v1'

def sha(b): return hashlib.sha256(b).hexdigest() if b is not None else None

def read(p): return p.read_bytes() if p.is_file() else None

def write(p,data):
    if data is None:
        p.unlink(missing_ok=True);return
    p.parent.mkdir(parents=True,exist_ok=True)
    mode=(p.stat().st_mode&0o777) if p.exists() else 0o644
    with tempfile.NamedTemporaryFile(dir=p.parent,delete=False) as f:
        tmp=Path(f.name);f.write(data)
    try:
        os.chmod(tmp,mode);os.replace(tmp,p)
    finally:tmp.unlink(missing_ok=True)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=('apply','clear','status'));a=p.parse_args().action
    hashes=json.loads((KIT/'hashes.json').read_text());original={};target={};states=[]
    for n,(before,after) in hashes.items():
        path=ROOT/n;cur=read(path);h=sha(cur)
        if h not in (before,after):raise SystemExit('Unexpected revision: '+n+'; no files changed')
        states.append(h==after);original[path]=cur
        payload=read(KIT/Path(n).name)
        if sha(payload)!=after:raise SystemExit('Invalid payload: '+n)
        old=read(KIT/'modbuild.original.py') if before else None
        if sha(old)!=before:raise SystemExit('Invalid rollback payload: '+n)
        target[path]=payload if a=='apply' else old
    if len(set(states))!=1:raise SystemExit('Mixed revisions; no files changed')
    if a=='status':print('BUILD REPAIR V1:', 'installed' if states[0] else 'not installed');return
    if states[0]==(a=='apply'):print('BUILD REPAIR V1: already in requested state');return
    done=[]
    try:
        for path,data in target.items():
            if data is not None:compile(data,str(path),'exec')
        for path,data in target.items():
            write(path,data);done.append(path)
        for path,data in target.items():
            if read(path)!=data:raise RuntimeError('write verification failed: '+str(path))
    except Exception:
        for path in reversed(done):write(path,original[path])
        raise
    print('BUILD REPAIR V1:',a,'OK; game sources, frozen baseline and MEM_END unchanged')

if __name__=='__main__':main()
