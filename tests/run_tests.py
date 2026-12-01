#!/usr/bin/env python3
"""Run current regressions; report unavailable integration inputs separately."""
import argparse
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
REG = ROOT / 'tests/regression'
CORE = ('test_build_repair_v1', 'test_fov_audit_fix', 'test_fov_font_fix',
        'test_iso_slot', 'test_kf4_dat_pack', 'test_mod_memory_v1',
        'test_pack', 'test_quick_balance_v3', 'test_quick_items_v1',
        'test_quick_slots_ui_v1', 'test_save_persistence_v3',
        'test_quick_hud_probe', 'test_auto_gold_v1')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--host-only', action='store_true', help='omit EE object checks')
    p.add_argument('--tmx', type=Path, help='original menu.tmx')
    p.add_argument('--tail-probe', type=Path, help='original pre-fix player_update probe ZIP')
    p.add_argument('--retail-probe', type=Path, help='optional retail slots v2 probe ZIP')
    p.add_argument('--save', type=Path, help='optional original extracted memory-card save')
    p.add_argument('--require-complete', action='store_true', help='return nonzero for skipped/partial checks')
    args = p.parse_args()
    results = []

    def run(name, extra=()):
        print('\n=== ' + name + ' ===', flush=True)
        proc = subprocess.run([sys.executable, str(REG / (name + '.py')), *map(str, extra)], cwd=ROOT,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
        print(proc.stdout, end='', flush=True)
        state = 'FAIL' if proc.returncode else ('PARTIAL' if 'SKIP:' in proc.stdout else 'PASS')
        results.append((name, state))

    def skip(name, reason):
        print('SKIP: ' + name + ': ' + reason, flush=True)
        results.append((name, 'SKIP'))

    for name in CORE:
        extra = ('--save', args.save.resolve()) if name == 'test_save_persistence_v3' and args.save else ()
        run(name, extra)
    # Memory test already invokes movement and memory-report regressions.
    run('test_retail_slots_v2', ('--helpers-only',))
    if args.host_only:
        skip('retail EE objects', '--host-only')
    else:
        run('test_retail_slots_v2', ('--probe', args.retail_probe.resolve()) if args.retail_probe else ())
    if args.tmx:
        run('test_kf4_resources_v1', (args.tmx.resolve(),))
    else:
        skip('test_kf4_resources_v1', '--tmx not supplied')
    if args.tail_probe:
        run('test_retail_tail_fix_v1', ('--probe', args.tail_probe.resolve()))
    else:
        skip('test_retail_tail_fix_v1', '--tail-probe not supplied')
    print('\n=== SUMMARY ===')
    for name, state in results:
        print(f'{state:8} {name}')
    failed = any(state == 'FAIL' for _, state in results)
    incomplete = any(state != 'PASS' for _, state in results)
    return int(failed or (args.require_complete and incomplete))


if __name__ == '__main__':
    sys.exit(main())
