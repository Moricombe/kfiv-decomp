# Enhanced technical status

Snapshot: 2026-12-01. Target: NTSC-U, SLUS_203.18. This is a development status record, not a public release or a real-console certification.

## Feature baseline

| Feature | Status |
|---|---|
| Dual analog, mapping, camera, FOV, movement and dash | Implemented |
| Quick Slots: 8 items, 3 weapons, 3 magic families | Gameplay verified |
| Native assignment menu, manual equipment synchronization | Gameplay verified |
| QuickHUD, native quantities, animation, 15-update hold reset | Gameplay verified |
| RAM/DMA optimization v1 | Host and EE tests passed; gameplay verified |
| KF4E v3 persistence and migration | Host and EE tests passed; user confirmed gameplay save/load |
| Always-enabled Auto-Loot Gold | Host tests reported passed; user confirmed gameplay |

Tactical Capacity and Progressive Item Slot Weight were intentionally removed. Native equipment weight and switching safety gates remain. No further HUD optimization is planned without a specific problem. Minor stalls during native weapon and magic loading were observed; normal item cycling was reported stall-free. The HUD does not issue extra disc reads during ordinary cached cycling.

## Recorded build metrics

These are measured local EE builds reported by the developer, not newly executed builds. The most recent recorded metrics precede Auto-Loot Gold.

| Baseline | Retail slots | .mod_bss (bytes) | .mod_text (bytes) | .mod_data (bytes) | Remaining before MEM_END (bytes) |
|---|---:|---:|---:|---:|---:|
| Native Font + Retail Recovery v2 | 224/224 | 41,718 | 40,372 | 8,924 | 69,472 |
| DMA/RAM v1 | 224/224 | 33,510 | 40,620 | 8,924 | 77,424 |
| Persistence v3 | 224/224 | 33,510 | 42,188 | 8,924 | 75,856 |

Persistence v3 ELF SHA-256: `c64a83ca9b4884e070cf9340bd5a86f026303b36e89b13856c60847d3c996a6d`.

Retail heap start: `0x01E57C70`; Persistence v3 heap start: `0x01E6D7B0`; MEM_END: `0x01E80000`. Remaining address budget: 74.08 KiB (not measured free runtime heap). Auto-Loot Gold adds `src/game/item/gold.c` to the strict slot groups. Its final ELF SHA-256, actual verified slot count and memory report must be captured from the next successful build; do not infer them from the older metrics. Strict verification and the frozen baseline must remain intact.

## HUD implementation

The locally generated QHUD resource is 278,528 bytes (495 IDs, 268 unique tiles). The native loader caches at most 24 canonical 32×32 PSMT8 tiles, including transition layers. It borrows native GS VRAM and fully restores the original HUD texture and state. Short uploads transfer 8, 16 or 24 KiB of indexed image data; the full restore is retained. The native font uses ten original PSMT4 digit glyphs. No permanent additional VRAM allocation is made. Full QHUD CRC is not checked by the partial reader. Asset/packet failure is isolated to the HUD (font failure hides only the quantity).

## Save compatibility

The existing 64-byte KF4E record at decoded image offset `0x14304` remains the same size. Version 3 uses its former 20-byte reserved tail for ring counts, zero-based active indices and 14 IDs. Native Memory Card format and checksums remain unchanged. The native equipped weapon/magic is authoritative on reconciliation; depleted item assignments survive.

| Input save | Enhanced settings | Explicit Quick Slots assignments |
|---|---|---|
| Retail | Defaults | Empty |
| KF4E v1 or v2 | Migrated | Empty |
| KF4E v3 | Restored | Restored |
| Invalid/unsupported extension | Defaults | Empty |

Older Enhanced executables do not recognize v3 and reset Enhanced settings; a retail re-save is expected to erase the extension. Keep pre-v3 card backups. The extension stores no texture, DMA, pointer or animation state.

## Auto-Loot Gold

Always enabled, without a settings toggle. The HolyLand-inspired hook preserves the original reward calculation and caller RNG calls, credits player-attributed enemy rewards up to 999999, displays the native pickup notice, and bypasses the gold object for that path. Other enemy deaths and chest/map gold retain original behavior. No new save fields or persistent state.

## Remaining work

Small QoL additions, broad gameplay regression, real PS2 hardware validation, runtime heap stability, fresh-install workflow validation and release preparation. No original game assets, generated DAT/ISO, memory cards or ELF files are distributed. See [build](BUILD.md), [testing](TESTING.md), [deployment](DEPLOYMENT.md), [resource tools](RESOURCE_TOOLS.md) and [development history](../DEVELOPMENT_HISTORY.md).
