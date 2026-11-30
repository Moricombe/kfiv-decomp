#!/usr/bin/env python3
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]/'host'/'keyconfig_v3'
with tempfile.TemporaryDirectory() as d:
    binary=Path(d)/'test'
    subprocess.run(['cc','-std=c89','-O2','-Wall','-Wextra',str(root/'test_keyconfig.c'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
