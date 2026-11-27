#!/usr/bin/env python3
"""Isolated test changes; restore only files owned by this probe."""
import argparse
from pathlib import Path
import os

os.chdir(Path(__file__).resolve().parents[1])
SOURCE = Path('src/game/input/input.c')
BASE = Path('build/mod/baseline/input.c')
EXTRA = Path('src/mod/build_probe.c')
CODE = '''/* Temporary native build probe. Remove after validation. */
#include "common.h"
#include "input/pad.h"

volatile u32 mod_probe_cookie[4] = { 0x4B463456, 0x13572468, 0, 0 };
volatile u32 mod_probe_bss[4];

void ModBuild_Probe(void) {
    if (mod_probe_bss[0] == 0 && mod_probe_bss[1] == 0) {
        mod_probe_bss[0] = mod_probe_cookie[0];
        mod_probe_bss[1] = mod_probe_cookie[1];
    }
    if (mod_probe_cookie[0] == 0x4B463456 &&
        mod_probe_cookie[1] == 0x13572468 &&
        mod_probe_bss[0] == 0x4B463456 &&
        mod_probe_bss[1] == 0x13572468) {
        attack_button = PAD_TRIANGLE;
        magic_button = PAD_SQUARE;
    }
}
'''


def replace_once(s, old, new):
    if s.count(old) != 1:
        raise SystemExit(f'probe: unexpected source: {old}')
    return s.replace(old, new, 1)


def variants(base):
    fixed = replace_once(base, 'attack_button = PAD_SQUARE;', 'attack_button = PAD_TRIANGLE;')
    fixed = replace_once(fixed, 'magic_button = PAD_TRIANGLE;', 'magic_button = PAD_SQUARE;')
    extended = replace_once(base, 'void Input_SetDefaultControls(void) {', 'extern void ModBuild_Probe(void);\n\nvoid Input_SetDefaultControls(void) {')
    extended = replace_once(extended, '    pause_button = PAD_START;\n}', '    pause_button = PAD_START;\n    ModBuild_Probe();\n}')
    return {'clear': base, 'fixed': fixed, 'extended': extended}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mode', choices=('fixed', 'extended', 'clear'))
    a = p.parse_args()
    if not BASE.is_file():
        raise SystemExit('probe: run ./build_mod.sh init first')
    base = BASE.read_text()
    versions = variants(base)
    if SOURCE.read_text() not in versions.values():
        raise SystemExit('probe: input.c has other modifications; refusing to overwrite')
    if EXTRA.exists() and EXTRA.read_text() != CODE:
        raise SystemExit('probe: build_probe.c has other modifications; refusing to overwrite')
    if a.mode == 'extended':
        EXTRA.parent.mkdir(exist_ok=True, parents=True)
        EXTRA.write_text(CODE)
    elif EXTRA.exists():
        EXTRA.unlink()
    SOURCE.write_text(versions[a.mode])
    print('PROBE:', a.mode)
    print('Only input.c and the temporary src/mod/build_probe.c are affected.')


if __name__ == '__main__':
    main()
