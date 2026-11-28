#!/usr/bin/env python3
"""Apply or revert Controls UI v2 only on the exact v1 source."""
import argparse, hashlib, os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
P=ROOT/'tools/controls_ui_v2'
KEY=ROOT/'src/mod/keyconfig.c'
MENU=ROOT/'src/game/ui/menu_screens.c'
def sha(b): return hashlib.sha256(b).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action',choices=('apply','clear','status'))
    action=parser.parse_args().action
    before=(P/'keyconfig_before.c').read_bytes(); after=(P/'keyconfig.c').read_bytes()
    if (sha(before),sha(after))!=HASHES: raise SystemExit('Payload integrity error')
    if sha(MENU.read_bytes())!=MENU_HASH: raise SystemExit('Unexpected menu_screens.c; no files changed')
    current=KEY.read_bytes()
    if current not in (before,after): raise SystemExit('Unexpected keyconfig.c; no files changed')
    state='v1' if current==before else 'v2'
    if action=='status': print('CONTROLS UI:',state);return
    target=after if action=='apply' else before
    if current==target: print('CONTROLS UI:',action,'OK (already installed)');return
    tmp=KEY.with_name(KEY.name+'.ui-v2.tmp')
    tmp.write_bytes(target);os.chmod(tmp,KEY.stat().st_mode & 0o777);os.replace(tmp,KEY)
    print('CONTROLS UI:',action,'OK')
HASHES=('44390517052eeb9e8d4f168fa80c3c7bc7b71220831570ec412c2d1763184c1e', '6c735eb58a35443f1ee101951dd56a41e127aa849d590124b05c59ca51e39c41')
MENU_HASH='e82e828aecd393bbc52269e9a88229142cc3520fde96d73aa157a1535eae56c8'
if __name__=='__main__': main()
