#!/usr/bin/env python3
"""Update only Key Config v2 C source. Do not touch modbuild or audit fixes."""
import argparse, os, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser(); p.add_argument('action', choices=['apply','clear']); args=p.parse_args()
    old=(ROOT/'tools/keyconfig_v3/keyconfig_v2.c').read_bytes()
    new=(ROOT/'tools/keyconfig_v3/keyconfig.c').read_bytes()
    path=ROOT/'src/mod/keyconfig.c'
    before,after=(old,new) if args.action=='apply' else (new,old)
    data=path.read_bytes()
    if data==after:
        print('KEY CONFIG V3: already',args.action); return
    if data!=before: raise SystemExit('Unexpected src/mod/keyconfig.c; refusing to overwrite edits')
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:
        f.write(after); temp=Path(f.name)
    try:
        temp.chmod(path.stat().st_mode & 0o777); os.replace(temp,path)
    finally:
        if temp.exists(): temp.unlink()
    print('KEY CONFIG V3:',args.action,'OK')
if __name__=='__main__': main()
