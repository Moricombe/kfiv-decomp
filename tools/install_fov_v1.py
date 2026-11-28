#!/usr/bin/env python3
"""Apply/revert FOV v1 on the exact Controls UI v3 menu and retail game loop."""
import argparse, hashlib, subprocess
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / 'tools/fov_v1/fov.patch'
HASHES = {'src/game/core/game_loop.c': ('a60702635d3b1150490d6987f1541349e652341c14e4613b250816ca3801d073', '050ca4bf78c604fa1ad012e4774a5a12814c9f7f7ca5d8ca120a8bdf9cd8da7d'), 'src/game/ui/menu_screens.c': ('e82e828aecd393bbc52269e9a88229142cc3520fde96d73aa157a1535eae56c8', '889a3e571c306b0b46ef59e95feb8e2aba07803491e695043401a0b55db37aa3'), 'src/mod/fov.c': (None, 'a84a0c00c1823247d1965f43b01747d730d7023521ac03a75ac20ac80b4477a6')}
PATCH_HASH = '780be6bb50f3fb16e08c77ce7ef90b783d9aaae10df3a3513a25f268bfe7185e'

def sha(data): return hashlib.sha256(data).hexdigest()

def states():
    result = []
    for name, hashes in HASHES.items():
        path = ROOT / name
        current = sha(path.read_bytes()) if path.is_file() else None
        if current not in hashes:
            raise SystemExit('Unexpected source, no changes made: ' + name)
        result.append(hashes.index(current))
    if len(set(result)) != 1:
        raise SystemExit('Mixed revisions; restore a consistent Git checkpoint before retrying')
    return result[0]

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=('apply', 'clear', 'status'))
    a = p.parse_args().action
    current = states()
    if a == 'status':
        print('FOV:', 'v1' if current else 'not installed'); return
    target = int(a == 'apply')
    if current == target:
        print('FOV:', a, 'OK (already in requested state)'); return
    if sha(PATCH.read_bytes()) != PATCH_HASH:
        raise SystemExit('Patch integrity error')
    args = ['git','apply','--whitespace=nowarn']
    if not target: args.append('--reverse')
    subprocess.run(args+['--check',str(PATCH)],cwd=ROOT,check=True)
    subprocess.run(args+[str(PATCH)],cwd=ROOT,check=True)
    if states()!=target: raise SystemExit('Unexpected output hash; inspect git diff')
    print('FOV:',a,'OK')

if __name__=='__main__': main()
