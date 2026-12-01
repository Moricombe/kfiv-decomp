# Enhanced build

Target: NTSC-U, SLUS_203.18. Use a Linux/WSL checkout with the period toolchain and Python environment described in [UPSTREAM.md](UPSTREAM.md). The Enhanced build is deliberately separate from the matching build.

## Existing development checkout

Run from the repository root. Preserve `build/mod/baseline/`, the generated assembly and original matching inputs. Never run `git clean -fdx` or reinitialize the baseline as routine maintenance. Do not run `build.sh` on modified game sources.

```bash
set -euo pipefail
KF4_PLAYER_RELOCATE=0 KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended 2>&1 | tee mod-build.log
.venv/bin/python tools/report_mod_memory.py
sha256sum build/mod/kfiv.elf
```

Require `MOD BUILD OK`, all configured retail function slots preserved (seven previously verified groups totaling 224 functions, plus `src/game/item/gold.c`), no whole-unit fallback for any of these groups, successful address/layout validation and `MEM_END = 0x01E80000`. Do not deploy a stale or pending ELF on failure. The ceiling is not proof of runtime heap sufficiency. Record the actual function count, memory report and ELF SHA-256; the final post-Auto-Loot Gold metrics are not yet documented.

Compile cache defaults to enabled. Set `KF4_COMPILE_CACHE=0` for an independent recompilation; all final validation and linking must still run. Do not run concurrent builds. `KF4_PLAYER_RELOCATE=1` and `KF4_RETAIL_SLOTS=0` are diagnostic alternatives, not release settings.

## Fresh environment / baseline

The frozen baseline must be made from the exact clean matching source revision and its verified retail build, before adding `src/mod/*.c`. The current Enhanced checkout cannot initialize a baseline directly. The imported matching commit is `8c353af`; a complete fresh Enhanced bootstrap procedure has not yet been validated. Consult the original matching instructions and retain a trusted existing baseline until such a procedure is tested. `./build_mod.sh init` is only for the initial clean matching environment; never repeat on a working Enhanced checkout.

The baseline stores the matching ELF, linker and symbol scripts, object list, original objects and source hashes. Original ROM SHA-1: `87615665d1a4a88e57942126a03ab7ad03cd42c6`. Do not publish these local artifacts.

## Diagnostics

```bash
.venv/bin/python tools/collect_slot_probe.py --output /mnt/f/KF4/player_update-slot-probe.zip
```

Collect immediately after a slot failure, before recompiling. Keep the probe private because it contains disc-derived objects. See [TESTING.md](TESTING.md) and [DEPLOYMENT.md](DEPLOYMENT.md).
