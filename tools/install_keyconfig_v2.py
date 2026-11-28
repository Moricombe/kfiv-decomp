#!/usr/bin/env python3
"""Source-level Key Config v2 on Mapping v1; exact version guards and rollback."""
import argparse, hashlib, os
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

def one(s,a,b):
    if s.count(a)!=1: raise ValueError('Unexpected anchor: '+a[:100])
    return s.replace(a,b,1)

def menu(s):
    s=one(s,'static void Menu_UpdateButtonConfig(void);','static void Menu_UpdateButtonConfig(void);\nextern void KF4KeyConfig_Begin(void);\nextern int KF4KeyConfig_Frame(void);')
    a=s.index('static void Menu_ReadButtonSettings(void) {')
    b=s.index('/* the pad button bit',a)
    chunk=s[a:b]; end=chunk.rfind('}')
    s=s[:a]+chunk[:end]+'    KF4KeyConfig_Begin();\n'+chunk[end:]+s[b:]
    a=s.index('static void Menu_UpdateButtonConfig(void) {')
    b=s.index('/* Opens the menu screen Menu_UpdateCardCheck',a)
    chunk=s[a:b]
    anchor='    if ((menu_buttons & PAD_UP) && menu_input_enabled != 0) {'
    # There is just one first input branch; keep original code reachable to preserve
    # old static data/constant pools, and reuse the complete original fade tail.
    chunk=one(chunk,anchor,'    if (KF4KeyConfig_Frame()) goto keyconfig_native_fades;\n\n'+anchor)
    chunk=one(chunk,'    switch (system_screen_state) {','keyconfig_native_fades:\n    switch (system_screen_state) {')
    return s[:a]+chunk+s[b:]

def input_c(s):
    s=one(s,'#include "save/save_state.h"','#include "save/save_state.h"\nextern void KF4KeyConfig_ProtectPhysicalActions(void);')
    return one(s,'    pad_state = pad_states[0];','    pad_state = pad_states[0];\n    KF4KeyConfig_ProtectPhysicalActions();')

def build(s):
    return one(s,'MEM_END = 0x01E70000  # initial conservative ceiling; not a permanent limit','MEM_END = 0x01E80000  # Key Config v2: provisional ceiling; leaves 512 KiB below _stack')

TRANS={'src/game/ui/menu_screens.c':menu,'src/game/input/input.c':input_c,'tools/modbuild.py':build}
HASHES = {'src/game/ui/menu_screens.c': ('37ef8763b94aa6bb2c9647266371206449bb7ee0004b27fad4528e945112a914', 'a2c1820ca84eedc965a8b1ba1eca96b115fe99decbe4de36c44f865e23b4671b'), 'src/game/input/input.c': ('25855a39558f326da9b8ae51f636ccd82baf3e3331270151f88bb3102fc629ff', '59ca0bda6c95377376485d3e85b6bf55fd9a788979c56010fc3abc5d216b64e6'), 'tools/modbuild.py': ('42728ff37623c7488af17fce1c9ccafcab971eaf4a828b29d14f0f0c9ff03d7e', '063d90ecaae0842ad11db0806e2140d286aacd6cd4863aed326673748bb15b26')}
NEW='src/mod/keyconfig.c'

def digest(b): return hashlib.sha256(b).hexdigest()
def atomic(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    tmp=path.with_name(path.name+'.keyconfig.tmp'); tmp.write_bytes(data); os.replace(tmp,path)

def main():
    p=argparse.ArgumentParser(); p.add_argument('action',choices=['apply','clear']); args=p.parse_args()
    backup=ROOT/'build/mod/keyconfig_v2_backup'; changes=[]
    newdata=(ROOT/'tools/keyconfig_v2/keyconfig.c').read_bytes(); newpath=ROOT/NEW
    for name,fn in TRANS.items():
        path=ROOT/name; data=path.read_bytes(); old,new=HASHES[name]; got=digest(data)
        if args.action=='apply':
            if got==new: continue
            if got!=old: raise SystemExit('Unexpected source: '+name)
            result=fn(data.decode()).encode()
            if digest(result)!=new: raise SystemExit('Generated hash mismatch: '+name)
            target=backup/name
            if target.exists() and target.read_bytes()!=data: raise SystemExit('Backup conflict: '+name)
        else:
            if got==old: continue
            if got!=new: raise SystemExit('Refusing to discard edits: '+name)
            result=(backup/name).read_bytes()
            if digest(result)!=old: raise SystemExit('Invalid backup: '+name)
        changes.append((name,path,data,result))
    if newpath.exists() and newpath.read_bytes()!=newdata: raise SystemExit('Unexpected existing '+NEW)
    if args.action=='apply':
        for name,path,data,result in changes: atomic(backup/name,data)
        for name,path,data,result in changes: atomic(path,result)
        atomic(newpath,newdata)
    else:
        for name,path,data,result in changes: atomic(path,result)
        if newpath.exists(): newpath.unlink()
    print('KEY CONFIG V2:',args.action,'OK')
if __name__=='__main__': main()
