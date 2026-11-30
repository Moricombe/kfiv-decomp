#!/usr/bin/env python3
"""Exact curve regression and existing movement regression on installed source."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import hashlib, os, shutil, subprocess, sys, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
from mod_memory_v1.pack_curves import TABLE_SHA
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    shutil.copyfile(ROOT/'src/mod/analog.c',p/'analog.c')
    shutil.copyfile(ROOT/'tests/host/mod_memory_v1/test_curves.c',p/'test_curves.c')
    subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function',str(p/'test_curves.c'),'-lm','-o',str(p/'test')],check=True)
    data=subprocess.check_output([str(p/'test')])
    assert len(data)==51*257*2 and hashlib.sha256(data).hexdigest()==TABLE_SHA
    print('PASS: all 13107 Q15 samples identical; 6684774 bitwise interpolation checks; cache changes',flush=True)
subprocess.run([sys.executable,str(ROOT/'tests/regression/test_movement_v1.py')],cwd=ROOT,check=True)
subprocess.run([sys.executable,str(ROOT/'tests/regression/test_memory_report.py')],cwd=ROOT,check=True)
