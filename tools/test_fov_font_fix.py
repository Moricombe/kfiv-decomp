#!/usr/bin/env python3
"""Host tests for installed FOV source; no EE toolchain or game assets required."""
from pathlib import Path
import os, subprocess, tempfile
root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    exe = Path(d)/'test'
    subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2','-Wall','-Wextra','-Werror','-I'+str(root/'src/mod'),str(root/'tools/fov_font_fix/test_fov.c'),'-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
