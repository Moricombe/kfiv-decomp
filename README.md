# King's Field IV — PS2 Enhanced

An experimental enhancement project for the original PlayStation 2 version of King's Field IV, built upon [Voicedrew11's decompilation](https://github.com/Voicedrew11/kfiv-decomp) and inspired by the [HolyLand PC port](https://github.com/Voicedrew11/holyland).

The goal is to bring modern controls, quality-of-life improvements, and new gameplay mechanics to the original PS2 experience through native source-level modifications, while preserving the game's atmosphere, identity, and deliberate combat pacing.

This project targets the original PlayStation 2 hardware rather than being a separate PC port.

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
- [x] Quick magic switching — up to 3 spells
- [x] Quick item switching — up to 8 items
- [x] Dedicated D-pad shortcuts
- [x] Hold-to-reset item selection
- [x] Native Quick Slots assignment menu
- [x] Slot assignment, replacement, removal and reordering
- [x] Automatic synchronization with manually equipped weapons and magic
- [x] Magic slot compatibility with spell level progression
- [x] Preservation of depleted item assignments
- [ ] In-game Quick Slots HUD
- [ ] Persistent Quick Slots assignments on Memory Card

### Tactical Capacity & Equipment Weight

Implemented — currently undergoing gameplay testing and balancing.

- [x] Dynamic weapon and magic slot capacity
- [x] Equipment weight-dependent slot restrictions
- [x] Physical and Magical attribute-based capacity bonuses
- [x] Progressive Item Slot Weight based on character level
- [x] Integration with the original equipment weight system
- [x] Integration with dash stamina cost and dodge invulnerability
- [x] Preservation of weight-locked slot assignments
- [x] Automatic capacity restoration when equipment weight decreases
- [x] Real-time weight and capacity preview in the Quick Slots menu
- [ ] Comprehensive gameplay rebalancing

The system is designed to introduce meaningful trade-offs between armor protection, mobility, combat flexibility, and access to consumables.

Heavy equipment provides protection at the cost of tactical flexibility, while lighter equipment encourages a more mobile and adaptable playstyle.

These trade-offs are intended to remain relevant throughout the entire game, including high-level characters.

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
- Retail function slot preservation — 224/224 supported functions
- Strict instruction, symbol and relocation verification
- Incremental compilation with hash-verified object caching
- Reproducible ELF builds
- Frozen retail build baseline
- Extended memory layout and allocation reporting
- Incremental ISO patching with backup support
- KF4.DAT archive unpacking and repacking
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

- [ ] Native in-game Quick Slots HUD
- [ ] Quick Slots selection and availability indicators
- [ ] Consumable quantity indicators
- [ ] Weight-locked slot indicators
- [ ] Persistent Quick Slots assignments
- [ ] Memory Card save extension and migration support
- [ ] Adaptive head bobbing based on actual movement
- [ ] Further native UI refinements

### Gameplay Rebalancing

- [ ] Rebalance quick weapon, magic and item switching
- [ ] Fine-tune Tactical Capacity thresholds
- [ ] Fine-tune Progressive Item Slot Weight scaling
- [ ] Balance Physical and Magical attribute bonuses
- [ ] Evaluate light, medium and heavy equipment playstyles
- [ ] Evaluate special equipment sets and weight-reducing accessories
- [ ] Review dash stamina cost and recovery duration
- [ ] Review dodge invulnerability scaling
- [ ] Balance the interaction between equipment weight, mobility and Quick Slots
- [ ] Prevent excessive advantages and unintended gameplay exploits
- [ ] Test early-game, mid-game and late-game progression
- [ ] Preserve the original game's challenge and combat pacing

### Technical Development & Release

- [ ] Full gameplay regression testing
- [ ] Extended PCSX2 compatibility testing
- [ ] Real PlayStation 2 hardware validation
- [ ] Runtime memory usage and stability testing
- [ ] Save compatibility and migration testing
- [ ] Performance optimization where necessary
- [ ] Installation and build documentation
- [ ] First public experimental release

## Compatibility

| Platform | Status |
|---|---|
| NTSC-U / SLUS-20318 | Target version |
| PCSX2 | Development and testing |
| Real PlayStation 2 hardware | Supported target, ongoing validation |
| Other regional versions | Not currently supported |

## Project Status

**Work in progress — experimental development.**

The core control enhancements, movement mechanics, Quick Slots system, and initial tactical weight mechanics have been implemented.

Development is currently focused on completing the in-game HUD, save persistence, gameplay balancing, and hardware compatibility testing.

Implemented features are subject to further changes based on gameplay testing.

No original game assets or precompiled game executables are distributed.

## Documentation

- [Build and Frozen Baseline](docs/BUILD.md)
- [ISO deployment and recovery](docs/DEPLOYMENT.md)
- [Resource tools](docs/RESOURCE_TOOLS.md)
- [Regression testing](docs/TESTING.md)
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
