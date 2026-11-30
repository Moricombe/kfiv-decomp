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
    (p/'input').mkdir(); (p/'player').mkdir(); (p/'core').mkdir(); (p/'gfx').mkdir(); (p/'map').mkdir(); (p/'sound').mkdir()
    (p/'core/game.h').write_text('''typedef struct { int player_control,movement_input_enabled,update_hold_flags,paused,bit12,bit2,bit3,bit4,save_requested,bit6,item_use_cooldown,player_run_disabled,bit8,bit14,bit9; } GameStatus;
extern GameStatus game_status;
void GameLoop_OpenRequestedMenu(void);
''')
    (p/'gfx/screen.h').write_text('typedef struct { int step; } ScreenFade; extern ScreenFade screen_fade;\n')
    (p/'map/map.h').write_text('void MapChange_RunToEnd(void);\n')
    (p/'sound/sound_game.h').write_text('int Sound_PlayCommon(int value); int Sound_PlayMenu(int value);\n')
    (p/'player/player_update.h').write_text('void Player_ResetForNewGame(void);\n')
    (p/'common.h').write_text('#include <stddef.h>\ntypedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef float f32;\n')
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
    (p/'player/player.h').write_text('''typedef struct { f32 walk_speed, strafe_speed, turn_speed, look_speed; int levelling,running,ladder,death_timer,timed_flags[6],airborne,hp_now,max_weight,weight,movement_halved,landing_slow_timer,item_action_step,equipment[8],ancient_set,in_water,underwater,power,magic,power_gauge,power_gauge_delay,mp_now; struct { int values[9]; } defence_stats; f32 aim_speed; struct { f32 y; } rotation; } PlayerState;
typedef struct { u16 player_power, player_magic, strength_gauge; } PlayerShot;
extern PlayerState player_state;
#define PLAYER_IS_VIEW_LEVELLING(p) ((p)->levelling)
#define PLAYER_IS_RUNNING(p) ((p)->running)
#define PLAYER_IS_ON_LADDER(p) ((p)->ladder)
#define PLAYER_IS_AIRBORNE(p) ((p)->airborne)
#define PLAYER_IS_IN_WATER(p) ((p)->in_water)
#define PLAYER_IS_UNDERWATER(p) ((p)->underwater)
#define PLAYER_ITEM_ACTION_IDLE 0
#define EQUIP_SHIELD 0
#define ITEM_ANCIENT_SHIELD 10
#define ITEM_WORN_INDEX(i) (i)
#define PLAYER_WEARS_ANCIENT_SET(p) ((p)->ancient_set)
''')
    shutil.copyfile(ROOT/'src/mod/analog.c', p/'analog.c')
    shutil.copyfile(ROOT/'tests/host/movement_v1/test_input.c', p/'test_input.c')
    # Extract the actual hit handler, preserving its statements; only its
    # surrounding game types and downstream effects are mocked on the host.
    attack=(ROOT/'src/game/player/attack.c').read_text()
    start=attack.index('void Attack_HitPlayer(Unk1B1470Request *request, Unk1B1470Extra *extra) {')
    end=attack.index('\n}',start)+2
    (p/'attack_hit_player.inc').write_text(attack[start:end]+'\n')
    subprocess.run([os.environ.get('CC','cc'), '-std=c99','-Wall','-Wextra','-Werror','-I'+str(p),str(p/'test_input.c'),'-lm','-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)

with tempfile.TemporaryDirectory() as temp:
    p=Path(temp)
    for name in ('analog.c','keyconfig.c'):
        shutil.copyfile(ROOT/'src/mod'/name,p/name)
    shutil.copyfile(ROOT/'tests/host/movement_v1/test_keyconfig.c',p/'test_keyconfig.c')
    shutil.copyfile(ROOT/'tests/host/movement_v1/test_math.c',p/'test_math.c')
    cc=os.environ.get('CC','cc')
    subprocess.run([cc,'-std=c99','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-DKF4_ANALOG_HOST_TEST','-c',str(p/'analog.c'),'-o',str(p/'analog.o')],check=True)
    subprocess.run([cc,'-std=c89','-O2','-Wall','-Wextra','-Werror',str(p/'test_keyconfig.c'),str(p/'analog.o'),'-lm','-o',str(p/'menu_test')],check=True)
    subprocess.run([str(p/'menu_test')],check=True)
    subprocess.run([cc,'-std=c99','-O2','-Wall','-Wextra','-Werror',str(p/'test_math.c'),'-lm','-o',str(p/'math_test')],check=True)
    subprocess.run([str(p/'math_test')],check=True)
