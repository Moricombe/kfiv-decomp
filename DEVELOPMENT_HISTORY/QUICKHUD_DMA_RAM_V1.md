# QuickHUD DMA / RAM v1

## Baseline and constraints

QuickHUD after Retail Recovery v2; user confirmed native digits and normal gameplay. Preserve the retail call wrappers, animation, coordinates, font, resource container v1, and strict address audit. MEM_END remains unchanged. No DAT or ISO rebuild is required.

## Bounded cache and variable transfer

The desired set contains at most 14 assigned icons, 3 active icons, 3 animation-current and 3 animation-old icons (23 before deduplication). Reduce the 32-cell cache to 24 cells, arranged as three rows of eight 32x32 PSMT8 tiles. Keep the existing 256-pixel stride, TEX0 dimensions (256x128), TBP 0x3640, CBP 0x3ED4, CLUT, and UVs. The transfer rectangle height is 32, 64 or 96 according to the number of cached tiles. Zero cached tiles use a valid minimum-height packet but no HUD draw is queued unless an animation layer is drawable.

On rebuilding the cache, after Packet_WaitForSend, relocate the validated CLUT transfer to immediately follow the image payload and update the DMA QWC, VIF DIRECT immediate, TRXREG height and GIF IMAGE NLOOP. The original CLUT packet and bytes remain at the fixed maximum tail as the source for short packets. Neither the draw path nor an unchanged cached set modifies DMA data. Cached surplus tiles are retained until a cache miss, as before; removal alone does not force a reload or a smaller packet.

The full native 256x128 HUD restore, digit transfer, TEXFLUSH, FLUSHA, register restoration and GS ordering are unchanged. No claim is made that the untransferred rows are free VRAM. No new GS allocations or disc reads on ordinary cached selection changes.

## Memory and bandwidth

- DMA atlas array: 34,080 -> 25,888 bytes (8,192 bytes saved).
- Canonical ID array: 64 -> 48 bytes (16 bytes saved); same reduction in local wanted array.
- Static array total savings: 8,208 bytes, before EE alignment/linker/code-size effects.
- PSMT8 image payload: 32 KiB -> 8/16/24 KiB; shared CLUT stays 1 KiB.
- With full native restore and digit upload, additional pixel/palette traffic: 68, 44/52/60 KiB (rounded, excludes packet control words; exact totals 69,696 -> 45,120/53,312/61,504 bytes).
- Savings per visible HUD draw: 24/16/8 KiB. No measured FPS claim.

## Verification

Host harness checks actual queued DMA header, VIF DIRECT length, TRXREG, GIF IMAGE count, untouched native command words, CLUT placement and byte identity of all cached tiles. Tests cover every occupancy from 0 to 24, alternating packet heights, full 14 assignments, 20 distinct tiles including transition layers, real cache shrink to three tiles, all prior animation/font/draw and busy-file regressions. Run:

```
.venv/bin/python tests/regression/test_quick_hud_probe.py --gage /mnt/f/KF4/unpacked/gage.tx2 --qhud /mnt/f/KF4/quickhud_overlay/menu/quickhud.bin --font /mnt/f/KF4/unpacked/font.tmr
```

Host tests are not a GS emulator. EE compilation, 224/224 retail slots, memory report and PCSX2/PS2 runtime verification remain required. Do not remove the native restore or synchronization without separate validation.
