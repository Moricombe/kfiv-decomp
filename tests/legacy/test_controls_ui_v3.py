#!/usr/bin/env python3
"""Host-only regression tests using the actual installed analog.c and mock game state."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
from pathlib import Path
import subprocess
import tempfile
import shutil
import os
ROOT=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as temp:
    p=Path(temp)
    (p/'input').mkdir(); (p/'player').mkdir()
    (p/'common.h').write_text('#include <stddef.h>\ntypedef unsigned char u8; typedef unsigned short u16; typedef float f32;\n')
    # Reuse definitions from the actual pad.h, not a separately maintained mask list.
    hdr=(ROOT/'src/game/input/pad.h').read_text()
    start=hdr.index('#define PAD_MODE_DIGITAL'); end=hdr.index('} PadReport;')+len('} PadReport;')
    (p/'input/pad.h').write_text(hdr[start:end]+'''\ntypedef struct { u16 held, pressed; int type; } PadState;
extern PadState pad_state;
PadReport *Pad_GetReport(int, int);
extern u16 forward_button, back_button, step_left_button, step_right_button,
           turn_left_button, turn_right_button, look_down_button, look_up_button,
           attack_button, magic_button, action_button, menu_button, shortcut_button;
''')
    (p/'player/player.h').write_text('''typedef struct { f32 walk_speed, strafe_speed, turn_speed, look_speed; int levelling; } PlayerState;
extern PlayerState player_state;
#define PLAYER_IS_VIEW_LEVELLING(p) ((p)->levelling)
''')
    shutil.copyfile(ROOT/'src/mod/analog.c', p/'analog.c')
    shutil.copyfile(ROOT/'tests/host/analog_settings_v1/test_input.c', p/'test_input.c')
    subprocess.run([os.environ.get('CC','cc'), '-std=c99','-Wall','-Wextra','-Werror','-I'+str(p),str(p/'test_input.c'),'-lm','-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)

with tempfile.TemporaryDirectory() as temp:
    p=Path(temp)
    for name in ('analog.c','keyconfig.c'):
        shutil.copyfile(ROOT/'src/mod'/name,p/name)
    shutil.copyfile(ROOT/'tests/host/controls_ui_v3/test_keyconfig.c',p/'test_keyconfig.c')
    shutil.copyfile(ROOT/'tests/host/analog_settings_v1/test_math.c',p/'test_math.c')
    cc=os.environ.get('CC','cc')
    subprocess.run([cc,'-std=c99','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-DKF4_ANALOG_HOST_TEST','-c',str(p/'analog.c'),'-o',str(p/'analog.o')],check=True)
    subprocess.run([cc,'-std=c89','-O2','-Wall','-Wextra','-Werror',str(p/'test_keyconfig.c'),str(p/'analog.o'),'-lm','-o',str(p/'menu_test')],check=True)
    subprocess.run([str(p/'menu_test')],check=True)
    subprocess.run([cc,'-std=c99','-O2','-Wall','-Wextra','-Werror',str(p/'test_math.c'),'-lm','-o',str(p/'math_test')],check=True)
    subprocess.run([str(p/'math_test')],check=True)
