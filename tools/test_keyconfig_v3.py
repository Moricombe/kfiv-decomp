#!/usr/bin/env python3
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parent/'keyconfig_v3'
with tempfile.TemporaryDirectory() as d:
    binary=Path(d)/'test'
    subprocess.run(['cc','-std=c89','-O2','-Wall','-Wextra',str(root/'test_keyconfig.c'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
