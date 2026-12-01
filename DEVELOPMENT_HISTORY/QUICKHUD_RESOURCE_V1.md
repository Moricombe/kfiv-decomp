# QuickHUD binary resource v1

Offline generator: `tools/kf4_quickhud_pack.py`. Input is the compact atlas directory (or ZIP with files at its root): atlas.json, tiles8.bin, clut8.bin. Output is local `menu/quickhud.bin`; do not commit generated game assets.

## Binary contract

All integers little-endian. Header is 64 bytes: magic QHUD followed by fifteen u32 fields, in order: version (1), header size (64), cell size (32), PSM (0x13), CPSM (0), tile count, item model record count, magic model record count, lookup offset (64), CLUT offset (2048), tile offset (4096), tile stride (1024), total file size, CRC32 of all bytes after header, reserved (0).

Lookup records are pairs of u16 (numeric model filename ID, canonical tile slot), sorted by ID within each group. Item records (select2/iNNNN.mod, including equipment) precede magic records (select/mNNNN.mod). Missing IDs have no record. These are model filename IDs, not proven gameplay item IDs. Duplicate graphics share a canonical tile slot. Lookup must fit in sector zero; reject overflow. CLUT is unchanged CSM1 PSMCT32 in sector one, with zero padding. Tiles are linear row-major PSMT8 indices, not GS-swizzled VRAM or DMA packets. Pad final odd tile count to a full sector.

Real input: 495 records, 268 tiles, 227 aliases; 278528 bytes. Host tests verify all lookup records, exact tile and CLUT bytes, sector addressing, malformed payload rejection and padding. No game code changed. Native File_Read rounds reads up to sectors; sector buffers and proper file-layer synchronization required. File_Seek only seeks to current cursor, so arbitrary sector access needs separate loader work. CRC is generated offline; runtime full-file CRC policy remains undecided. Native resource loading, GS upload, ISO/UDF deployment and gameplay ID mapping are not yet tested.

Run `python tests/regression/test_quickhud_pack.py [compact-atlas-directory]` directly. Generate with `python tools/kf4_quickhud_pack.py COMPACT_ATLAS OUTPUT/menu/quickhud.bin`. Existing output is not overwritten.
