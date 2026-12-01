# QuickHUD dynamic mini-atlas v1

Replaces the three fixed diagnostic images with actual active magic, item and weapon sprites, in that order. Keeps the tested 256x128 PSMT8 native DMA template, CLUT, GS borrow/restore region and corrected 32x40 display size. No new resource format, DAT, ISO, save or balancing changes. The existing session reset clears HUD cache metadata, and the normal game loop calls the cache update before drawing a frame.

## ID resolution and cache

- Item and weapon IDs map through `item_level_defs[id].file_number`, as in the retail select2 menu loader. The empty hand is hidden.
- Magic maps through the actual equipped spell ID (1..90); assigned families are resolved to their available spell levels through the Quick Slots API. Empty or unavailable active item slots are hidden.
- The QHUD v1 lookup table has separate sorted item and magic ID ranges. Binary search resolves canonical tiles. The cache uses a sorted, deduplicated set of all assigned tiles (up to 8 items, 3 magic and 3 weapons) plus current active tiles. Reordering or cycling an unchanged canonical set does not read from DVD.
- On a changed set, reads only the needed sectors, each containing two tiles, and scatters them into the 32-cell mini-atlas. Rebuilds the whole selected set on change; incremental tile reuse and transition retention are left for a later step.
- Reads only with both native file descriptors idle and no file lock/pending read. Updates `cur` and `remain` on the exclusively owned synchronous descriptor, using checked sector indices within QHUD, then uses original `File_Read` and `File_Close`. No changes to the retail file layer. Busy file layer defers the update, cached matching icons remain visible, and uncached active icons are hidden. Missing/invalid resource or short read disables HUD for that session.
- Waits for the previous GS send before changing the DMA-referenced table, only in the normal game-loop update before queuing the next HUD draw. No reads or payload changes inside the draw hook. Uses existing game packet submission ordering. On change, synchronous disc access may cause a short pause; ordinary cycling does not issue disc reads. Full CRC32 still not checked in the partial reader.

## Verification

Host regression uses synthetic QHUD/packet fixtures and optional real `gage.tx2` and `quickhud.bin`. It exercises actual C ID mapping, sector seeking/scatter, shared canonical IDs, all 14 assignments, repeated item/weapon/magic cycles, reorder without reload, busy-drive deferral, missing/corrupt resource and queue ordering. Mocked file/GS APIs cannot prove EE layout, real optical-drive timing or GS synchronization; check 224 retail slots, strict address audit, MEM_END and gameplay in PCSX2/PS2. Animation and persistence are not included.
