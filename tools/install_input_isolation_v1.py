#!/usr/bin/env python3
"""Apply/revert physical input isolation on the exact working Analog v1 sources."""
import argparse
import hashlib
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLAYER = Path('src/game/player/player_update.c')
ANALOG = Path('src/mod/analog.c')

def sha(data):
    return hashlib.sha256(data).hexdigest()

def die(msg):
    raise SystemExit('input isolation: ' + msg)

OLD_HELD = b'''static u16 physical_held, stick_bits;
static u8 active, drove_view;

u16 KF4Analog_Held(u16 held) {
    PadReport *report;
    active = 0;
    stick_bits = 0;
    physical_held = 0;
    if (pad_state.type != PAD_MODE_ANALOG && pad_state.type != PAD_MODE_PRESSURE) {
        drove_view = 0;
        return held;
    }
    report = Pad_GetReport(0, 0);
    if (report == NULL || report->status != 0 || (report->type_and_length & 15) < 3) {
        drove_view = 0;
        return held;
    }
    active = 1;
    physical_held = report->held;
    left = shape_stick(report->left_stick_x, report->left_stick_y, 0);
    right = shape_stick(report->right_stick_x, report->right_stick_y, 1);
    /* Remove only the stock decoder's synthetic directions. Physical buttons
       retain their original behavior until the remapping stage. */
    held &= (u16)~((held & (u16)~physical_held) & (PAD_DIRECTIONS | PAD_L2 | PAD_R2));
'''
NEW_HELD = b'''static u16 physical_held, physical_pressed, stick_bits;
static u8 active, drove_view;

/* The retail movement masks still encode the virtual stick directions.
 * Remove physical contributions BEFORE synthesizing those directions.
 * Never modify pad_state or the driver report: menus retain retail input.
 */
u16 KF4Analog_Held(u16 held) {
    PadReport *report;
    u16 movement_mask;
    active = 0;
    stick_bits = 0;
    physical_held = 0;
    physical_pressed = 0;
    if (pad_state.type == PAD_MODE_NONE) {
        drove_view = 0;
        return 0;
    }
    report = Pad_GetReport(0, 0);
    if (report == NULL || report->status != 0 || (report->type_and_length & 15) < 1) {
        drove_view = 0;
        return 0;
    }
    movement_mask = forward_button | back_button | step_left_button | step_right_button |
                    turn_left_button | turn_right_button | look_down_button | look_up_button;
    physical_held = held & report->held & (u16)~movement_mask;
    physical_pressed = report->pressed & (u16)~movement_mask;
    held = physical_held;
    if ((pad_state.type != PAD_MODE_ANALOG && pad_state.type != PAD_MODE_PRESSURE) ||
        (report->type_and_length & 15) < 3) {
        drove_view = 0;
        return held;
    }
    active = 1;
    left = shape_stick(report->left_stick_x, report->left_stick_y, 0);
    right = shape_stick(report->right_stick_x, report->right_stick_y, 1);
'''
ANALOG_EDITS = [
    (OLD_HELD, NEW_HELD),
    (b'/* The dominant LS axis controls ladders; do not restore bits stripped by\n   Player_Update\'s legality masks. Preserve actual digital buttons. */',
     b'''/* Only physical action edges, never stock stick-generated edges. */
u16 KF4Analog_Pressed(u16 pressed) {
    return pressed & physical_pressed;
}

/* The dominant LS axis controls ladders; do not restore bits stripped by
   Player_Update's legality masks. Preserve the filtered action buttons. */'''),
]
PLAYER_EDITS = [
    (b'extern u16 KF4Analog_Held(u16 held);\n', b'extern u16 KF4Analog_Held(u16 held);\nextern u16 KF4Analog_Pressed(u16 pressed);\n'),
    (b'    held = KF4Analog_Held(pad_state.held);\n    pressed = pad_state.pressed;\n',
     b'    held = KF4Analog_Held(pad_state.held);\n    pressed = KF4Analog_Pressed(pad_state.pressed);\n'),
]
# Exact known source hashes, filled from the distributed Analog v1 package.
EXPECTED = {'src/game/player/player_update.c': ('05a0838bee6d3ff1cf54ae5761a65b26a45a47e52df067917c7d6532a3b60183', '5c3db576fce895cd631d3fc4f7dd160a8fa8acedfdfc4a8a4ca8183bcabf0681'), 'src/mod/analog.c': ('57dda22329842d297a96ef72ee368e470f28d6b8fec7c480edc50743d8bba0b9', '2dfea50a74f0cbcc98ee1fc898e301962e98f21f85b1f63d7b5832ec7bcc1941')}

def transform(data, edits, reverse=False):
    for a, b in (reversed(edits) if reverse else edits):
        if reverse:
            a, b = b, a
        if data.count(a) != 1:
            die('source anchor mismatch: ' + repr(a[:80]))
        data = data.replace(a, b, 1)
    return data

def main():
    os.chdir(ROOT)
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=['apply','clear','status'])
    action = p.parse_args().action
    prepared = []
    states = []
    for path, edits in ((PLAYER, PLAYER_EDITS), (ANALOG, ANALOG_EDITS)):
        if not path.is_file():
            die('missing ' + str(path))
        data = path.read_bytes()
        before, after = EXPECTED[str(path)]
        if sha(data) == before:
            state = 'v1'
        elif sha(data) == after:
            state = 'isolated'
        else:
            die(str(path) + ' differs from the expected sources; no changes made')
        states.append(state)
        if action == 'apply' and state == 'v1':
            updated = transform(data, edits)
            target = after
        elif action == 'clear' and state == 'isolated':
            updated = transform(data, edits, reverse=True)
            target = before
        else:
            continue
        if sha(updated) != target:
            die('internal hash mismatch for ' + str(path))
        prepared.append((path, updated))
    if len(set(states)) != 1:
        die('mixed source state; inspect before proceeding')
    for path, updated in prepared:
        path.write_bytes(updated)
    print('INPUT ISOLATION V1:', action, 'OK', '(' + (states[0] if action == 'status' else 'isolated' if action == 'apply' else 'v1') + ')')
    print('Only player_update.c and src/mod/analog.c can be changed.')

if __name__ == '__main__':
    main()
