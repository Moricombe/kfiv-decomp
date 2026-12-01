#!/usr/bin/env python3
"""Host tests of the native weight restoration and unrestricted Quick Slots."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import os, re, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
inc=['-I'+str(ROOT/'src/game'),'-I'+str(ROOT/'include')]+['-idirafter'+str(p) for p in (ROOT/'src/sce').iterdir() if p.is_dir()]
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'quick'
    # Compile the real menu input state machine, not an idealized press-only mock.
    source=(ROOT/'src/game/ui/menu_draw.c').read_text()
    names=('MenuPad_StepHorizontal','MenuPad_StepVertical','MenuPad_StepHorizontalFrom','MenuPad_StepVerticalFrom','MenuPad_Update')
    def body(name):
        start=re.search(r'(?m)^(?:static int|s16) '+name+r'\([^;\n]*\) \{',source).start()
        end=source.index('\n}',start)+2
        return source[start:end]
    variables=re.findall(r'(?m)^static s(?:8|32) (?:stick_)?(?:horizontal|vertical)_(?:repeating|idle_frames|held_frames) = 0;[^\n]*',source)
    assert len(variables)==12
    retail=Path(tmp)/'retail_menu_pad.c'
    retail.write_text('#include "input/pad.h"\n#include "ui/menu_draw.h"\n'+'\n'.join(variables+[body(n) for n in names])+'\n')
    # Compile the actual retail stat rebuild, with unrelated stat helpers stubbed.
    player_source=(ROOT/'src/game/player/player_update.c').read_text()
    start=player_source.index('void Player_RecomputeStats(void) {')
    end=player_source.index('\n}',start)+2
    recompute=Path(tmp)/'retail_recompute.c'
    macro=re.search(r'(?m)^#define SET_SCALED\(n\).*$',player_source).group(0)
    recompute.write_text('#include <string.h>\n#include "player/player.h"\n#include "item/item.h"\n'
        'extern LevelRecord weapon_level_records[70];\nextern void KF4Quick_FinalizeStats(void);\n'
        '#pragma GCC diagnostic ignored "-Wunused-but-set-variable"\n#pragma GCC diagnostic ignored "-Wpointer-sign"\n'+macro+'\n'+
        player_source[start:end].replace('Player_RecomputeStats(void)', 'KF4Test_RecomputeStats(void)',1)+'\n')
    subprocess.run([os.environ.get('CC','cc'),'-std=gnu89','-O2','-Wall','-Wextra','-Werror',*inc,str(ROOT/'src/mod/quick_items.c'),'-I'+str(ROOT/'src/mod'),str(ROOT/'tests/host/quick_balance_v3/test_balance.c'),str(retail),str(recompute),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
