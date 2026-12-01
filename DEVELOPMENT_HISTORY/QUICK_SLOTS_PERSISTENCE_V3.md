# Quick Slots Persistence / KF4E v3

## Scope

Save the ordered Quick Slots rings and their active selections per native save slot. The existing KF4E record stays at decoded save image offset `0x14304`, size 64 bytes. No new Memory Card file, card I/O, heap allocation, static data buffer, DAT/ISO resource or change to retail save code. The existing stock writer, inner checksums, and outer checked Memory Card format are unchanged.

## Record format (little endian)

| Offset | Size | Meaning |
|---|---:|---|
| `+0` | 4 | `KF4E` signature |
| `+4` | 2 | Version 3 |
| `+6` | 2 | Size 64 |
| `+8` | 4 | IEEE CRC32 of all 64 bytes, treating the CRC field as zero |
| `+12` | 12 | Six legacy button bindings |
| `+24` | 16 | Eight analog settings |
| `+40` | 1 | FOV |
| `+41` | 1 | Reserved, zero |
| `+42` | 2 | Run binding |
| `+44` | 3 | Ring counts: items, weapons, magic |
| `+47` | 3 | Zero-based active indices in the same order (zero for empty rings) |
| `+50` | 8 | Absolute item IDs |
| `+58` | 3 | Absolute weapon IDs (150 is native empty hand) |
| `+61` | 3 | Magic families 1..30 (not the current spell level) |

Only populated entries are written; unused entries are zero. Reject duplicate IDs, out-of-range counts/indices, wrong category IDs, nonzero unused entries, unsupported version, invalid settings or CRC. Invalid or absent records reset Enhanced settings and rings; ordinary native save fields remain untouched. As in v2, an invalid live profile produces no extension rather than a partial record.

## Load and save semantics

`Game_ReadSaveImage` calls the extension reader before restoring inventory, spell levels, and native equipped weapon/magic. Deserialization therefore validates the record structurally without consulting the prior session's inventory. The existing runtime availability gates still control using or equipping objects. Exhausted items and temporarily unavailable assignments remain in their rings. Spell families resolve to the restored game's current levels. Native equipment is the authority for equipped weapon/magic; the writer reconciles its snapshot without changing the live rings or triggering equipment loads. On loading, the existing synchronization reconciles rings against restored native equipment. Empty rings retain the existing implicit equipped-weapon/magic fallback.

The native session reset already clears the QuickHUD cache, then applies the save. HUD contents are rebuilt automatically from restored IDs. No animation, texture, pending gesture, pointer or DMA state is persisted.

## Compatibility

- Retail saves: Enhanced defaults and empty explicit rings.
- v1/v2: read existing profiles (including v1 Run migration); empty explicit rings.
- v3: restore settings and ordered rings.
- Older Enhanced executables do not recognize v3 and reset Enhanced settings. Retail fields remain in the native format. A retail re-save is expected to erase the extension. Keep pre-v3 card backups for rollback.

## Host validation

`tests/regression/test_save_persistence_v3.py` replaces the v2 regression entry. It compiles actual v3 code, the original v1 reader/writer from the historical patch, and an exact snapshot of the pre-v3 `save_settings.c` under `tests/fixtures/save_persistence_v2/`.

Passed: 2,772 v1 migrations, 2,310 v2 migrations and v3 control-profile roundtrips, 1,813 ring count/active-index combinations, full 14-slot assignment/reorder/save/load using the real API, exhausted/reacquired items, manual equip snapshot reconciliation, magic-level resolution, cross-save isolation, 2,048 one-bit corruptions across empty v1/v2/v3 and populated v3 records, CRC-valid malformed records, 641 inner and 86 outer checksums. Existing Quick Items, Quick Slots UI, QoL weight, and QuickHUD tests also passed, including original HUD resources. These are host tests with mock game state and synthetic checked card files; EE build and real card save/load are pending.

## Local verification

Use a separate copy of the memory card. Save with all rings populated and nonzero active selections, restart the emulator (not a savestate), and load the native save. Verify settings, assignments, order, active selection, and HUD. Test loading a different save, a pre-v3 save, and New Game; check no assignments leak. Save and reload a depleted item and verify it remains assigned. Test `--inspect` on extracted `BASLUS-20318Gxx` files (not the whole card image). No ISO rebuild is needed; update ELF with the existing slot tool.
