#!/usr/bin/env python3
"""Apply/revert Analog Movement v1 on the exact Controls UI v3 sources."""
import argparse, hashlib, subprocess
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / 'tools/movement_v1/movement.patch'
HASHES = {'src/mod/analog.c': ('82cfc1bfa84431c942a6fb4010808b65372b557520f1c54a67345e0b8aa5107d', '4ed248167a69057a5f8f352797a4a145dcec7b8bd80578b986adb1bd10999373'), 'src/mod/keyconfig.c': ('10dcd3a4ba3eac4cb8500f189f9a7abec69f170a05af2be959f86f123a1f663f', 'e82cfdf1e95696748f9a4f9760a0168cb2e4c398dac1b76db436cfbc72c3b727'), 'src/game/player/player_update.c': ('be79f38598bf4aa8be1b1e86864a1c6864f3d6cf74f842181b3f49d4511f0069', '37a2c74d14f7717c5d077c79fd21f08bb18905ab8ef4999e4fba4378346c5a00')}

def sha(data):
    return hashlib.sha256(data).hexdigest()

def states():
    result = []
    for name, hashes in HASHES.items():
        path = ROOT / name
        if not path.is_file():
            raise SystemExit('Missing source: ' + name)
        h = sha(path.read_bytes())
        if h not in hashes:
            raise SystemExit('Unexpected source, no changes made: ' + name)
        result.append(hashes.index(h))
    return result

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=('apply', 'clear', 'status'))
    a = p.parse_args().action
    current = states()
    if len(set(current)) != 1:
        raise SystemExit('Mixed revisions; restore a consistent Git checkpoint before retrying')
    if a == 'status':
        print('MOVEMENT:', 'v1' if current[0] else 'Controls UI v3')
        return
    target = int(a == 'apply')
    if current[0] == target:
        print('MOVEMENT:', a, 'OK (already in requested state)')
        return
    if sha(PATCH.read_bytes()) != PATCH_HASH:
        raise SystemExit('Patch integrity error')
    args = ['git', 'apply', '--whitespace=nowarn']
    if not target:
        args.append('--reverse')
    subprocess.run(args + ['--check', str(PATCH)], cwd=ROOT, check=True)
    subprocess.run(args + [str(PATCH)], cwd=ROOT, check=True)
    if states() != [target] * len(HASHES):
        raise SystemExit('Unexpected output hash; inspect git diff')
    print('MOVEMENT:', a, 'OK')

PATCH_HASH = '4b921cf617ef70cd58e7bc34d9242d1f67179b922c4ca464d95051fe97f22848'
if __name__ == '__main__':
    main()
