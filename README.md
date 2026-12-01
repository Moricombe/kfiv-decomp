# King's Field IV — PS2 Enhanced

An experimental enhancement project for the original PlayStation 2 version of King's Field IV, built upon [Voicedrew11's decompilation](https://github.com/Voicedrew11/kfiv-decomp) and inspired by the [HolyLand PC port](https://github.com/Voicedrew11/holyland).

The goal is to bring modern controls, quality-of-life improvements, and new gameplay mechanics to the original PS2 experience through native source-level modifications, while preserving the game's atmosphere, identity, and deliberate combat pacing.

This project targets the original PlayStation 2 hardware rather than being a separate PC port.

## Screenshots

<details>
<summary>Click to view screenshots (8 images)</summary>

<br>

<p align="center">
  <img src="docs/Screenshots/01. New HUD Elements.png" width="49%">
  <img src="docs/Screenshots/02. System - QuickSlots.png" width="49%">
  <img src="docs/Screenshots/03. Settings - FOV.png" width="49%">
  <img src="docs/Screenshots/04. Settings - Controls - Keys.png" width="49%">
  <img src="docs/Screenshots/05. Settings - Controls - Analogs.png" width="49%">
  <img src="docs/Screenshots/06. QuickSlots - Weapons.png" width="49%">
  <img src="docs/Screenshots/07. QuickSlots - Magic.png" width="49%">
  <img src="docs/Screenshots/08. QuickSlots - Items.png" width="49%">
</p>

</details>

## Installation

Download **KF4Enhanced.zip** from [Releases](../../releases) and extract its three files into one folder. You need your own original, unmodified USA DVD image (SLUS-20318). Other regions and translated/modified versions are not supported.

Install [Python 3.10+](https://www.python.org/downloads/), [dumps2iso and mkps2iso](https://github.com/N4gtan/mkps2iso/releases), and [xdelta3](https://github.com/jmacd/xdelta/releases). Place the external executables beside the installer or on PATH. The archive's README.TXT contains full Windows/Linux instructions and gameplay controls. No PS2 toolchain is required.

**Windows (PowerShell, Python 3.13 example):**

```powershell
py -3.13 -m pip install Pillow==12.3.0 pycdlib==1.22.0
py -3.13 KF4E-Install.py "C:\Games\KFIV.iso" --opl
```

**Linux (Ubuntu/Debian example):**

```sh
sudo apt install python3 python3-venv xdelta3
python3 -m venv .venv
.venv/bin/python -m pip install Pillow==12.3.0 pycdlib==1.22.0
.venv/bin/python KF4E-Install.py "/path/to/KFIV.iso" --opl
```

Use `--dvd` instead to retain original DUMMY padding. OPL mode is the default. The output is a new ISO beside the source unless an explicit output filename is supplied. Keep several GB of free disk space and back up your Memory Card. The installer never overwrites the original ISO or an existing output. Run `KF4E-Install.py --help` with your Python interpreter for all options.

The automatic build and resulting image have been tested in PCSX2; full real-hardware and DVD-mode validation remain pending.

## Features

### Controls & Camera

- [x] Full dual-analog controls
- [x] Customizable button mapping with conflict detection
- [x] Adjustable horizontal and vertical camera sensitivity
- [x] Independent radial stick deadzones
- [x] Adjustable camera response curve
- [x] Invert Y axis
- [x] Adjustable movement acceleration and deceleration
- [x] Radial movement and diagonal speed correction
- [x] Adjustable field of view (FOV)
- [x] Native Controls menu using original UI artwork
- [x] Persistent control and camera settings on Memory Card

### Movement & Combat

- [x] Remappable run toggle
- [x] Smooth transitions between walking and running
- [x] Directional 360-degree dash
- [x] Backward dodge from a neutral movement input
- [x] Weight-dependent dash stamina cost
- [x] Weight- and attribute-dependent dodge invulnerability frames
- [x] Dash recovery and stamina management
- [x] Native collision, animation and sound integration
- [ ] Adaptive movement-dependent head bobbing

### Quick Slots & Inventory

- [x] Quick weapon switching — up to 3 weapons
- [x] Quick magic switching — up to 3 spell families
- [x] Quick item switching — up to 8 items
- [x] Dedicated D-pad shortcuts
- [x] Hold-to-reset item selection (15 player updates)
- [x] Native Quick Slots assignment menu
- [x] Slot assignment, replacement, removal and reordering
- [x] Automatic synchronization with manually equipped weapons and magic
- [x] Magic slot compatibility with spell level progression
- [x] Preservation of depleted item assignments
- [x] In-game Quick Slots HUD with original item, magic and weapon artwork
- [x] Independent scale/fade transitions (~300 ms at nominal NTSC update rate)
- [x] Consumable quantities in the original game font
- [x] Persistent Quick Slots assignments and active selections on Memory Card (KF4E v3)

Quick Slots are a quality-of-life feature: assignments add no weight and do not impose tactical capacity limits. Native equipment weight, normal slot counts (3 weapons, 3 spells, 8 items) and switching safety checks remain intact.

### Quality of Life

- [x] Always-enabled Auto-Loot Gold: gold from enemies killed by the player is credited immediately, with the original pickup notice and reward calculation. Chest and map gold retain their original pickup behavior.

## Default Quick Slot Controls

| Input | Action |
|---|---|
| D-pad Left | Cycle assigned magic |
| D-pad Right | Cycle assigned weapons |
| D-pad Down | Cycle assigned items |
| Hold D-pad Down | Return to the first assigned item |
| Square — Main Menu | Open Quick Slots assignment menu |

## Development Tools

- Extended non-matching ELF build system
- Source-level C modifications
- Strict retail function slot preservation — seven previously verified groups (224 functions), plus the new gold.c group
- Strict instruction, symbol and relocation verification
- Incremental compilation with hash-verified object caching
- Reproducible ELF builds
- Frozen retail build baseline
- Extended memory layout and allocation reporting
- Incremental ISO patching with backup support
- KF4.DAT archive unpacking, repacking and explicit member append
- Compact ISO rebuild and locally generated QuickHUD resource packing
- TMX texture export and import
- Incremental resource patching
- Automated regression tests
- ELF and retail slot diagnostic tools

## Development Philosophy

- Preserve the original King's Field IV experience and atmosphere.
- Extend the original game through native source-level modifications.
- Reuse original UI artwork, fonts, textures, animations and sound effects wherever possible.
- Avoid unnecessary changes to original game systems.
- Preserve compatibility with original save data wherever possible.
- Maintain compatibility with real PlayStation 2 hardware.
- Keep memory overhead within the original hardware's limitations.
- Introduce new mechanics without removing the importance of preparation, resource management and equipment choices.

## Roadmap

### Interface & Quality of Life

- [ ] Adaptive head bobbing based on actual movement
- [ ] Further native UI refinements

### Gameplay Rebalancing

- [ ] Review native switching behavior during broader gameplay testing (no added Quick Slots weight or capacity restrictions)
- [ ] Evaluate light, medium and heavy equipment playstyles
- [ ] Evaluate special equipment sets and weight-reducing accessories
- [ ] Review dash stamina cost and recovery duration
- [ ] Review dodge invulnerability scaling
- [ ] Prevent excessive advantages and unintended gameplay exploits
- [ ] Test early-game, mid-game and late-game progression
- [ ] Preserve the original game's challenge and combat pacing

### Technical Development & Release

- [ ] Full gameplay regression testing
- [ ] Extended PCSX2 compatibility testing
- [ ] Real PlayStation 2 hardware validation
- [ ] Runtime memory usage and stability testing
- [ ] Broader save compatibility and migration testing on target hardware
- [ ] Performance optimization where necessary
- [ ] Validate a complete fresh-install and build procedure
- [ ] First public experimental release

## Compatibility

| Platform | Status |
|---|---|
| NTSC-U / SLUS-20318 | Target version |
| PCSX2 | Development and testing |
| Real PlayStation 2 hardware | Intended target; full validation pending |
| Other regional versions | Not currently supported |

## Project Status

**Work in progress — experimental development.**

The core controls, movement/dash, Quick Slots assignment and switching, animated HUD, native quantity font, optimized RAM/DMA path, KF4E v3 save persistence and always-enabled Auto-Loot Gold are implemented and have been reported working in-game on the development setup. Quick Slots development is complete; further optimization is not planned unless a specific issue warrants it.

The last measured strict build before Auto-Loot Gold preserved 224/224 retail functions, used the unchanged `MEM_END` of `0x01E80000`, and left 74.08 KiB before that ceiling. Auto-Loot Gold has passed user gameplay testing; its final EE slot count, ELF hash and memory report have not yet been recorded here. This headroom is not a measurement of free runtime heap.

Next: small quality-of-life improvements, wider regression and hardware validation, and release preparation. See [current technical status](docs/ENHANCED_STATUS.md).

Implemented features are subject to further changes based on gameplay testing.

No original game assets or precompiled game executables are distributed.

## Documentation

- [Build and Frozen Baseline](docs/BUILD.md)
- [ISO deployment and recovery](docs/DEPLOYMENT.md)
- [Resource tools](docs/RESOURCE_TOOLS.md)
- [Regression testing](docs/TESTING.md)
- [Current technical status and save compatibility](docs/ENHANCED_STATUS.md)
- [Compact ISO rebuild](docs/ISO_REBUILD.md)
- [Development history](DEVELOPMENT_HISTORY.md) and [new development notes](DEVELOPMENT_HISTORY/README.md)
- [Original decompilation documentation](docs/UPSTREAM.md)
- [Upstream roadmap](docs/ROADMAP.md), [game data](docs/GAME_DATA.md), [function index](docs/FUNCTION_INDEX.md), [retail bugs](docs/RETAIL_BUGS.md)

## Credits

- **Voicedrew11** — original [KFIV decompilation](https://github.com/Voicedrew11/kfiv-decomp), [HolyLand PC port](https://github.com/Voicedrew11/holyland), and quality-of-life inspiration.
- **TheStolenBattenberg** — [ToolsForKFIV](https://github.com/TheStolenBattenberg/ToolsForKFIV).

---

*Modern controls. Meaningful choices. The original King's Field IV experience.*

## Matching decompilation reference

<details>
<summary>Imported matching progress (not Enhanced build progress)</summary>

<!-- progress:start -->
| | code | linked | functions | named | units linked |
| --- | ---: | ---: | ---: | ---: | ---: |
| overall | 99.58% | 99.58% | 3837 / 3839 | 3838 / 3839 | 411 / 456 |
| game | 99.53% | 99.53% | 2990 / 2991 | 2991 / 2991 | 207 / 250 |
| sce | 100.00% | 100.00% | 847 / 848 | 847 / 848 | 204 / 206 |

| game readability | | |
| --- | ---: | ---: |
| structs recovered | 97.34% | 586 of 602 |
| struct fields named | 99.40% | 3138 of 3157 |
| padding fields | 618 | unused by game code |
| field uses named | 99.99% | 59710 of 59717 |
| globals named | 94.28% | 1385 of 1469 |
| bit operations named | 99.94% | 3282 of 3284 |
| function-pointer casts | 117 | left |
| `// match:` comments | 803 | left |
| gotos | 14 | left |
| multi-line comments | 1798 | left |
| unkXX names in comments | 1 | left |
| raw `case N:` labels | 141 | left |
| raw state/mode values | 0 | left |
| plain pointer casts | 601 | left |
| placeholder parameters | 0 | left |
| raw float constants | 21 | left |
| local declarations | 3 | left |
|   of them in a header | 2 | left |
<!-- progress:end -->

</details>
