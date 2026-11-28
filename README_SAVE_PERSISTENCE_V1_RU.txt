KF IV Enhanced PS2 — Memory Card Settings Persistence v1
USA SLUS-203.18; prerequisite Retail Slots Final (camera fix).

Install from repo root:
  .venv/bin/python tools/install_save_persistence_v1.py apply
  .venv/bin/python tools/test_save_persistence_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-save-persistence-v1.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-save-persistence-memory.log
No init, no resource edits. Expect 42 retail slots for game.c; confirm from build log.
If build fails or game.c falls back to whole-unit relocation, investigate before deploying.
Test on a COPY of a Memory Card, not the sole copy of a save.
Read-only inspection of extracted save:
  .venv/bin/python tools/test_save_persistence_v1.py --inspect /path/to/BASLUS-20318Gxx
Optional host test with existing pre-extension save (never writes input):
  .venv/bin/python tools/test_save_persistence_v1.py --save /path/to/BASLUS-20318Gxx

Format: decoded image 0x15400 bytes; inner state size 0x14080.
Stock controls always serialized into 0x20..0x3b. Runtime globals unchanged by save.
64-byte record at 0x14304..0x14343, little endian:
  +00 4 bytes KF4E
  +04 u16 version=1
  +06 u16 size=64
  +08 u32 IEEE CRC32 (field treated as zero during calculation)
  +12 6 x u16 buttons: attack, magic, run, interact, item use, inventory
  +24 8 x u16 analog: X,Y,LS DZ,RS DZ,curve,invert,accel,decel
  +40 u8 FOV degrees
  +41 23 zero bytes (reserved; strict v1 validation)
No extra allocation, no new card file, no changes to outer/inner checksum code.
On load, absent/unknown/invalid record resets ALL Enhanced settings to defaults.
Old custom button assignments without a record are intentionally not migrated.
On save, invalid live profile results in no record, not a partial one.
Vanilla can read the stock fields; Vanilla re-save is expected to erase the record.
The current settings remain per save slot, not global across slots.

Host tests: real analog/FOV C implementations, extracted Input_SetDefaultControls body,
mock input globals, synthetic payload and real G02 (not distributed), independent zlib CRC,
512 bit errors, 18 CRC-valid malformed records, 183 individual analog values, 31 FOV values.
Game.c GNU89 syntax tested with stock headers. EE GCC/link/console tests pending.

Rollback source patch:
  .venv/bin/python tools/install_save_persistence_v1.py clear
  ./build_mod.sh build --extended
Use previous ISO/ELF and card backup for full rollback. An older Enhanced build will not
restore the new record and may interpret the stock bindings as its own mapping.
