#!/usr/bin/env python3
"""Apply or clear the native Settings glyph renderer fix, only on exact FOV v1."""
import argparse, hashlib, os, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
ASSETS=ROOT/'tools/fov_font_fix'
TARGET=ROOT/'src/mod/fov.c'
OLD='a84a0c00c1823247d1965f43b01747d730d7023521ac03a75ac20ac80b4477a6'
NEW='c8b13ee9a9cfd890b4402d7393f97d359bf3dcefed47a897672ef85c91602bcc'
def sha(x): return hashlib.sha256(x).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('action', choices=['apply','clear','status']); a=p.parse_args().action
    current=sha(TARGET.read_bytes())
    if current not in (OLD,NEW): raise SystemExit('Unexpected fov.c; no files modified')
    if a=='status': print('FOV font:', 'fixed' if current==NEW else 'original v1'); return
    goal=NEW if a=='apply' else OLD
    if current==goal: print('FOV font:',a,'OK (already installed state)'); return
    data=(ASSETS/('fov.c' if a=='apply' else 'fov_before.c')).read_bytes()
    if sha(data)!=goal: raise SystemExit('Payload hash mismatch; no files modified')
    fd,tmp=tempfile.mkstemp(prefix='.fov-font-',dir=TARGET.parent)
    try:
        with os.fdopen(fd,'wb') as f: f.write(data)
        os.chmod(tmp,TARGET.stat().st_mode&0o777); os.replace(tmp,TARGET)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)
    print('FOV font:',a,'OK')
if __name__=='__main__': main()
