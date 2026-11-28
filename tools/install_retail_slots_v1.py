#!/usr/bin/env python3
"""Install experimental fixed-slot linking; verified revision only."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
KIT = ROOT/'tools/retail_slots_v1'

def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=['apply','clear','status']);a=p.parse_args().action
    hashes=json.loads((KIT/'hashes.json').read_text())
    states=[]
    for n,(before,after) in hashes.items():
        current=sha(ROOT/n)
        if current not in (before,after): raise SystemExit('Unexpected revision: '+n+'; no files changed')
        states.append(current==after)
    if len(set(states))!=1:raise SystemExit('Mixed revisions; inspect git diff, no changes made')
    if a=='status':print('RETAIL SLOTS:', 'installed' if states[0] else 'not installed');return
    target=a=='apply'
    if states[0]==target:print('RETAIL SLOTS: already in requested state');return
    args=['git','apply','--whitespace=nowarn']+([] if target else ['--reverse'])
    patch=str(KIT/'slots.patch')
    subprocess.run(args+['--check',patch],cwd=ROOT,check=True)
    subprocess.run(args+[patch],cwd=ROOT,check=True)
    for n,(before,after) in hashes.items():
        if sha(ROOT/n)!=(after if target else before):raise SystemExit('Unexpected result: '+n+'; inspect git diff')
    print('RETAIL SLOTS:',a,'OK; baseline and MEM_END unchanged')
if __name__=='__main__':main()
