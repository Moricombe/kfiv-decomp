KFIV Enhanced PS2 — native mod-build v1 (experimental extension)
Target: USA SLUS_203.18, kfiv-decomp snapshot 09adc15974b2936b09943d2a55cc29fa472a79b2

Prerequisite: completed matching build with original ROM SHA-1
87615665d1a4a88e57942126a03ab7ad03cd42c6. Work in the Linux repository root.
This package does not contain game data, original game files, or code from old KF4MOD.
It adds three files: build_mod.sh, tools/modbuild.py, tools/mod_probe.py.

Install (WSL):
  cd ~/ps2dev/kfiv-decomp-main
  git switch -c enhanced-ps2   # omit if this branch already exists
  unzip /mnt/f/KF4/kfiv_modbuild_v1.zip -d .
  chmod +x build_mod.sh

1. Freeze the successful matching build BEFORE modifying game source:
  ./build_mod.sh init
  ./build_mod.sh build 2>&1 | tee mod-noop.log
Expect FROZEN BASELINE OK, the matching SHA-1 and MOD BUILD OK.
It reuses frozen retail objects and re-links them to a separate ELF. Existing matching
build/kfiv.elf and the build.sh workflow are untouched. Generated asm and absolute
symbol scripts are not regenerated. Do NOT run build.sh after modifying game code.

2. Fixed-layout source-level test (do not proceed until the no-op passed):
  .venv/bin/python tools/mod_probe.py fixed
  ./build_mod.sh build 2>&1 | tee mod-fixed.log
Attack and Magic defaults are swapped (Triangle and Square); test on a fresh game
configuration (saved control mappings may override defaults). Matching is NOT required
for an edited build. The script rejects size/alignment changes and symbol movements.

3. Experimental extended link (only after fixed-layout test runs in emulator):
  .venv/bin/python tools/mod_probe.py extended
  ./build_mod.sh build --extended 2>&1 | tee mod-extended.log
This replaces the fixed probe with a different probe, adding a regular C call from
Input_SetDefaultControls() into src/mod/build_probe.c. The probe changes the two button
defaults only if initialized extension data and the BSS state are valid. The extension
contains separately linked code, initialized data and BSS. Test boot, mappings, menus,
movement, zone transitions and saving in PCSX2, then on PS2. Use a fresh virtual card
or an empty card slot without erasing real saves.

Export only after the relevant build succeeded and the existing ISO transfer is done:
  cp build/mod/kfiv.elf /mnt/f/KF4/original/SLUS_203.18
  cd /mnt/f/KF4
  # If KFIV_TEST.iso already exists, remove only that test ISO (never original.iso)
  rm -f KFIV_TEST.iso
  mkps2iso compact.xml
No dummy files are added. Use one current test image.

4. Restore the two temporary probe sources after testing:
  cd ~/ps2dev/kfiv-decomp-main
  .venv/bin/python tools/mod_probe.py clear
  ./build_mod.sh build
The clear action refuses to overwrite unrelated edits. It restores source only, not
an already exported ISO. Build/export the intended version afterwards.

Build internals and limits:
- Frozen object order, matching ELF, original linker script, symbol scripts and all
  retail objects live under build/mod/baseline/. Do not delete this directory or
  run git clean -fdx. Keep one frozen baseline per source revision.
- Native modified ELF is build/mod/kfiv.elf. Map/script: build/mod/kfiv.map, kfiv.ld.
- Ordinary mode: no changes to old section sizes, addresses or global symbol values.
- Extended mode: moved changed .text objects are linked normally into .mod_text;
  old slots are reserved with alignment holes in the original .text. No runtime hooks.
  Existing data/BSS and literal pool sizes and named symbol locations remain fixed.
  New src/mod/*.c units are compiled with -G0 for GCC AND assembler. GP-dependent
  small sections in new objects are refused. New data belongs in src/mod.
- New .mod_bss is above original _end, then a separately loaded .mod_text/.mod_data
  segment. Startup is assembled from crt0 with only the two BSS-clear _end references
  changed to _mod_clear_end; heap is started from the new _end. The inclusive final
  quadword clear is accounted for. Initial conservative ceiling is 0x01E70000.
- Existing code is not overwritten at runtime. An ELF loader must support two PT_LOAD
  segments for the extended mode; this must be verified on actual hardware.
- Extended audit checks absolute symbols, unchanged aligned data words and direct J/JAL
  into the old relocated slots. It refuses suspicious candidates, including possible
  false positives. It is not a comprehensive proof of all raw address references
  (e.g. arbitrary LUI/LO pairs, DMA data, function interior references).
- Changes requiring enlargement of existing .lit4/.data/.rodata/.sdata/.bss units or
  C ABI changes are not enabled yet. Work around new state using src/mod, or extend
  the linker in a later verified stage. No modern FPU/double assumptions.
- Source changes are compiled with the upstream compiler and flags; all unchanged
  retail objects are reused. Header changes force recompilation of C units and are
  conservatively rejected if the SDK output changes. No arbitrary extra C flags.
- The new linker and probe have only passed syntax and pure generation tests in the
  assistant environment. Actual EE GCC / ld 2.10 compilation, second PT_LOAD behavior,
  and console execution are not tested here. Treat extended as experimental. If any
  command fails, do not export the ELF. Send the relevant log and any audit report.
