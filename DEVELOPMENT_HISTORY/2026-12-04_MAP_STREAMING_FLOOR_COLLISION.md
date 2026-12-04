# Fix map streaming floor collision tie-breaking

Date: 2026-12-04. Base: supplied `kfiv-decomp-enhanced-ps2-no-screenshots.zip` snapshot of `enhanced-ps2`; exact Git revision unavailable.

## Regression and evidence

At the Refinery / Storage Room / Commons / Central Tower junction, the Enhanced player encounters missing geometry instead of the Central Tower passage. Diagnostic snapshots reported current map 105 with neighbouring map 104 pending or 016 active, rather than map 100. Retail had map 100 active. The original snapshots were not taken at identical player positions.

Rechecked the EE RAM word at VA `0x001BE42C` in all three supplied PCSX2 snapshots (decompressed EE memory, verified ZIP CRC):

| Snapshot | Word |
|---|---|
| Enhanced C2965E3F.01 | `0x46150034` (`c.lt.s $f0,$f21`) |
| Enhanced C2965E3F.06 | `0x46150034` |
| Retail 36E02E91.05 | `0x46150036` (`c.le.s $f0,$f21`) |

The supplied compact Enhanced ELF also contains `0x46150034` at this VA. The user confirmed that restoring `0x46150036` with `patch=1,EE,001BE42C,word,46150036` in PCSX2 restores the passage, and disabling the patch reproduces the failure. This is a user-performed runtime A/B test of the instruction, not of a newly built ELF.

## Source correction

Use `<=` in the map floor selection loop of `Player_CollideWithMap` (`src/game/player/player_collision.c`). Equal-height later candidates must be allowed to replace earlier ones, including their map record index, visibility group and floor material. `MapLoad_Update` reads the selected record's neighbour request and activation fields. A strict comparison can suppress the streaming trigger when an earlier floor hit has the same height.

No change to Dash, movement speed, other collision comparisons, map data, saves, loader, address audit, memory ceiling or release manifest. The exact historical origin of the incorrect comparison is not established.

## Validation and release gate

Source diff checked; instruction evidence independently rechecked. Strict EE build and final ELF instruction verification passed. Rebuilt-game runtime validation passed in PCSX2. Preserve Frozen Baseline. Build according to `docs/BUILD.md`; verify the resulting ELF word at `0x001BE42C` is `0x46150036`, and verify unchanged function addresses/layout. Test the original failing route with cheats disabled, in both directions and with normal movement and Dash. Check other map transitions and floor selection. Do not publish a new release until the build, runtime checks and regenerated compact ELF/XDelta/manifest pass. A wider retail binary equivalence audit remains a separate task.


## Retail provenance clarification

The verified retail baserom SHA-256 is:

`3f826468322ada9fda0db8529213e97801a1c71b4e801078bdb7a0b58dab7c18`

It contains `0x46150034` at VA `0x001BE42C`.
The working retail runtime snapshot contains `0x46150036`.
The origin of this discrepancy remains unresolved.

The fix is experimentally validated, but its classification as
an Enhanced-specific regression is not established.

## Final strict build results

- Added `player_collision.c` to retail slot units in `tools/modbuild.py`.
- 247 functions verified across nine retail slot groups.
- All eight player collision functions passed slot verification.
- No collision code relocated into `.mod_text`.
- Final instruction at VA `0x001BE42C`: `0x46150036` (PASS).
- ELF size: 3,715,876 bytes.
- `.mod_text`: 42,340 bytes.
- `.mod_data`: 8,924 bytes.
- `.mod_bss`: 33,510 bytes.
- Heap start: `0x01E6D850`.
- Remaining address budget: 75,696 bytes (73.92 KiB).
- No additional memory footprint versus v0.1.0.
- Frozen Baseline unchanged.

Build SHA-256:

`57ab885e197168df0c76588e2074e3dd159884a51fc4e4ca3274f57556ab3a7f`

The rebuilt ELF was tested in PCSX2 with PNACH disabled. The Central Tower passage loaded correctly.
