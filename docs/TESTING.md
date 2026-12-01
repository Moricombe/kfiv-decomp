# Regression testing

Run from the repository root using the project virtual environment and a host C compiler. Current tests live in `tests/regression/`; C harnesses and historical source fixtures retain their original revision names under `tests/host/`. The v1 save patch and reader are retained in `tests/fixtures/save_persistence_v1/` for the real v1/v2-to-v3 migration tests (v2 serializer is also retained under `tests/fixtures/save_persistence_v2/`). The original curve generator remains in `tools/mod_memory_v1/`.

## Current regression suite

```bash
.venv/bin/python tests/run_tests.py
```

The runner executes the current host tests, including the movement and memory-report tests invoked by the memory regression, and checks local EE objects. Missing EE objects cause failure unless `--host-only` is explicitly supplied. The ISO test reports a partial result if PyCdlib is unavailable. Missing optional input files are reported as skipped, never as passed. For a strict complete run, supply original resource and probe paths:

```bash
.venv/bin/python tests/run_tests.py --require-complete \
    --tmx /path/to/original/menu.tmx \
    --tail-probe /path/to/player_update-slot-probe.zip
```

Optional `--retail-probe ZIP` selects archived EE objects instead of local objects. `--save PATH` exercises an additional original save; it never writes the supplied save. To inspect a save, use `.venv/bin/python tests/regression/test_save_persistence_v3.py --inspect PATH`.

Individual test scripts can still be executed directly from `tests/regression/`. `test_retail_slots_v1.py` is retained as a specialized older object/FOV regression, not counted in the default suite; its compatibility with current code requires separate verification. The ten scripts in `tests/legacy/` preserve older checks, some of which expect obsolete interfaces; they are not current regression gates. Do not interpret a legacy failure as evidence of a new regression without examining its assumptions. No old test assertions have been removed except the obsolete exact builder-revision requirement in the Address Audit regression, which now exercises the current audit function with its original behavioral assertions.

## Feature and resource checks

```bash
.venv/bin/python tests/regression/test_save_persistence_v3.py
.venv/bin/python tests/regression/test_auto_gold_v1.py
.venv/bin/python tests/regression/test_quick_hud_probe.py --gage /path/to/gage.tx2 --qhud /path/to/menu/quickhud.bin --font /path/to/font.tmr
.venv/bin/python tests/regression/test_quickhud_pack.py
.venv/bin/python tests/regression/test_kf4_iso_build.py
```

Run the resource checks separately; the core runner does not supply real HUD assets or invoke the standalone resource packer and ISO rebuild regressions. Back up the Memory Card and test native saves across a full restart, not savestates. Check assignment order, active selections, depleted items, v1/v2 migration, cross-save isolation, and New Game. Verify Auto-Loot Gold on player kills while chest and map gold retain normal interaction.

## Cleanup acceptance

Before and after cleanup run the strict build from [BUILD.md](BUILD.md); compare the successful ELF SHA-256, including a cache-disabled build. Preserve baseline, address audit, memory ceiling and all configured retail slots (including gold.c). Record individual regression results and investigate failures before committing. Test a copy of the memory card, never the sole save. Host tests do not establish EE ABI, actual GS/DMA behavior, or hardware compatibility.
