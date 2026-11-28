#!/usr/bin/env python3
"""Install lossless curve packing on Movement v1 (FOV is independent)."""
import argparse, hashlib, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'src/mod/analog.c'
PATCH=ROOT/'tools/mod_memory_v1/curves.patch'
BEFORE='4ed248167a69057a5f8f352797a4a145dcec7b8bd80578b986adb1bd10999373'
AFTER='729898eb16312ff196a2ac7b663ec484b994482456fc13417ed43d096ee2d609'
PATCH_HASH='d9b8fec3eed2379403754f8388ec5f3420174878775bae762643668af60ae061'
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('action',choices=('apply','clear','status')); a=p.parse_args().action
    current=sha(SOURCE)
    if current not in (BEFORE,AFTER): raise SystemExit('Unexpected analog.c revision; no changes made')
    if a=='status': print('MEMORY:', 'packed' if current==AFTER else 'original'); return
    target=AFTER if a=='apply' else BEFORE
    if current==target: print('MEMORY: already in requested state'); return
    if sha(PATCH)!=PATCH_HASH: raise SystemExit('Patch integrity error')
    args=['git','apply','--whitespace=nowarn']+(['--reverse'] if a=='clear' else [])
    subprocess.run(args+['--check',str(PATCH)],cwd=ROOT,check=True)
    subprocess.run(args+[str(PATCH)],cwd=ROOT,check=True)
    if sha(SOURCE)!=target: raise SystemExit('Unexpected output hash; inspect git diff')
    print('MEMORY:',a,'OK')
if __name__=='__main__': main()
