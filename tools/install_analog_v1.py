#!/usr/bin/env python3
"""Install/remove the isolated native analog test on the pinned decomp snapshot."""
import argparse
import hashlib
import json
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
SOURCE = Path('src/game/player/player_update.c')
MODULE = Path('src/mod/analog.c')
PAYLOAD = Path('tools/analog_v1/analog.c')
BASE = Path('build/mod/baseline')
EXPECTED = 'fef80b98044450ea216b7707ce6ba2313249dae7a582b2c9a81edf34f7077a60'
EDITS = [
    (b'#include "input/pad.h"\n', b'#include "input/pad.h"\n\n/* Native analog module: same EE compiler/ABI as the game. */\nextern u16 KF4Analog_Held(u16 held);\nextern u16 KF4Analog_LadderHeld(u16 held);\nextern void KF4Analog_Apply(u16 buttons, f32 top_speed, f32 top_turn, f32 top_look);\n'),
    (b'    held = pad_state.held;\n    pressed = pad_state.pressed;\n    player_previous = player_state;', b'    held = KF4Analog_Held(pad_state.held);\n    pressed = pad_state.pressed;\n    player_previous = player_state;'),
    (b'        Ladder_DispatchPad(held, pressed);', b'        Ladder_DispatchPad(KF4Analog_LadderHeld(held), pressed);'),
    (b'    /* falling */\n    if (game_status.player_control', b'    KF4Analog_Apply(buttons, top_speed, top_turn, top_look);\n\n    /* falling */\n    if (game_status.player_control'),
]

def die(s):
    raise SystemExit('analog: ' + s)

def sha(b):
    return hashlib.sha256(b).hexdigest()

def transform(data, reverse=False):
    for before, after in (reversed(EDITS) if reverse else EDITS):
        a, b = (after, before) if reverse else (before, after)
        if data.count(a) != 1:
            die('unexpected source anchor: ' + a[:70].decode())
        data = data.replace(a, b, 1)
    return data

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=('apply', 'clear'))
    a = p.parse_args()
    if not (BASE/'manifest.json').is_file():
        die('frozen modbuild baseline missing')
    manifest = json.loads((BASE/'manifest.json').read_text())
    if manifest['hashes'].get(str(SOURCE)) != EXPECTED:
        die('player_update.c not in the expected frozen baseline')
    if 'repack_extended' not in Path('tools/modbuild.py').read_text():
        die('ModBuild v2 is required')
    if Path('src/mod/build_probe.c').exists() or Path('src/game/input/input.c').read_bytes() != (BASE/'input.c').read_bytes():
        die('clear temporary build probe first: .venv/bin/python tools/mod_probe.py clear')
    current = SOURCE.read_bytes()
    payload = PAYLOAD.read_bytes()
    if MODULE.exists() and MODULE.read_bytes() != payload:
        die('src/mod/analog.c contains other changes; refusing to overwrite')
    if a.action == 'apply':
        if sha(current) == EXPECTED:
            new = transform(current)
        elif sha(transform(current, reverse=True)) == EXPECTED:
            new = current
        else:
            die('player_update.c contains unrelated changes')
        MODULE.parent.mkdir(exist_ok=True, parents=True)
        MODULE.write_bytes(payload)
        SOURCE.write_bytes(new)
    else:
        if sha(current) != EXPECTED:
            new = transform(current, reverse=True)
            if sha(new) != EXPECTED:
                die('unrelated changes detected; no files written')
            SOURCE.write_bytes(new)
        if MODULE.exists():
            MODULE.unlink()
    print('ANALOG V1:', a.action, 'OK')
    print('Only player_update.c and src/mod/analog.c were affected.')

if __name__ == '__main__':
    main()
