# QuickHUD native resource loader and VRAM probe v1

Diagnostic stage only, for SLUS-203.18. The existing ISO builder and fixed 8 MiB ELF slot are unchanged. The game loop calls the probe once at session reset and immediately after the native HUD draw. All new state, constants and implementation are in `src/mod/quick_hud_probe.c`. The mod does not change item/weapon/magic selection, capacity, weight, saves or gameplay. It is not the final Quick Slots HUD.

## Resource and packet

The probe uses `File_Open("menu/quickhud.bin", 0, 1)` only with both file slots inactive and without pending reads or a file-layer lock. It reads a complete sector at a time into a 64-byte-aligned buffer. Header magic/version/layout, actual file length, record count, per-group sorted IDs and slot bounds are checked before copying. The first 18 sectors contain the lookup sector, palette sector and 32 tiles. No full resource CRC32 is performed because this probe deliberately does not read the entire master resource. No arbitrary seek or runtime MOD decoding is added.

The native `gage.tx2` table has six entries and size 110192 bytes. Its fourth DMA chunk (index 3) is 0x8500 bytes. The probe verifies all non-payload packet words and copies the chunk into its own immutable table, replacing only the 32768-byte image at chunk offset 0x90 and the 1024-byte CLUT at offset 0x8100. The host test independently checks exact scatter placement of all 32 tile-major images into a 256x128 linear upload, and compares every palette byte. This uses the existing game's DMA packet format rather than a new packet generator. No original texture pixels are embedded in source.

## VRAM borrow/restore hypothesis

TBP 0x3640, TBW 4, PSMT8, TW 8, TH 7; CBP 0x3ED4, PSMCT32, CSM1. Same footprint as retail HUD chunk 3. While native HUD is visible and enabled, and the game is not paused, queue the probe table (native FLUSHA), TEXFLUSH, three fixed test tiles (1, 7, 13) with normal alpha blending, then queue original chunk 3 (native FLUSHA), TEXFLUSH and restore the last native HUD texture registers and blend. CLD=1 forces the test palette and the last native HUD palette to load, preserving CLD compare registers during that forced load. The final restoration also writes the native TEX0 and TEX1. The packet order is tested on host; correct GS execution, CLUT caching and complete later render-state compatibility remain to be demonstrated on PCSX2/PS2. No permanent extra GS allocation is intended. Approximately 66 KiB additional texture/palette payload per drawn frame, plus commands.

The immutable probe table, aligned sector buffer and ready flag consume 36132 bytes of static data before alignment and code. `MEM_END` unchanged; verify actual heap displacement and retail slot sizes with the strict EE build. No writes to the original HUD RAM. No I/O during drawing. A missing/invalid resource or unsupported native packet disables the diagnostic for that session. Native disc-read retry behavior is unchanged.

## Verification

`python tests/regression/test_quick_hud_probe.py` runs actual C against mocked file and GS queue APIs using synthetic fixtures. Optional `--gage /path/gage.tx2 --qhud /path/quickhud.bin` repeats with real local resources. Both passed during development, including exact packet validation, lock/active/pending gates, corrupt header/lookup/short read rejection, immutable table reuse, all 32 tiles and CLUT, HUD visibility/pause gates and draw/restore queue ordering. This is not a hardware test. EE compilation/link, 224 retail slots, strict address audit, PCSX2/PS2 behavior and performance are pending. To disable the experiment, revert the two game-loop call sites or revert this isolated patch. Do not disable strict build checks.
