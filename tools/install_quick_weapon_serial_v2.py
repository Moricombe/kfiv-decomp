#!/usr/bin/env python3
"""Apply/revert Quick Weapon Serial v2 (requires installed Quick Weapon Diagnostics v1)."""
import argparse,hashlib,json,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
KIT=ROOT/'tools/quick_weapon_serial_v2'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=('apply','clear','status'));a=p.parse_args().action
    hashes=json.loads((KIT/'hashes.json').read_text());states=[]
    for n,(before,after) in hashes.items():
        current=sha(ROOT/n)
        if current not in (before,after):raise SystemExit('Unexpected revision: '+n+'; no files changed')
        states.append(current==after)
    if len(set(states))!=1:raise SystemExit('Mixed revisions; inspect git diff; no files changed')
    if a=='status':print('QUICK WEAPON SERIAL V2:', 'installed' if states[0] else 'not installed');return
    target=a=='apply'
    if states[0]==target:print('QUICK WEAPON SERIAL V2: already in requested state');return
    args=['git','apply','--whitespace=nowarn']+([] if target else ['--reverse'])
    patch=str(KIT/'serial.patch')
    subprocess.run(args+['--check',patch],cwd=ROOT,check=True)
    subprocess.run(args+[patch],cwd=ROOT,check=True)
    for n,(before,after) in hashes.items():
        if sha(ROOT/n)!=(after if target else before):raise SystemExit('Unexpected result: '+n+'; inspect git diff')
    print('QUICK WEAPON SERIAL V2:',a,'OK; baseline and MEM_END unchanged')
if __name__=='__main__':main()
