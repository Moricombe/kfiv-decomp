#!/usr/bin/env python3
"""Compile the actual retail caller and always-on gold helper with host mocks."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / 'src/game/item/gold.c').read_text()
start = source.index('extern int KF4Gold_DropFromEntity(')
end = source.index('\n}', source.index('int Gold_DropFromEntity(Entity *entity) {', start)) + 2
inc = ['-I' + str(ROOT / 'src/game'), '-I' + str(ROOT / 'include')]
inc += ['-idirafter' + str(p) for p in (ROOT / 'src/sce').iterdir() if p.is_dir()]
with tempfile.TemporaryDirectory() as tmp:
    caller = Path(tmp) / 'caller.c'
    # The original zero-gold branch has a deliberately unmatched return value;
    # callers ignore it. Normalize only the extracted host copy for modern GCC.
    caller.write_text('#include "item/gold.h"\n#include <math.h>\n#include <stdlib.h>\n' + source[start:end].replace('return; // match:', 'return 0; // host only, match:') + '\n')
    exe = Path(tmp) / 'gold'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu89', '-O2', '-Wall', '-Wextra', '-Werror', *inc,
                    str(caller), str(ROOT / 'src/mod/auto_gold.c'), str(ROOT / 'tests/host/auto_gold/test_gold.c'), '-lm', '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
