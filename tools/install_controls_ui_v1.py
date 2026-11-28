#!/usr/bin/env python3
"""Install/revert Controls UI v1 on the tested Analog Settings v1 sources."""
import argparse
import hashlib
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
PAYLOAD=ROOT/'tools/controls_ui_v1'
MENU=ROOT/'src/game/ui/menu_screens.c'
KEY=ROOT/'src/mod/keyconfig.c'

def sha(b): return hashlib.sha256(b).hexdigest()
def replace_one(s,a,b):
    if s.count(a)!=1: raise ValueError('Unexpected anchor: '+a)
    return s.replace(a,b,1)
def transform(data,reverse=False):
    s=data.decode('utf-8')
    pairs=[('extern int KF4KeyConfig_Frame(void);','extern int KF4KeyConfig_Frame(void);\nextern void KF4Controls_DrawSystemPart(SpritePacket *part,int entry,int selected,int alpha);')]
    for suffix in ('kind + 1000','kind'):
        pairs.append(('MenuSprite_Draw((int)&system_parts[i], '+suffix+', system_menu_line, screen_part_alphas[i]);','KF4Controls_DrawSystemPart(&system_parts[i], '+suffix+', system_menu_line, screen_part_alphas[i]);'))
    for a,b in pairs:
        s=replace_one(s,b,a) if reverse else replace_one(s,a,b)
    return s.encode('utf-8')
def atomic(path,data):
    tmp=path.with_name(path.name+'.controls-ui.tmp')
    tmp.write_bytes(data)
    os.chmod(tmp,path.stat().st_mode & 0o777)
    os.replace(tmp,path)
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action',choices=('apply','clear','status'))
    action=parser.parse_args().action
    before=(PAYLOAD/'keyconfig_before.c').read_bytes(); after=(PAYLOAD/'keyconfig.c').read_bytes()
    if (sha(before),sha(after))!=KEY_HASHES: raise SystemExit('Payload integrity error')
    m=MENU.read_bytes(); k=KEY.read_bytes()
    if sha(m)==MENU_HASHES[0] and k==before: state='analog-settings-v1'
    elif sha(m)==MENU_HASHES[1] and k==after: state='controls-ui-v1'
    else: raise SystemExit('Unknown or mixed source state; no files changed. Inspect git diff.')
    if action=='status': print('CONTROLS UI V1:',state); return
    target='controls-ui-v1' if action=='apply' else 'analog-settings-v1'
    if state==target: print('CONTROLS UI V1:',action,'OK; already',state); return
    reverse=action=='clear'
    new_m=transform(m,reverse)
    if sha(new_m)!=MENU_HASHES[0 if reverse else 1]: raise SystemExit('Transform hash mismatch; no files changed')
    atomic(MENU,new_m); atomic(KEY,before if reverse else after)
    print('CONTROLS UI V1:',action,'OK; 2 files changed')
KEY_HASHES=('5152bfe287a4e14bd5aa609324f9a5146f1a3435b1ba524be643394c461d9a7c', '44390517052eeb9e8d4f168fa80c3c7bc7b71220831570ec412c2d1763184c1e')
MENU_HASHES=('a2c1820ca84eedc965a8b1ba1eca96b115fe99decbe4de36c44f865e23b4671b', 'e82e828aecd393bbc52269e9a88229142cc3520fde96d73aa157a1535eae56c8')

if __name__=='__main__': main()
