KFIV Enhanced PS2 — Native Key Config v2 (test build)
Prerequisites: uploaded decomp revision, ModBuild v2 fix, Analog v1,
Input Isolation v1 and Button Mapping Core v1 applied. No new game assets.

This changes two retail C translation units and adds src/mod/keyconfig.c.
Menu_UpdateButtonConfig calls the new C screen, then retains the original fade
and return state machine. Both title and in-game Key Config use that handler.
No code hooks, runtime patcher, old KF4MOD code or new save format.

Six assignable actions: Attack, Magic, Run, Interact, Item use, Inventory.
Choices: L1/L2/R1/R2, Cross/Square/Triangle/Circle, Select, L3/R3.
START is reserved for Pause and D-pad for future quickslots. No Dash yet.
Left/Right changes the selected action. If another action owns the chosen
button, the two assignments swap. Circle applies staged changes and exits;
Triangle discards them and exits. Cross on Restore defaults resets the six
staged actions; Circle applies. Invalid/duplicate layout is loaded as defaults
IN THE EDITOR only. Legacy valid bindings remain as saved until edited/reset.
Normal game save/load already serializes the six original u16 fields. No
additional memory card writes or separate profile format. Test persistence.
Menu navigation stays physical. Pickup confirm/cancel stays Cross/Circle.
Script behavior and ladder/magic effects with arbitrary remaps need game tests.
Input_Update removes only synthetic shoulder bits for Attack/Interact when
mapped to L2/R2, keeping physical held/edge values and leaving pad_states intact.

Large menu_screens.c moves as a whole under current ModBuild. Ceiling increases
from 0x01E70000 to 0x01E80000; at least 512 KiB remains below _stack=0x01F00000
in the linker address map, not a proof of actual heap sufficiency. All existing
layout/relocation/absolute-address checks remain enabled. If an audit or layout
check fails, STOP, share log and address-audit.txt if generated. Do not init,
rebuild matching, disable validator or deploy a stale ELF.

Deploy (from WSL, download archive to F:\KF4):
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_keyconfig_v2.zip
.venv/bin/python tools/install_keyconfig_v2.py apply
.venv/bin/python tools/test_keyconfig_v2.py
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-keyconfig-v2.log

ONLY AFTER MOD BUILD OK, independent commands:
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply
The second command is optional. Close the game before modifying either ISO.
No ISO rebuild or dummy files needed.

Rollback:
.venv/bin/python tools/install_keyconfig_v2.py clear
./build_mod.sh build --extended
Then deploy successful ELF as usual. Installer checks exact source SHA-256 and
refuses to overwrite unrelated edits. It preserves previous tested modules.

Tests done on host: installer apply/idempotence/clear/reapply; C89 host logic,
button swaps, uniqueness, reset, cancel, apply, invalid layout handling, raw
shoulder filter and bounded native glyph strings; syntax against real headers
using Clang MIPS64 target (not EE ABI proof). Not tested with EE GCC/LD or in game.
