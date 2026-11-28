#!/usr/bin/env python3
"""Native logical input phase 1, on Analog v1 + Input Isolation v1."""
import argparse, hashlib, os, re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
# The private gameplay word deliberately reuses PAD_* numeric values but is
# not a physical pad word. Do not pass it to menu or script input consumers.
VIRTUAL={'forward_button':'PAD_UP','back_button':'PAD_DOWN','turn_left_button':'PAD_LEFT','turn_right_button':'PAD_RIGHT','step_left_button':'PAD_L1','step_right_button':'PAD_R1','look_down_button':'PAD_L2','look_up_button':'PAD_R2','attack_button':'PAD_SQUARE','magic_button':'PAD_TRIANGLE','action_button':'PAD_CROSS','menu_button':'PAD_CIRCLE','shortcut_button':'PAD_SELECT'}

def replace(s,a,b):
    if s.count(a)!=1: raise ValueError('unexpected source anchor: '+a[:100])
    return s.replace(a,b)

def virtual(s):
    return re.sub(r'\b('+'|'.join(VIRTUAL)+r')\b',lambda m:VIRTUAL[m[0]],s)

def player(s):
    s=virtual(s)
    s=replace(s,'if ((PAD_CROSS & held) &&','if ((PAD_L3 & held) &&')
    s=replace(s,'held &= ~(PAD_TRIANGLE | PAD_CROSS | PAD_CIRCLE | PAD_SELECT);','held &= ~(PAD_TRIANGLE | PAD_CROSS | PAD_CIRCLE | PAD_SELECT | PAD_L3);')
    return s

def ladder(s):
    s=virtual(s)
    return replace(s,'#include "player/magic_ladder.h"','#include "player/magic_ladder.h"\n#include "input/pad.h"')

def input_c(s):
    for a,b in [('step_right_button = PAD_R1;','step_right_button = PAD_SQUARE;'),('look_up_button = PAD_R2;','look_up_button = PAD_TRIANGLE;'),('attack_button = PAD_SQUARE;','attack_button = PAD_R1;'),('magic_button = PAD_TRIANGLE;','magic_button = PAD_R2;'),('shortcut_button = PAD_SELECT;','shortcut_button = PAD_SQUARE;')]:
        s=replace(s,a,b)
    return s

def analog(s):
    s=virtual(s)
    a=s.index('/* The retail movement masks'); b=s.index('u16 KF4Analog_Held',a)
    s=s[:a]+'''/* Translate physical bindings into a private, fixed gameplay action word.
 * Movement and camera directions are exclusively synthesized from the sticks.
 * step_left_button is temporary saved storage for Run; UI relabeling follows.
 * PAD_L3 in the private word means Run, not the physical L3 button. */
static u16 map_actions(u16 raw) {
    u16 out = 0;
    if (raw & attack_button) out |= PAD_SQUARE;
    if (raw & magic_button) out |= PAD_TRIANGLE;
    if (raw & action_button) out |= PAD_CROSS;
    if (raw & menu_button) out |= PAD_CIRCLE;
    if (raw & shortcut_button) out |= PAD_SELECT;
    if (raw & step_left_button) out |= PAD_L3;
    return out;
}

'''+s[b:]
    s=replace(s,'    u16 movement_mask;\n','')
    a=s.index('    movement_mask ='); b=s.index('    held = physical_held;',a)
    s=s[:a]+'''    physical_held = map_actions(held & report->held);
    physical_pressed = map_actions(pad_state.pressed & report->pressed);
'''+s[b:]
    s=replace(s,'    return pressed & physical_pressed;','    (void)pressed;\n    return physical_pressed;')
    return s

TRANS={'src/game/player/player_update.c':player,'src/game/player/magic_ladder.c':ladder,'src/game/input/input.c':input_c,'src/mod/analog.c':analog}
# HASHES filled below from exact shipped sources; fail closed for any other revisions.
HASHES = {'src/game/player/player_update.c': ('5c3db576fce895cd631d3fc4f7dd160a8fa8acedfdfc4a8a4ca8183bcabf0681', 'be79f38598bf4aa8be1b1e86864a1c6864f3d6cf74f842181b3f49d4511f0069'), 'src/game/player/magic_ladder.c': ('af7f32aa4f38f63d707910faadc846b7464c6acab48019b715fba6ffab64e9fa', 'b25afd5e54c5f54c43cf31f3a16a5f0dbc392d5047892c36d5df021ef5566a2d'), 'src/game/input/input.c': ('dbde0e0a9881222ca42fa6ab63e17a2a4437d9aa3099507046addac89ac5f79e', '25855a39558f326da9b8ae51f636ccd82baf3e3331270151f88bb3102fc629ff'), 'src/mod/analog.c': ('2dfea50a74f0cbcc98ee1fc898e301962e98f21f85b1f63d7b5832ec7bcc1941', 'b667c8f4bd95924b8fe2b07cc4e46011d3132f68c75a946395dcf7707b11b154')}

def digest(b): return hashlib.sha256(b).hexdigest()

def main():
    p=argparse.ArgumentParser(); p.add_argument('action',choices=['apply','clear']); args=p.parse_args()
    backup=ROOT/'build/mod/button_mapping_v1_backup'
    changes=[]
    for name,fn in TRANS.items():
        path=ROOT/name; data=path.read_bytes(); old,new=HASHES[name]
        if args.action=='apply':
            if digest(data)==new: continue
            if digest(data)!=old: raise SystemExit('Unexpected source: '+name)
            result=fn(data.decode()).encode()
            if digest(result)!=new: raise SystemExit('Unexpected generated hash: '+name)
        else:
            if digest(data)==old: continue
            if digest(data)!=new: raise SystemExit('Refusing to discard edits: '+name)
            result=(backup/name).read_bytes()
            if digest(result)!=old: raise SystemExit('Invalid backup: '+name)
        changes.append((name,path,data,result))
    if args.action=='apply':
        for name,path,data,result in changes:
            target=backup/name; target.parent.mkdir(parents=True,exist_ok=True)
            if target.exists() and target.read_bytes()!=data: raise SystemExit('Backup conflict: '+name)
            target.write_bytes(data)
    for name,path,data,result in changes:
        tmp=path.with_name(path.name+'.mapping.tmp'); tmp.write_bytes(result); os.replace(tmp,path)
    print('BUTTON MAPPING V1:',args.action,'OK;',len(changes),'files changed')

if __name__=='__main__': main()
