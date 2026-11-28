#!/usr/bin/env python3
"""Install one reviewed retail data exception; no game code changes."""
from pathlib import Path
import hashlib
import os
import tempfile

OLD = '90a2583836bdff8b051fef9e0e287823cb4e5ae06e9ad43df4d0ff6d0917da0f'
NEW = '261ae6f0bd8853adde250a6e294ee83115f6d5b2ec3070692983a3eb8116bf97'
ANCHOR = b"    ('.rodata', 0x00443A2C, 0x001DA9E3): 'libm e_rem_pio2.c: two_over_pi constant',\n"
LINE = b"    ('.sdata', 0x00446B18, 0x00101010): 'backdrop_shade_color[0]: RGB 0x10,0x10,0x10; Menu_DrawBackdropPlain',\n"

def sha(data):
    return hashlib.sha256(data).hexdigest()

def install(path):
    old = path.read_bytes()
    if sha(old) == NEW:
        print('FOV AUDIT FIX: already applied')
        return
    if sha(old) != OLD or old.count(ANCHOR) != 1:
        raise SystemExit('Unexpected tools/modbuild.py version; no files changed')
    new = old.replace(ANCHOR, ANCHOR + LINE)
    if sha(new) != NEW:
        raise SystemExit('FOV AUDIT FIX: integrity check failed; no files changed')
    compile(new, str(path), 'exec')
    fd, tmp = tempfile.mkstemp(prefix='.modbuild-fov-', dir=path.parent)
    try:
        with os.fdopen(fd, 'wb') as fp:
            fp.write(new)
        os.chmod(tmp, path.stat().st_mode & 0o777)
        os.replace(tmp, path)
    finally:
        if os.path.exists(tmp):
            os.unlink(tmp)
    print('FOV AUDIT FIX: applied; game sources, baseline and MEM_END unchanged')

if __name__ == '__main__':
    install(Path(__file__).resolve().parent / 'modbuild.py')
