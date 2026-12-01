# QuickHUD Native Font v1

Replace the temporary seven-segment item count with the original half-width
numeral glyphs. `Message_Init` already loads root `font.tmr` into the native
menu heap; no new archive resource, disc read, embedded font asset, ISO rebuild,
or change to quickhud.bin is required.

The SLUS-203.18 font texture table has a 512x512 PSMT4 image and two PSMCT32
16-entry palettes. The half-width codes 0x810..0x819 in Message_Format resolve
to the ten adjacent 10x20 cells beginning at (160,460), with the second palette
(CBP 0x3FE1). A valid font layout is required; on mismatch the quantity alone
is hidden. Copy these indexed cells and the second CLUT exactly, without
requantization or nibble swapping, into a 128x32 PSMT4 transfer. Pad unused
texels with index 15. Use the existing validated HUD DMA template to create
this transfer; no original asset bytes are committed.

Draw 1–3 centered 8x16 digit sprites at y=365, above the active item. Queue the
font upload only when a positive quantity is displayed, after all icon draws,
using the same borrowed TBP 0x3640 / CBP 0x3ED4, TBW 2, TW 7, TH 5, CLD 1.
Flush textures, draw with original neutral modulation and alpha, then restore
the entire original HUD texture and CLUT through the existing path. No new
permanent VRAM allocation. The immutable session-local font DMA table takes
2400 bytes before alignment, and each count display adds a 2352-byte referenced
DMA body (2112 bytes image and palette payload). The previous semisegment
renderer is removed. No gameplay or animation timing changes.

Requires QuickHUD Animation v1 and Retail Recovery v1. Synthetic and real
resource host tests verify the native font packet, exact glyph index and CLUT
copy, all quantities 1..255, omission at zero, malformed font isolation, and
upload/draw/restore ordering. EE compilation, actual GS blending/CLUT behavior,
and font appearance still require the local build and in-game validation.
