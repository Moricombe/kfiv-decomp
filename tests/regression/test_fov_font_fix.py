#!/usr/bin/env python3
"""Host tests for installed FOV source; no EE toolchain or game assets required."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
from pathlib import Path
import os, subprocess, tempfile
root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
    exe = Path(d)/'test'
    subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2','-Wall','-Wextra','-Werror','-I'+str(root/'src/mod'),str(root/'tests/host/fov_font_fix/test_fov.c'),'-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
