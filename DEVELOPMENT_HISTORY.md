# Development History — King’s Field IV: PS2 Enhanced

Historical record initially consolidated from the 44 root-level development notes in the repository audit at `d86efb42c58736a7c5947c2df5d442b9f980d7c7` (`enhanced-ps2`). Entries are arranged by development dependency, not asserted exact release dates. The original notes are preserved in the collapsed archives below; later notes retain their original intermediate validation status. Historical commands, version requirements and test results are not current installation instructions.

New development notes belong in [`DEVELOPMENT_HISTORY/`](DEVELOPMENT_HISTORY/). At the next cleanup, append new milestones and archive their source notes here without rewriting earlier history.

## Consolidated milestones

### 1. Native ModBuild and frozen baseline

**Modbuild** — Native source-level modification pipeline. Freeze a matching USA SLUS-20318 build (ROM SHA-1 `87615665d1a4a88e57942126a03ab7ad03cd42c6`); reuse unchanged retail objects. Fixed mode preserves section sizes and symbol addresses; extended mode adds separately linked code/data/BSS, with `-G0` for mod units and strict relocation/layout/address checks. Initial ceiling `0x01E70000`. Never reinitialize an existing frozen baseline or run matching build on modified sources. Early probe validated the build concept; target compilation was initially pending. ([original note](#note-01)).

### 2. Analog input and button mapping

**Analog V1** — HolyLand-inspired twin-stick input: LS movement/strafe, RS camera, 15% radial deadzones, linear movement and Q15 camera curve 1.35. Preserved original movement limits, collision and ladder guards. Host math tests covered all 65,536 stick pairs. Preserve HolyLand license. ([original note](#note-02)).

**Input Isolation V1** — Separated physical held/pressed buttons from virtual movement bits without modifying PadReport or pad_state. No synthetic pressed events from sticks; intermediate digital-mode limitations were intentional. ([original note](#note-03)).

**Deploy And Mapping** — Introduced fixed 8 MiB ELF ISO slot, changed-sector writes (2048-byte sectors), ISO9660/UDF extent agreement, backup, fsync and readback. Mapping core separated logical actions from physical buttons; original menu initially not adapted. ([original note](#note-04)).

**Keyconfig V2** — Native editor for six actions, eleven allowed buttons, START and D-pad reserved. Staged Apply/Cancel/Reset, automatic assignment swaps in this revision, original save fields. Memory ceiling raised to `0x01E80000`. ([original note](#note-05)).

**Keyconfig Audit Fix** — Narrow data exceptions recorded in address-audit.txt; three unaligned entries had unverified data type. Other checks retained. ([original note](#note-06)).

**Keyconfig V3** — Replaced auto-swaps with staged duplicates, red conflict indicators and refusal sound; Apply only on a valid layout. ([original note](#note-07)).

**Analog Settings V1** — Buttons/Analog tabs; sensitivity x0.50–5.00 (default 2), deadzones 0–30% (default 15%), curve 0.50–3.00 (default 1.35), invert Y. Initially RAM-only; 51 Q15 tables with 257 samples each. ([original note](#note-08)).

### 3. Native UI and resource tools

**Controls Ui V1** — Introduced native Controls styling, stock menu parts and sliders, conflict indicators and fallbacks; initial artwork identification was provisional. ([original note](#note-09)).

**Controls Ui V2** — Refined layout using PCSX2 screenshots: original Settings geometry, native-style cursor/prompts, corrected pointer casts, preserved input logic. ([original note](#note-10)).

**Native Menu Probe** — Read-only DAT/menu inspection produces metadata and local previews. Do not publish extracted previews or game assets. ([original note](#note-11)).

**Kf4 Dat Pack** — Template-based DAT repacking preserves original unknown fields and padding. Overlay supports same-block-count replacements by default (0x8000-byte blocks); explicit relayout for supported contiguous archives. No ISO modification. ([original note](#note-12)).

**Controls Ui V3** — Exact native sprite indices and locally generated title from retail TMX. Indexed PNG roundtrip preserves palette/indices; ISO resource patching requires same-size members, matching TOC and ISO/UDF extents. Resource and ELF writes are independent; back up both. No original textures distributed. ([original note](#note-13)).

### 4. Movement and field of view

**Movement V1** — Added radial acceleration/deceleration x0.50–4.00, default x2.00; vector ramp retains retail speed limits and diagonal compensation, brakes to zero before reversal. Original fallback for inactive/blocked movement. ([original note](#note-14)).

**Fov V1** — Native Settings FOV 60–90 degrees, default 64 reproduces retail matrix; scales projection elements [0] and [5], preserves weapon projection and relative mirror scale. ([original note](#note-15)).

**Fov Audit Fix** — Narrow exception for `.sdata` address `0x00446B18`, value `0x00101010` (backdrop_shade_color[0]); retained exact section/address/value/retail-word verification. ([original note](#note-16)).

**Fov Font Fix** — Native MenuDraw_Sprite glyphs replace MenuText_DrawLine, preserving font TEX0 and layout; new test supersedes original FOV test. ([original note](#note-17)).

### 5. Memory optimization and retail function slots

**Mod Memory V1** — Lossless compression of 13,107 Q15 samples: 26,214 bytes to 7,432 bytes of stream/offsets/cache/ID before code and alignment, saving 18,782 bytes of data. Decode on curve selection, cache thereafter; tested bit-identical interpolation. ([original note](#note-18)).

**Retail Slots V1** — Restore original function addresses using `.org` in EE assembly and independent instruction/symbol/relocation verification. Initial menu module had 100 functions; Menu_UpdateOptions overflow resolved by extracting draw loop. ([original note](#note-19)).

**Retail Slots V2** — Generalized slot preservation to six retail units, default in extended mode. Size-only overflow may relocate an entire unit; verifier failures remain fatal. Extracted movement, PadState and camera helpers without intended math changes. ([original note](#note-20)).

**Retail Slots Camera Fix** — GameLoop_SetCameraMatrices exceeded its 832-byte slot by four bytes; extracted four translation assignments into KF4Slots_CameraTranslate. Preserved matrix calculation and call order. ([original note](#note-21)).

### 6. Persistent settings and directional dash

**Save Persistence V1** — Introduced per-save-slot 64-byte KF4E record at decoded payload offset `0x14304`, version 1, CRC32 IEEE. Stock controls remain serialized separately; absent/invalid records reset Enhanced settings. Vanilla re-save expected to erase extension. Host checks used real G02 and synthetic data. ([original note](#note-22)).

**Run Toggle V1** — L3 run toggle; initial 80% radial threshold, retail run multiplier 1.6, reset on new game/load. Dash binding reserved but not active. ([original note](#note-23)).

**Dash Movement V1** — Raised run threshold to 99%; directional dash initially 12 ticks at 2.5x walking speed, neutral input dodges backward. Fixed world direction, original collision path and cancellation guards. Initially free, no cooldown or protection. ([original note](#note-24)).

**Dash Tuning V1** — Dash shortened to seven ticks: six at 3.25x and final at 1.5x. Nominal distance at cap 12 reduced from 360 to 252. Water/underwater guards added. ([original note](#note-25)).

**Dash Sound V1** — Native landing sound `Sound_PlayCommon(0x22)` once on accepted movement; no new state or resource assets. ([original note](#note-26)).

**Dash Resource V1** — Power Gauge cost `1200 + floor(1800*weight/max_weight) - 5*(clamp(power,20,100)-20)` (800–3000). Twelve-tick recovery; passive charging frozen during dash/recovery. Idle bows charge gauge; accepted ranged shot clears it. ([original note](#note-27)).

**Dash Iframes V1** — Protection budget `floor(2 + 2*(1-weight/max_weight) + 2*clamp((power-20)/80,0,1))`, 2–6 ticks. Applies only to accepted current-frame dash through Attack_HitPlayer; direct damage, hazards and status damage unaffected. Attack unit added to retail slot validation. ([original note](#note-28)).

**Controls Persistence V2** — Seven unique remappable actions (defaults R1/R2/L1/L3/Cross/Square/Circle). KF4E v2 stores Run Mode binding at +42; v1 migration chooses first unused button in documented priority order. Runtime dash/run state not serialized. Older loaders reset unknown Enhanced versions. ([original note](#note-29)).

### 7. Quick Slots evolution

**Quick Items V1** — Four physical D-pad item slots, L2 assign/R2 clear, RAM-only, original item use path; depleted assignments retained. Initial prototype superseded by cycling. ([original note](#note-30)).

**Quick Items Input Fix** — Fixed deferred cursor movement on D-pad release, retained interception until release, added Visible Item list support. ([original note](#note-31)).

**Quick Items Cycle V1** — Compact unique list up to eight items; Down tap cycles, hold 30 ticks resets to first, mapped Item use activates selected item. Empty list retains retail shortcut behavior. ([original note](#note-32)).

**Quick Weapon Cycle V1** — Weapon ring up to three including active weapon; manual equip synchronizes active slot. Native loading, DMA guard, gauge reset and shield behavior retained. Initial Left mapping later changed. ([original note](#note-33)).

**Quick Weapon Diag V1** — Temporary QW diagnostics identified veto reasons and guarded ring indices; not a release build. ([original note](#note-34)).

**Quick Weapon Serial V2** — Switched QW diagnostic output to native EE kprintf; PCSX2 only due to hardware timing/blocking concerns. ([original note](#note-35)).

**Quick Weapon Map Fix V1** — Allowed switching during map step 5 (WAIT_FOR_SET_UP) only when file closed, no committed entry and other guards satisfied. ([original note](#note-36)).

**Quick Magic Cycle V1** — Up to three learned magic families, resolves current spell level, resets magic gauge, retains delay/MP and loads native sound bank. Removed QW diagnostics. ([original note](#note-37)).

**Quick Slots Ui V1** — Dedicated assignment screen via Square in main menu: Weapons/Magic/Items tabs, assign/replace/remove/reorder, active slot protected, stock text and bars. Restored Menu_UpdateEquip; old temporary shortcuts initially retained. ([original note](#note-38)).

**Quick Slots Ui V2** — Native sprite-based styling, independent scrolling (6 assigned/9 available visible), Left magic/Right weapon/Down item mapping. Demo weight panel not yet real balance. ([original note](#note-39)).

**Quick Slots Cursor V1** — Soft cursor visual refinement using copied native texture UVs and reduced alpha; no gameplay or resource changes. ([original note](#note-40)).

### 8. Tactical capacity and build stabilization

**Quick Balance V3** — Item slot weight in tenths of pounds `max(8,ceil(clamp(Level,1,99)*1.05))`; each assignment pays regardless of quantity. `C_base=floor((3*Physical_base+80)*2.2046)`, `C_tactical=clamp(C_base,400,550)`. Tactical load uses worst available weapon loadout plus quick-item weight. Weapon thresholds 40/70%, magic 40/85%, base-stat bonus up to 10 percentage points; overload gives 1/1. Active slots retained, locked assignments preserved, UI previews next slot. Slots still RAM-only. ([original note](#note-41)).

**Build Repair V1** — Hash-verified compile cache with source/include/toolchain/environment inputs, object and assembly checksums; cache successful compilation even if later validation fails. Unknown includes fall back conservatively. Slot probe collector records diagnostic artifacts; temporary player relocation is diagnostic only, never release bypass. ([original note](#note-42)).

**Quick Balance Buildfix V1** — Restored original weight calculation in Player_RecomputeStats; extracted final six ailment defense clamps and extra weight to KF4Quick_FinalizeStats without changing balance formulas. ([original note](#note-43)).

**Retail Tail Fix V1** — Real EE probe had a final function shorter by 144 bytes (21,988 vs 22,132 expected). Append `.text` / `.org <retail text size>,0` to assembly, retaining strict verify; no production ELF padding. Target strict build expects 224 functions in seven groups and repeat SHA-256 equality. ([original note](#note-44)).

### 9. Native HUD resource infrastructure and QoL reset

**DAT Packer v2 / QuickHUD resource / compact ISO rebuild** — Explicit member append preserves existing archive entries and payloads; the locally generated QHUD v1 resource has 495 lookup records, 268 unique tiles and 227 aliases (278,528 bytes). Compact mkps2iso rebuild verifies ISO9660/UDF payloads and preserves the padded ELF. The prepared test ISO was subsequently used for successful gameplay tests. ([DAT](#note-45), [QHUD](#note-46), [ISO](#note-47)).

**VRAM probe / Quick Slots QoL / dynamic mini-atlas** — Borrow and restore native HUD VRAM, correct icon dimensions to 32×40, remove Tactical Capacity and Progressive Item Slot Weight while preserving native equipment weight and safety gates. Resolve assigned IDs to canonical graphics and load only required sectors; no extra HUD disc reads on ordinary cached cycling. User confirmed reassignment, manual equipment and map transitions; native weapon/magic loading may still stall. ([probe](#note-48), [QoL](#note-49), [dynamic atlas](#note-50)).

### 10. Animation, native font and optimization

**Animation / retail recovery** — Independent old/new sprite scale and alpha over nine main-loop updates (~300 ms nominal NTSC); magic and weapon raised 15 units; item reset threshold reduced from 30 to 15 updates. Retail wrapper fixes resolve overflows in GameLoop_ResetSystems, GameLoop_Run and GameLoop_DrawFrame while retaining order. Native font replaces provisional seven-segment count using ten original glyphs and second CLUT; user confirmed appearance. Final recovery build restored all 224 functions in seven groups without warnings; 67.84 KiB remained before MEM_END. ([animation](#note-51), [recovery 1](#note-52), [font](#note-53), [recovery 2](#note-54)).

**DMA / RAM v1** — 24-cell cache instead of 32; upload 8/16/24 KiB of indexed image data according to occupancy; full native restore retained. Host tests on real resources and EE build passed; user confirmed gameplay. Static BSS reduced by 8,208 bytes, remaining address budget increased to 75.61 KiB. Further optimization intentionally deferred. ([original note](#note-55)).

### 11. Persistence and Auto-Loot Gold

**KF4E v3** — The existing 64-byte record at decoded offset 0x14304 now contains all 14 ordered assignments and three active indices in the former 20-byte reserved tail. Real v1/v2 serializers migrate to v3; original checksums and card format preserved. User confirmed the in-game verification; strict EE build preserved 224/224 slots, with 74.08 KiB remaining and no additional BSS/data. Quick Slots is complete. Older Enhanced builds do not recognize v3. ([original note](#note-56)).

**Auto-Loot Gold v1** — HolyLand-inspired, always enabled; credit player-attributed enemy rewards immediately with the original cap and notice. Preserve the original caller's amount calculation and RNG calls; other deaths, chests and map gold retain native drops. Add gold.c to strict retail-slot verification. Host regression and user gameplay confirmation reported; the final Auto-Loot Gold EE slot count, memory report and ELF hash are not available in the recorded logs. ([original note](#note-57)).

## Current status — 2026-12-01

Quick Slots (including HUD, native font, RAM/DMA optimization and persistence) and Auto-Loot Gold are implemented and reported working in gameplay. Latest measured build is the Persistence v3 baseline: 224/224 retail functions, MEM_END 0x01E80000, 75,856 bytes (74.08 KiB) remaining before the ceiling; SHA-256 `c64a83ca9b4884e070cf9340bd5a86f026303b36e89b13856c60847d3c996a6d`. Auto-Loot Gold adds another strict slot group; no final numeric claim is made without its build report. No further HUD optimization is planned absent a concrete problem. Broader playthrough, real-console validation and release preparation remain open. See [current technical status](docs/ENHANCED_STATUS.md).

## Status at the audit snapshot (historical)

The project README at `d86efb4` reports implemented controls, FOV, movement/dash, persistent settings, Quick Slots and initial Tactical Capacity. It lists 224/224 supported retail functions and reproducible ELF builds as development-tool capabilities. These are repository-reported status, not a new verification performed during documentation consolidation. Quick Slots HUD, persistent Quick Slots, adaptive head bobbing, balancing and broader hardware/save validation remain pending. Preserve the frozen baseline, strict address/slot checks and memory ceiling `0x01E80000`; compare ELF SHA-256 before and after cleanup.

## Original development notes (verbatim archive)

The original Russian and English texts are retained for technical traceability, including commands that applied only to intermediate revisions. Do not execute historical installers or rollback commands against the current tree.

<a id="note-01"></a>
<details>
<summary>01. README_MODBUILD_RU.txt</summary>

```text
KFIV Enhanced PS2 — native mod-build v1 (experimental extension)
Target: USA SLUS_203.18, kfiv-decomp snapshot 09adc15974b2936b09943d2a55cc29fa472a79b2

Prerequisite: completed matching build with original ROM SHA-1
87615665d1a4a88e57942126a03ab7ad03cd42c6. Work in the Linux repository root.
This package does not contain game data, original game files, or code from old KF4MOD.
It adds three files: build_mod.sh, tools/modbuild.py, tools/mod_probe.py.

Install (WSL):
  cd ~/ps2dev/kfiv-decomp-main
  git switch -c enhanced-ps2   # omit if this branch already exists
  unzip /mnt/f/KF4/kfiv_modbuild_v1.zip -d .
  chmod +x build_mod.sh

1. Freeze the successful matching build BEFORE modifying game source:
  ./build_mod.sh init
  ./build_mod.sh build 2>&1 | tee mod-noop.log
Expect FROZEN BASELINE OK, the matching SHA-1 and MOD BUILD OK.
It reuses frozen retail objects and re-links them to a separate ELF. Existing matching
build/kfiv.elf and the build.sh workflow are untouched. Generated asm and absolute
symbol scripts are not regenerated. Do NOT run build.sh after modifying game code.

2. Fixed-layout source-level test (do not proceed until the no-op passed):
  .venv/bin/python tools/mod_probe.py fixed
  ./build_mod.sh build 2>&1 | tee mod-fixed.log
Attack and Magic defaults are swapped (Triangle and Square); test on a fresh game
configuration (saved control mappings may override defaults). Matching is NOT required
for an edited build. The script rejects size/alignment changes and symbol movements.

3. Experimental extended link (only after fixed-layout test runs in emulator):
  .venv/bin/python tools/mod_probe.py extended
  ./build_mod.sh build --extended 2>&1 | tee mod-extended.log
This replaces the fixed probe with a different probe, adding a regular C call from
Input_SetDefaultControls() into src/mod/build_probe.c. The probe changes the two button
defaults only if initialized extension data and the BSS state are valid. The extension
contains separately linked code, initialized data and BSS. Test boot, mappings, menus,
movement, zone transitions and saving in PCSX2, then on PS2. Use a fresh virtual card
or an empty card slot without erasing real saves.

Export only after the relevant build succeeded and the existing ISO transfer is done:
  cp build/mod/kfiv.elf /mnt/f/KF4/original/SLUS_203.18
  cd /mnt/f/KF4
  # If KFIV_TEST.iso already exists, remove only that test ISO (never original.iso)
  rm -f KFIV_TEST.iso
  mkps2iso compact.xml
No dummy files are added. Use one current test image.

4. Restore the two temporary probe sources after testing:
  cd ~/ps2dev/kfiv-decomp-main
  .venv/bin/python tools/mod_probe.py clear
  ./build_mod.sh build
The clear action refuses to overwrite unrelated edits. It restores source only, not
an already exported ISO. Build/export the intended version afterwards.

Build internals and limits:
- Frozen object order, matching ELF, original linker script, symbol scripts and all
  retail objects live under build/mod/baseline/. Do not delete this directory or
  run git clean -fdx. Keep one frozen baseline per source revision.
- Native modified ELF is build/mod/kfiv.elf. Map/script: build/mod/kfiv.map, kfiv.ld.
- Ordinary mode: no changes to old section sizes, addresses or global symbol values.
- Extended mode: moved changed .text objects are linked normally into .mod_text;
  old slots are reserved with alignment holes in the original .text. No runtime hooks.
  Existing data/BSS and literal pool sizes and named symbol locations remain fixed.
  New src/mod/*.c units are compiled with -G0 for GCC AND assembler. GP-dependent
  small sections in new objects are refused. New data belongs in src/mod.
- New .mod_bss is above original _end, then a separately loaded .mod_text/.mod_data
  segment. Startup is assembled from crt0 with only the two BSS-clear _end references
  changed to _mod_clear_end; heap is started from the new _end. The inclusive final
  quadword clear is accounted for. Initial conservative ceiling is 0x01E70000.
- Existing code is not overwritten at runtime. An ELF loader must support two PT_LOAD
  segments for the extended mode; this must be verified on actual hardware.
- Extended audit checks absolute symbols, unchanged aligned data words and direct J/JAL
  into the old relocated slots. It refuses suspicious candidates, including possible
  false positives. It is not a comprehensive proof of all raw address references
  (e.g. arbitrary LUI/LO pairs, DMA data, function interior references).
- Changes requiring enlargement of existing .lit4/.data/.rodata/.sdata/.bss units or
  C ABI changes are not enabled yet. Work around new state using src/mod, or extend
  the linker in a later verified stage. No modern FPU/double assumptions.
- Source changes are compiled with the upstream compiler and flags; all unchanged
  retail objects are reused. Header changes force recompilation of C units and are
  conservatively rejected if the SDK output changes. No arbitrary extra C flags.
- The new linker and probe have only passed syntax and pure generation tests in the
  assistant environment. Actual EE GCC / ld 2.10 compilation, second PT_LOAD behavior,
  and console execution are not tested here. Treat extended as experimental. If any
  command fails, do not export the ELF. Send the relevant log and any audit report.
```

</details>

<a id="note-02"></a>
<details>
<summary>02. README_ANALOG_V1_RU.txt</summary>

```text
KFIV Enhanced PS2 — Analog v1 (native source test)
================================================
Требуется текущая matching baseline и ModBuild v2. Не запускайте init повторно.
Из корня ~/ps2dev/kfiv-decomp-main:
  .venv/bin/python tools/mod_probe.py clear
  unzip -o /mnt/f/KF4/kfiv_analog_v1.zip
  .venv/bin/python tools/install_analog_v1.py apply
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-analog-v1.log
Если сборка успешна:
  cp build/mod/kfiv.elf /mnt/f/KF4/original/SLUS_203.18
  cd /mnt/f/KF4
  rm -f KFIV_TEST.iso
  mkps2iso compact.xml
Не подставляйте pending/linked ELF. Не отключайте валидатор или address-audit.

Цель: изолированный перенос Holyland twin-stick. LS ходьба/стрейф, RS поворот/взгляд.
Радиальные DZ 15% на оба стика; движение linear, камера pow 1.35 (LUT 257 Q15 samples).
Штатные ограничения скорости, интеграция поворота, коллизии, ladder guards.
Как в Holyland: цифровые кнопки ещё работают, меню и назначения оригинальные.
LS отпускание: штатное замедление. RS отпускание: без инерции от стика.
Без Dash, нового меню, сохранения настроек, шорткатов, переписывания рендера.
Не использует код старого KF4MOD. Новый модуль C с обычными вызовами и линковкой.

Отдельный host-тест, если нужен:
  gcc -std=c99 -O2 tools/analog_v1/test_math.c -lm -o /tmp/kfanalog_test
  /tmp/kfanalog_test
Проверяет все 65536 пары входов, аппроксимацию кривой, обратную диагональную
компенсацию, сброс скорости камеры. Не заменяет проверку EE и игры.

Откат (до редактирования этих двух файлов вручную):
  .venv/bin/python tools/install_analog_v1.py clear
  ./build_mod.sh build
Установщик откажется перезаписывать отличающийся код. Он не меняет baseline.

Блокеры: реальный EE toolchain/ELF не проверены здесь. Большой player_update.c
может выявить новое ограничение .lit4/других данных, перемещения text либо raw
references. В этом случае отправьте mod-analog-v1.log и, если создан,
build/mod/address-audit.txt. Не обходите проверку вслепую.

Референс: https://github.com/Voicedrew11/holyland/blob/main/port/sdk/twin_stick.c
           https://github.com/Voicedrew11/holyland/blob/main/patches/game/player.patch
Лицензия сохранена в tools/analog_v1/LICENSE_HOLYLAND.txt.
```

</details>

<a id="note-03"></a>
<details>
<summary>03. README_INPUT_ISOLATION_V1_RU.txt</summary>

```text
KFIV Enhanced PS2 — Physical Input Isolation v1

Требования: ModBuild v2, установленный и проверенный Analog v1.
Никаких изменений ISO XML, старого runtime, меню, профилей или настроек.

Из корня ~/ps2dev/kfiv-decomp-main:
  unzip -o /mnt/f/KF4/kfiv_input_isolation_v1.zip
  .venv/bin/python tools/install_input_isolation_v1.py apply
  .venv/bin/python tools/test_input_isolation_v1.py
  ./build_mod.sh build --extended

Установщик проверяет точные SHA-256 обоих файлов и допускает повторный запуск.
  .venv/bin/python tools/install_input_isolation_v1.py status
  .venv/bin/python tools/install_input_isolation_v1.py clear
clear возвращает оба файла к Analog v1; при сторонних изменениях отказывается
перезаписывать их. Не запускайте init и не используйте обычный build.sh.

Изменения только в src/mod/analog.c и src/game/player/player_update.c.
Перед игровой логикой сохраняем физические held/pressed с исключением всех
восьми текущих movement mapping masks; затем добавляем прежние stick_bits к held.
Никаких синтетических pressed от стиков. pad_state и PadReport не меняем.
Сохраняется обработка лестниц, штатные проверки разрешённости действий,
математика стиков, скорость, ускорение и кривая камеры.
При цифровом режиме доступно только физическое действие, не движение.
Это намеренный промежуточный шаг. Старое меню переназначения пока не адаптировано:
не переназначайте физические кнопки на движение или действия для этого теста.
Следующий этап отделит виртуальные движения от физических кнопок в самой
системе логических действий; иначе совпадение битов приводит к конфликтам.

Проверено на хосте: установка/откат, 65536 комбинаций кнопок при центре,
противоположное физическое направление и стик, raw edges, лестница,
недействительный report, digital mode, чтение runtime mapping. Старый тест
математики аналогов проходит без изменений. EE-сборка и тест на PS2/PCSX2
в этом окружении не выполнялись.
```

</details>

<a id="note-04"></a>
<details>
<summary>04. README_DEPLOY_AND_MAPPING_RU.txt</summary>

```text
KFIV Enhanced PS2 — Dev ISO Slot v1 + Native Button Mapping core v1

Основа: рабочие Analog v1, Input Isolation v1 и ModBuild v2. Независимые инструменты;
не запускать init, не менять старый патч. Рабочий каталог ~/ps2dev/kfiv-decomp-main.

ISO
1. Установить из архива в корень репозитория. В .venv уже нужен PyCdlib.
   .venv/bin/python tools/test_iso_slot.py
2. На текущем рабочем ELF (до mapping) один раз:
   .venv/bin/python tools/iso_slot.py prepare build/mod/kfiv.elf /mnt/f/KF4/original/SLUS_203.18
   cd /mnt/f/KF4
   rm -f KFIV_TEST.iso
   mkps2iso compact.xml
3. Проверить новый ISO на PCSX2 и PS2. Скопировать только один раз на SMB.
   Никаких DUMMY. Резерв 8 MiB, размер ELF на диске фиксированный, в памяти нет лишней загрузки
   сегментов (заголовки не меняются; поведение самого загрузчика проверить на железе).
4. Пример монтирования Windows SMB mapped drive X: из WSL:
   sudo mkdir -p /mnt/opl
   sudo mount -t drvfs 'X:' /mnt/opl
   ISO_REMOTE='/mnt/opl/DVD/KFIV_TEST.iso'  # заменить фактическим путём
5. В корне репозитория (OPL не должен читать образ!):
   .venv/bin/python tools/iso_slot.py patch "$ISO_REMOTE" build/mod/kfiv.elf
   mkdir -p "$HOME/ps2dev/iso_backups"
   .venv/bin/python tools/iso_slot.py patch "$ISO_REMOTE" build/mod/kfiv.elf --apply --backup "$HOME/ps2dev/iso_backups/$(date +%Y%m%d-%H%M%S).elf"
   Без --apply только dry run. Логика пишет только изменившиеся 2048-байтные сектора,
   а смещения и длины ISO9660/UDF должны совпадать. После записи fsync и readback.
   Если новая версия превышает 8 MiB, отказ до любых записей; нужен новый ISO с большим резервом.
   При прерывании восстановить доверенный предыдущий backup (вместо build/mod/kfiv.elf)
   с --recover --apply --backup <новый уникальный путь для аварийного снимка>.
   --recover разрешает повреждённый старый ELF, но не неправильный ISO layout. Не запускайте
   игру, пока readback не подтвердится. Бэкапы держать на ПК, не на microSD.

MAPPING CORE
В текущей фазе изменяются только input.c, player_update.c, magic_ladder.c, analog.c.
Установка с проверкой SHA256, откат из build/mod/button_mapping_v1_backup.
   .venv/bin/python tools/install_button_mapping_v1.py apply
   .venv/bin/python tools/test_button_mapping_v1.py
   ./build_mod.sh build --extended 2>&1 | tee mod-button-mapping-v1.log
Новые дефолты: R1 атака, R2 магия, L1 удержание бег, Cross взаимодействие,
Square штатный быстрый предмет, Circle меню, Start пауза. L2 / D-pad пока свободны.
Tap Dash и дополнительные слоты не реализованы. Внутри private gameplay word используются
PAD_* как числовые идентификаторы логических действий, не физические кнопки.
Математика Analog v1 не меняется. Сохраняется pad_state для штатных меню.
Для теста использовать новую игру с чистой Memory Card: старый сейв загружает старую таблицу.
Run пока хранится в бывшем step_left_button; оригинальный экран Key Config ещё не изменён,
сброс кнопок в нём вернёт старую раскладку, названия старые. Не пользоваться Key Config в тесте.
Штатный shortcut_button хранится в сейве, но отсутствует в редактируемых 12 строках UI.
Отдельные внешние потребители pad_state (FX, gold, message, scripts) ещё нужно проверять
при произвольных ремапах на D-pad/плечи. Полное переназначение и миграция сейвов — следующая фаза.
Откат: .venv/bin/python tools/install_button_mapping_v1.py clear, затем заново собрать.

Проверено: apply/idempotence/clear на точных исходниках; реальный C-код map_actions и analog
с моками на хосте для всех 65536 масок кнопок; ISO write core и trace на синтетическом файле.
Не проверены: EE GCC/LD для Mapping, настоящий MKPS2ISO ISO, гибридный интеграционный тест
PyCdlib (нет библиотеки в окружении автора), SMB и PS2. Не отключать валидатор modbuild.
```

</details>

<a id="note-05"></a>
<details>
<summary>05. README_KEYCONFIG_V2_RU.txt</summary>

```text
KFIV Enhanced PS2 — Native Key Config v2 (test build)
Prerequisites: uploaded decomp revision, ModBuild v2 fix, Analog v1,
Input Isolation v1 and Button Mapping Core v1 applied. No new game assets.

This changes two retail C translation units and adds src/mod/keyconfig.c.
Menu_UpdateButtonConfig calls the new C screen, then retains the original fade
and return state machine. Both title and in-game Key Config use that handler.
No code hooks, runtime patcher, old KF4MOD code or new save format.

Six assignable actions: Attack, Magic, Run, Interact, Item use, Inventory.
Choices: L1/L2/R1/R2, Cross/Square/Triangle/Circle, Select, L3/R3.
START is reserved for Pause and D-pad for future quickslots. No Dash yet.
Left/Right changes the selected action. If another action owns the chosen
button, the two assignments swap. Circle applies staged changes and exits;
Triangle discards them and exits. Cross on Restore defaults resets the six
staged actions; Circle applies. Invalid/duplicate layout is loaded as defaults
IN THE EDITOR only. Legacy valid bindings remain as saved until edited/reset.
Normal game save/load already serializes the six original u16 fields. No
additional memory card writes or separate profile format. Test persistence.
Menu navigation stays physical. Pickup confirm/cancel stays Cross/Circle.
Script behavior and ladder/magic effects with arbitrary remaps need game tests.
Input_Update removes only synthetic shoulder bits for Attack/Interact when
mapped to L2/R2, keeping physical held/edge values and leaving pad_states intact.

Large menu_screens.c moves as a whole under current ModBuild. Ceiling increases
from 0x01E70000 to 0x01E80000; at least 512 KiB remains below _stack=0x01F00000
in the linker address map, not a proof of actual heap sufficiency. All existing
layout/relocation/absolute-address checks remain enabled. If an audit or layout
check fails, STOP, share log and address-audit.txt if generated. Do not init,
rebuild matching, disable validator or deploy a stale ELF.

Deploy (from WSL, download archive to F:\KF4):
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_keyconfig_v2.zip
.venv/bin/python tools/install_keyconfig_v2.py apply
.venv/bin/python tools/test_keyconfig_v2.py
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-keyconfig-v2.log

ONLY AFTER MOD BUILD OK, independent commands:
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply
The second command is optional. Close the game before modifying either ISO.
No ISO rebuild or dummy files needed.

Rollback:
.venv/bin/python tools/install_keyconfig_v2.py clear
./build_mod.sh build --extended
Then deploy successful ELF as usual. Installer checks exact source SHA-256 and
refuses to overwrite unrelated edits. It preserves previous tested modules.

Tests done on host: installer apply/idempotence/clear/reapply; C89 host logic,
button swaps, uniqueness, reset, cancel, apply, invalid layout handling, raw
shoulder filter and bounded native glyph strings; syntax against real headers
using Clang MIPS64 target (not EE ABI proof). Not tested with EE GCC/LD or in game.
```

</details>

<a id="note-06"></a>
<details>
<summary>06. README_KEYCONFIG_AUDIT_FIX.txt</summary>

```text
Apply from the repository root after Key Config v2:
.venv/bin/python tools/install_keyconfig_audit_fix.py
./build_mod.sh build --extended
Do not re-init or reapply the old Key Config installer. The exact data exceptions are recorded in address-audit.txt. Three unaligned entries have unverified data type. All other existing audit checks remain. No game source changes.
```

</details>

<a id="note-07"></a>
<details>
<summary>07. README_KEYCONFIG_V3_RU.txt</summary>

```text
KFIV Enhanced PS2 — Key Config v3 (requires v2 + audit fix)
Only src/mod/keyconfig.c is modified. No changes to bindings, save format, linker or input.
Left/right changes the selected row only. Temporary duplicates are allowed.
All conflicting rows display red text and an exclamation mark.
Circle applies only if valid; conflicts play the original rejection sound (3) and keep the menu open.
Triangle cancels, Cross on Restore defaults restores defaults as before.
Legacy invalid persisted layouts still load defaults as in v2.
Apply: .venv/bin/python tools/install_keyconfig_v3.py apply
Test: .venv/bin/python tools/test_keyconfig_v3.py
Rollback: .venv/bin/python tools/install_keyconfig_v3.py clear
Build: ./build_mod.sh build --extended 2>&1 | tee mod-keyconfig-v3.log
```

</details>

<a id="note-08"></a>
<details>
<summary>08. README_ANALOG_SETTINGS_V1_RU.txt</summary>

```text
KFIV Enhanced — Analog Settings v1
=================================
База: Key Config v3, проверенный на PCSX2 и PS2 (d5353ec).
Изменяются только src/mod/analog.c и src/mod/keyconfig.c.
Установщик проверяет точные версии обоих файлов и позволяет откатить их.

Key Config: L1 — Buttons, R1 — Analog. При входе открывается Buttons.
Up/Down — выбор, Left/Right — изменение; значения ограничены диапазоном.
Circle — Apply обеих вкладок, Triangle — Cancel, Cross на Restore defaults
сбрасывает только текущую вкладку. Конфликт назначений блокирует Apply
даже из Analog. Каждая вкладка помнит выбранную строку до выхода.

Camera X/Y Speed: x0.50..x5.00, шаг 0.25, default x2.00.
Left/Right Stick Deadzone: 0..30%, шаг 1%, default 15%.
Camera Response Curve: 0.50..3.00, шаг 0.05, default 1.35.
Invert Y Axis: Off/On, default Off.
Скорость x1.00 соответствует Analog v1; относительные игровые ограничения
и вертикальный предел ±58 градусов сохранены. Invert Y применяется только
к правому стику и до генерации виртуальных направлений.

Сохранение аналоговых настроек только в RAM до завершения/перезапуска ELF.
Сохранения Memory Card и игровой код ходьбы/бега не менялись. Ускорение,
торможение и постоянное хранение настроек будут отдельными этапами.
51 таблица Q15 (257 точек), таблица 1.35 совпадает с Analog v1. Дополнительный
объем таблиц 25 700 байт. Лимит MEM_END и Address Audit не изменены.

DEPLOY:
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_analog_settings_v1.zip
.venv/bin/python tools/install_analog_settings_v1.py apply
.venv/bin/python tools/test_analog_settings_v1.py
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-analog-settings-v1.log

Только после MOD BUILD OK, при закрытой игре:
mkdir -p "$HOME/ps2dev/iso_backups"
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

Отдельно, когда нужно проверить PS2:
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

После проверки:
git add src/mod/analog.c src/mod/keyconfig.c tools/analog_settings_v1 tools/install_analog_settings_v1.py tools/test_analog_settings_v1.py README_ANALOG_SETTINGS_V1_RU.txt
git commit -m "Add native analog settings and Key Config tabs"
git push

Откат исходников (без удаления архива и тестов):
.venv/bin/python tools/install_analog_settings_v1.py clear
После этого пересобрать ELF и обновить нужные ISO, как выше.
Не запускать build_mod.sh init повторно.

Проверено на хосте: C89 syntax с оригинальными заголовками, 65536 масок,
65536 пар стика, 51 кривая, все deadzone, диапазоны, масштаб и инверсия,
переключение вкладок, Apply/Cancel/reset, конфликты, повторная установка.
EE toolchain, адреса итоговой сборки и реальная отрисовка не проверены.
```

</details>

<a id="note-09"></a>
<details>
<summary>09. README_CONTROLS_UI_V1_RU.txt</summary>

```text
KFIV Enhanced — Controls UI v1
==============================
База: Analog Settings v1 (проверенная версия, после коммита a77f418
или его rebased эквивалента). Не меняет игровую математику, назначения,
формат сохранений, системную память или Address Audit.

Переименование заголовка в CONTROLS; в игровом System Config — заменяет
два штатных word-спрайта KEY/ASSIGN (122/123), если структура совпадает.
На титульном экране кнопка — отдельная текстура, её название не меняется.
Использует статические текстурные части Settings, найденные по типу,
обработчику и геометрии. Точные текстуры и компоновка не проверены без
оригинального KF4.DAT. Тёмный ступенчатый градиент и простая рамка
остаются запасным вариантом; молнии возможны только если их спрайты
найдены. Полоски используют копию реального SE Volume (handler 22, slot 1),
при отсутствии — плоскую полоску. Значения по умолчанию отмечены чертой.
Курсор — оригинальный GS rectangle, жёлтый, пульсация 16..32 с fade.
Красные конфликты, звук отказа, подсказки, вкладки и независимый staging
сохранены. Invert Y — ON/OFF. Аналоги пока session only.

Deploy:
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_controls_ui_v1.zip
.venv/bin/python tools/install_controls_ui_v1.py apply
.venv/bin/python tools/test_controls_ui_v1.py
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-controls-ui-v1.log

Только после MOD BUILD OK. Остановить игру перед записью.
mkdir -p ~/ps2dev/iso_backups
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

Сетевая копия отдельно, по решению пользователя:
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Если фон/рамка или надпись System Config не совпали с ожиданием:
.venv/bin/python tools/inspect_controls_parts.py /mnt/f/KF4/original/data/kf4.dat > controls-parts.log
Пришлите лог и скриншот Controls / Settings. Лог содержит только метаданные.

Откат исходников (до новых изменений):
.venv/bin/python tools/install_controls_ui_v1.py clear
Повторить сборку и отдельно обновить нужный ISO.

После проверки:
git add src/mod/keyconfig.c src/game/ui/menu_screens.c tools/controls_ui_v1 tools/install_controls_ui_v1.py tools/test_controls_ui_v1.py tools/inspect_controls_parts.py README_CONTROLS_UI_V1_RU.txt
git commit -m "Redesign Controls with native menu sprites and sliders"
git push

Хост-тесты проверяют логику, но не EE GCC, DMA/GS и реальный внешний вид.
Не отключать Address Audit, не запускать build_mod.sh init заново.
```

</details>

<a id="note-10"></a>
<details>
<summary>10. README_CONTROLS_UI_V2_RU.txt</summary>

```text
KFIV Enhanced — Controls UI v2
==============================
База: Controls UI v1. Меняется только src/mod/keyconfig.c.
menu_screens.c проверяется по SHA-256 и не изменяется.

Изменения интерфейса по трём скриншотам PCSX2:
- Оригинальная геометрия Settings: окно 640x224, декор внутри y=26..194,
  исключены полный экран и верхний заголовок, включая старый Settings.
  Развёрнутые (flipped) координаты спрайтов допускаются.
- Нет дополнительного непрозрачного прямоугольника с серой рамкой.
- Controls выводится отдельным заголовком, шрифтом игры; свечение из
  наружной части подходящей широкой текстуры либо рисованный fallback.
- Пункт System заменяется по позиции третьей строки и handler/slot,
  без предположения о word_index KEY/ASSIGN. Остальные строки не меняются.
- Курсор и пиктограммы Select / Circle / Cross: геометрический поиск
  подходящих штатных спрайтов. Triangle рисуется примитивами, так как
  точный индекс оригинальной текстуры пока неизвестен.
- Подсказки вне рамки внизу, 7 строк внутри рамки, без полосы выделения.
  Оригинальные цветные полоски громкости и отметки defaults сохранены.
- Исправлены приведения указателей в MenuSprite_Draw: int на EE,
  long только в существующем 64-битном Linux host mock.
- Игровые настройки, кнопки, Apply/Cancel/Reset, конфликт и звук отказа
  не изменены. FOV и ускорение не добавлены.

Deploy (из ~/ps2dev/kfiv-decomp-main):
  unzip -o /mnt/f/KF4/kfiv_controls_ui_v2.zip
  .venv/bin/python tools/install_controls_ui_v2.py apply
  .venv/bin/python tools/test_controls_ui_v2.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-controls-ui-v2.log
  mkdir -p ~/ps2dev/iso_backups
  .venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

Отдельно, только если нужно тестирование PS2 и игра закрыта:
  .venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Диагностика (оригинальные ресурсы не изменяются):
  .venv/bin/python tools/inspect_controls_parts.py /mnt/f/KF4/original/data/kf4.dat > /mnt/f/KF4/controls-parts.log
Прислать этот лог вместе со скриншотами System, Buttons, Analog для точной
идентификации спрайтов. Этот инструмент уже входит в Controls UI v1.

Откат к v1 (до компиляции и деплоя):
  .venv/bin/python tools/install_controls_ui_v2.py clear

Проверено на хосте: регрессии ввода и аналоговой математики, C89, синтаксис
с заголовками декомпиляции, синтетические спрайты и геометрия, обратимый
установщик. Исходные part-файлы/текстуры не доступны здесь; выбор спрайтов
по координатам пока гипотеза, не подтверждён GS. Реальную отрисовку и
компиляцию EE GCC проверяет пользователь. MEM_END и аудит не менялись.
```

</details>

<a id="note-11"></a>
<details>
<summary>11. README_NATIVE_MENU_PROBE_RU.txt</summary>

```text
Диагностика оригинальных спрайтов KFIV (USA).
Не устанавливает мод, не изменяет ELF, ISO, исходники или игровые ресурсы.
Запуск из ~/ps2dev/kfiv-decomp-main:
  .venv/bin/python tools/inspect_native_menu.py /mnt/f/KF4/original/data/kf4.dat /mnt/f/KF4/native-menu-report
Результат: menu-parts.json (метаданные всех найденных штатных part-файлов)
и menu-preview.html (локальные вырезки текстур для четырёх меню).
Открыть HTML в браузере; вырезки являются предварительным просмотром, без GS blending,
цветовых множителей и динамических обработчиков. Неизвестные форматы отмечаются без замены.
Прислать JSON и HTML сюда для анализа; не публиковать отчёты на GitHub.
Проверено на искусственном архиве; оригинальный KF4.DAT не был доступен.
```

</details>

<a id="note-12"></a>
<details>
<summary>12. README_KF4_DAT_PACK_RU.txt</summary>

```text
KF4.DAT packer v1 — Python 3, без сторонних зависимостей

Основа — формат из предоставленного kf4_dat_tool.py и оригинальный
File_LoadArchiveToc / KF_File_Open из kfiv-decomp. Требуется полный исходный
KF4.DAT как шаблон, поскольку распаковка логических файлов не сохраняет
неизвестные поля заголовка и заполнение между ресурсами.

Проверка:
  .venv/bin/python tools/test_kf4_dat_pack.py

Полная папка распакованных ресурсов (заменить путь на фактический):
  .venv/bin/python tools/kf4_dat_pack.py /mnt/f/KF4/original/data/kf4.dat /mnt/f/KF4/unpacked /mnt/f/KF4/KF4_roundtrip.dat
  sha256sum /mnt/f/KF4/original/data/kf4.dat /mnt/f/KF4/KF4_roundtrip.dat
  cmp /mnt/f/KF4/original/data/kf4.dat /mnt/f/KF4/KF4_roundtrip.dat

Режим overlay: папка содержит только заменяемые файлы с исходными путями,
например menu/menu.tmx. Остальные берутся из шаблона. Неизвестные файлы
в папке игнорируются, новых записей в TOC не создаётся.
  .venv/bin/python tools/kf4_dat_pack.py ORIGINAL.DAT OVERLAY NEW.DAT --overlay --dry-run
  .venv/bin/python tools/kf4_dat_pack.py ORIGINAL.DAT OVERLAY NEW.DAT --overlay

По умолчанию сохраняются исходные смещения и размер архива; допустимы
только замены, занимающие то же число блоков по 0x8000 байт.
--relayout разрешает пересчитать размеры и смещения в исходном порядке,
только для непрерывного исходного layout без хвоста. Не меняет ISO.
При изменении логического размера заполнение новой области обнуляется.
При неизменном размере исходное заполнение сохраняется.
Входные ресурсы нельзя менять во время упаковки. Выходной файл должен
быть новым и вне папки ресурсов. Скрипт не изменяет исходный архив.

Строгие проверки: полный архив, base LBA=0, TOC помещается в 0x20000,
уникальные имена, ненулевые размеры, выравнивание, отсутствие пересечений.
Нестандартные исходные архивы (в т.ч. пустые записи) пока отклоняются.
Проверены синтетические данные; полный настоящий KF4.DAT не предоставлен.
При аварийном завершении процесса неполный выходной файл может остаться.

Не выкладывать игровые ресурсы / DAT / TMX в Git. Только инструменты.
```

</details>

<a id="note-13"></a>
<details>
<summary>13. README_CONTROLS_UI_V3_RU.txt</summary>

```text
KFIV Enhanced — Controls UI v3 / Resource tools v1
================================================
Base: Controls UI v2, Analog Settings v1, previous ISO slot and native menu probe.
This release contains no original game textures. The generated title is derived
locally from the user's original USA menu.tmx (SHA256 verified).

1. cd ~/ps2dev/kfiv-decomp-main
   unzip -o /mnt/f/KF4/kfiv_controls_ui_v3.zip
   .venv/bin/python -m pip install Pillow
   .venv/bin/python tools/test_kf4_resources_v1.py /mnt/f/KF4/unpacked/menu/menu.tmx

Requires existing tools/iso_slot.py and tools/inspect_native_menu.py from the
previous releases. The resource ISO patcher requires the public PyCdlib
get_file_byte_extents API; it fails closed if unavailable. No full DAT scan.

2. Generate title (no change to original files):
   mkdir -p /mnt/f/KF4/overlay/menu
   .venv/bin/python tools/make_controls_title.py /mnt/f/KF4/unpacked/menu/menu.tmx /mnt/f/KF4/Controls.png
   .venv/bin/python tools/kf4_tmx.py import /mnt/f/KF4/unpacked/menu/menu.tmx 18 /mnt/f/KF4/Controls.png /mnt/f/KF4/overlay/menu/menu.tmx
   The new sprite reuses retail raster letters, reconstructs obscured glow from
   other retail title sprites and retains the original GS palette. It is a draft.
   Outputs must not exist; remove or rename old generated outputs intentionally.
   PNG editor must preserve mode P, indices, dimensions and palette. A new
   palette is possible using --replace-palette; new alpha values are quantized
   to GS scale and are not lossless. Original PNG roundtrip is byte-identical.

3. Dry-run on a closed local game (no writes):
   .venv/bin/python tools/kf4_iso_resource.py /mnt/f/KF4/aKF4test.iso /mnt/f/KF4/original/data/kf4.dat menu/menu.tmx /mnt/f/KF4/overlay/menu/menu.tmx
   Expected five sectors = 10,240 bytes for original resource; zero if current.
   Both ISO/UDF extents must match. The entire TOC must match the original DAT.
   Only same-size member replacements up to 16 MiB are supported.
   If current resource is modified, use --expect PATH to exact current resource.

4. ELF:
   .venv/bin/python tools/install_controls_ui_v3.py apply
   .venv/bin/python tools/test_controls_ui_v3.py
   set -o pipefail
   ./build_mod.sh build --extended 2>&1 | tee mod-controls-ui-v3.log

5. Deploy local ISO, close PCSX2 first. Separate commands for resource and ELF:
   mkdir -p ~/ps2dev/iso_backups
   .venv/bin/python tools/kf4_iso_resource.py /mnt/f/KF4/aKF4test.iso /mnt/f/KF4/original/data/kf4.dat menu/menu.tmx /mnt/f/KF4/overlay/menu/menu.tmx --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-res-XXXXXXXX")/previous.tmx"
   .venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
   Do not boot until both are successful. For remote, substitute /mnt/opl/DVD/aKF4test.iso
   and use unique local backup dirs. Stop OPL before both writes.

6. Restore original resource (if current is exactly generated TMX):
   .venv/bin/python tools/kf4_iso_resource.py /mnt/f/KF4/aKF4test.iso /mnt/f/KF4/original/data/kf4.dat menu/menu.tmx /mnt/f/KF4/unpacked/menu/menu.tmx --expect /mnt/f/KF4/overlay/menu/menu.tmx --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-res-XXXXXXXX")/previous.tmx"
   For ELF restore use previous.elf with iso_slot.py and a new backup path.
   Interrupted sector writes are not automatically recovered: do not boot, report
   the error; unknown resource versions are deliberately rejected.

Host tests: real TMX all 40 exact round-trips, single pixel edit, synthetic DAT
sector writes / readback / backup / restore, exact-index UI mocks, 65,536 input
and stick combinations, installer repeat/clear/apply. Actual hybrid ISO lookup,
EE GCC build and GS rendering are not tested here. No *_para.dat modification.
Native artwork: option 0,31-34 frame; 30 cursor (handler 4); 27 SE Volume;
2 stock Select prompt; keyconf 9 title, 14 Circle, 16 Triangle, 15 Cross.
System delegates to original renderer. No generated button or cursor artwork.
Default marker remains a new intentional flat line. Gameplay logic unchanged.
```

</details>

<a id="note-14"></a>
<details>
<summary>14. README_MOVEMENT_V1_RU.txt</summary>

```text
KFIV Enhanced — Analog Settings v2 / Movement v1
================================================
База: Controls UI v3 (успешно установленный source patch).
Текстуры, KF4.DAT, формат сохранений и сборочная система неизменны.

В Analog добавлены два независимых штатных слайдера:
  Movement Acceleration / Movement Deceleration: 0.50x..4.00x,
  шаг 0.25x, по умолчанию 2.00x. Настройки пока только на сессию.
  Вкладка Buttons сохраняет свою геометрию. Analog: шаг строк 12 вместо 15.

Механика:
- В Player_Move сохраняются исходные таблицы top_speed, speed_gain, speed_loss,
  ограничения экипировки/воды/состояния и множитель бега 1.6.
- Только для активного аналога с разрешённым движением заменяется штатный
  ramp ходьбы/стрейфа. Неактивный аналог, лестница, блокировка движения,
  смерть и timed_flags[1] оставляют штатную ветку.
- Декодируем исходные поля скорости в вектор фактического локального
  смещения, приближаем его к цели (стик * top_speed), возвращаем в формат
  движка через прежнюю компенсацию диагонали. Нет отдельного состояния
  скорости. При реверсе сначала тормозим до нуля. При снижении цели
  используем loss; при наборе — gain. При нулевом top_speed останавливаемся.
- При переходе с бега на ходьбу/смене среды возможен короткий переходный
  период с прежней большей скоростью до торможения (как штатный ramp).
  Установившаяся максимальная скорость не увеличена.
- Скорость камеры, deadzone, кривая, invert, pad mapping, гравитация,
  floor_push, отбрасывание и коллизии не изменены.
- 2x относится к оригинальным speed_gain / speed_loss, а не к мгновенному
  набору скорости в прошлой версии. Старт может стать мягче, торможение —
  быстрее. 4x позволяет проверить более резкое управление.

Установка (из корня репозитория):
  .venv/bin/python tools/install_movement_v1.py apply
  .venv/bin/python tools/test_movement_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-movement-v1.log

Отмена исходников до новых изменений:
  .venv/bin/python tools/install_movement_v1.py clear
Проверка хешей до записи; неизвестные/смешанные ревизии отклоняются.

После MOD BUILD OK и при закрытом PCSX2/игре:
  mkdir -p ~/ps2dev/iso_backups
  .venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
Для PS2 отдельно по желанию:
  .venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"
Ресурс Controls из v3 должен уже присутствовать в обоих ISO.

Хостовые проверки: точная базовая версия, apply/clear/reapply, отказ при
неизвестной правке, C89 syntax с заголовками игры (GCC host), все 65536
масок и координат, сохранение кривых, векторное преобразование, gain/loss,
прямая/диагональ, ограничение установившейся скорости, реверс, блокировка,
слайдеры, Apply/Cancel/Reset. Реальная EE компиляция и игра не проверены.
Address Audit и MEM_END не менялись. При ошибке layout/audit не обходить
проверки; прислать лог.

Проверить: отрисовка Analog, крайние значения, остановка, смена направления,
бег и переход к ходьбе, вода/лестницы/блокировки, атака и магия, камера.
Затем commit/push. FOV и сохранение настроек — отдельно.
```

</details>

<a id="note-15"></a>
<details>
<summary>15. README_FOV_V1_RU.txt</summary>

```text
KFIV Enhanced — Adjustable FOV v1 (USA SLUS_203.18)

Независимый патч для Controls UI v3, совместим с Movement v1.
Меняет game_loop.c, menu_screens.c, добавляет src/mod/fov.c.
Ни графические ресурсы, ни сохранения, ни analog.c/keyconfig.c не меняет.

Settings: восьмая строка Field of View. Left/Right меняет на 1 градус,
60..90, 64 = точная штатная матрица (около 64.01 градуса при 640px).
Штатный курсор (option part 30), полоса SE Volume (part 27), шрифт
из оригинальной font.tmr. Остальные строки сдвинуты вверх на 5 px.
Настройки только на текущую сессию. Circle — штатный Back.
При изменении матрицы масштабируются только элементы [0] и [5],
до умножения на world_view_matrix. Mirror/offscreen сохраняют относительный
масштаб, view-space оружие не меняется. Не меняются z, near/far, аспекты.

Установка из корня репозитория:
  .venv/bin/python tools/install_fov_v1.py apply
  .venv/bin/python tools/test_fov_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-fov-v1.log

После MOD BUILD OK патчить ELF локального ISO; сетевой отдельно по желанию.
  mkdir -p ~/ps2dev/iso_backups
  .venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
  .venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Откат исходников (до других изменений в этих файлах):
  .venv/bin/python tools/install_fov_v1.py clear
  затем сборка и патч ELF.

Проверено на хосте: 31 значение, нормальная/зеркальная/оружейная матрицы,
обе проекции, точный default, границы и звук, спрайты и глифы, C89 syntax,
apply/reapply/clear. Реальный option_para.dat проверен отдельно.
Не проверено: компиляция EE GCC, Address Audit и RAM layout новой сборки,
реальная GS-отрисовка, видимость объектов/вода/отражения на широком FOV.
Не повышать MEM_END и не отключать аудит автоматически при ошибке сборки.
Проверить также штатные Sound/BGM/SE/Walk Effect/Vibration/Gauge/Background.
```

</details>

<a id="note-16"></a>
<details>
<summary>16. README_FOV_AUDIT_FIX_RU.txt</summary>

```text
FOV v1: исправление ложного срабатывания Address Audit.

.sdata 0x00446B18: 0x00101010 = backdrop_shade_color[0].
Доказательство: config/symbol_addrs.txt; ColorBytes в src/game/gfx/gs.h;
Menu_DrawBackdropPlain в src/game/ui/menu_screens.c использует RGB 0x10.
Добавлена одна запись в AUDIT_DATA_EXCEPTIONS. Существующая проверка
совпадения секции, адреса, значения и неизменности retail-слова сохранена.

Из корня репозитория после распаковки:
.venv/bin/python tools/install_fov_audit_fix.py
.venv/bin/python tools/test_fov_audit_fix.py
./build_mod.sh build --extended 2>&1 | tee mod-fov-v1-fix.log

Поддерживается точная версия modbuild.py из Key Config v2 Audit Fix.
Повторная установка безопасна. Не запускать init повторно.
Игровые исходники, формат сохранений, лимит RAM и ресурсы не меняются.
Хостовые тесты не заменяют сборку EE GCC и проверку FOV в игре.
```

</details>

<a id="note-17"></a>
<details>
<summary>17. README_FOV_FONT_FIX_RU.txt</summary>

```text
KFIV Enhanced — FOV v1 native word font fix

Применять после FOV v1 и Audit Fix. Изменяет только src/mod/fov.c.
Вместо MenuText_DrawLine рисует символы через оригинальный MenuDraw_Sprite,
повторяя UV MenuDraw_Word: cell=5/128, inset=cell/4 по обеим сторонам.
Сохраняет координаты, цвет, глубину, ширину шага 10 пикселей и font TEX0.
Пробелы сохраняют шаг без отдельного спрайта. Глобальные таблицы слов и
текстовое состояние не изменяются. Файлы ресурсов не нужны.

  .venv/bin/python tools/install_fov_font_fix.py apply
  .venv/bin/python tools/test_fov_font_fix.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-fov-font-fix.log

Обновить ELF в локальном ISO после MOD BUILD OK. Сетевой отдельно по желанию.
Откат: tools/install_fov_font_fix.py clear (через .venv/bin/python).
Для отката всего FOV сначала очистить этот fix, потом исходный FOV v1.
Тест test_fov_font_fix.py заменяет старую проверку test_fov_v1.py для этой ревизии.
Хостовые тесты и синтаксис C89 пройдены; EE GCC и визуальный результат не проверены.
```

</details>

<a id="note-18"></a>
<details>
<summary>18. README_MOD_MEMORY_V1_RU.txt</summary>

```text
KFIV Enhanced PS2 — Mod Memory v1

Первый этап оптимизации памяти: без потерь упакованы 51 Q15-таблица
кривых камеры, каждая по 257 отсчетов. Содержимое восстановленных
таблиц идентично исходным. Декодируется одна кривая при первом
использовании и смене индекса; при дальнейших кадрах используется кэш.

Было 26214 байт таблиц; стало 6810 байт потока + 104 байта смещений
+ 514 байт кэша + 4 байта ID = 7432 байта до выравнивания и кода.
Экономия собственно данных 18782 байта. Фактический выигрыш EE
зависит от кода декодера и выравнивания .mod_bss/.mod_text/.mod_data.

Модифицируется только src/mod/analog.c. Исходные настройки, интерполяция,
управление, FOV, меню и сохранения не изменены. ModBuild, MEM_END и
Address Audit не изменены. Init повторно НЕ запускать.
Перенос отдельных функций отложен до изучения реальных EE объектов.

Установка из корня репозитория после распаковки ZIP:
  .venv/bin/python tools/report_mod_memory.py > mod-memory-before.log
  .venv/bin/python tools/install_mod_memory_v1.py apply
  .venv/bin/python tools/test_mod_memory_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-memory-v1.log
  .venv/bin/python tools/report_mod_memory.py > mod-memory-after.log
  cat mod-memory-before.log mod-memory-after.log

Отчет читает успешно собранный ELF, замороженный baseline, актуальный
скрипт линковки и перечисленные в нем объектные файлы. Для старого
сохраненного ELF используйте --elf PATH --sections-only.
Если старого ELF нет, пропустите отчет before.

Обновление локального/сетевого ISO — обычный iso_slot.py patch с --apply
и уникальным --backup. Ресурсы/TMX обновлять не нужно.

Откат до следующих изменений analog.c:
  .venv/bin/python tools/install_mod_memory_v1.py clear
  ./build_mod.sh build --extended
Затем заново обновить нужный ISO. Установщик проверяет SHA-256 точной
версии Movement v1 (FOV независим) и патча. Если исходник отличается,
ничего не изменяет. Можно также использовать Git.

Проверки на хосте: SHA-256 всех 13107 Q15 отсчетов, 6684774 побитных
сравнения интерполяции, регрессии движения и управления, меню,
синтетический отчет MIPS ELF32, установка/повтор/откат.
Сборка EE GCC 2.9 и фактический размер/работа на PS2 не проверены.
```

</details>

<a id="note-19"></a>
<details>
<summary>19. README_RETAIL_SLOTS_V1_RU.txt</summary>

```text
KFIV Enhanced — Retail Function Slots v1 (эксперимент)

Основа: стабильные FOV Font Fix, FOV Audit Fix и Mod Memory v1.
В присланных EE GCC объектах menu_screens.c.o 100 функций, retail .text
78108 байт, mod .text 78132 байта. Menu_UpdateOptions вырос 2020 -> 2052,
доступный слот 2024. Цикл отрисовки перенесён в src/mod/fov.c без изменения
порядка вызовов. Все остальные функции в предоставленном объекте помещаются
в свои слоты. Никаких изменений ресурсов, MEM_END, frozen baseline или
исключений Address Audit.

Новый режим использует обычный EE GCC и его .s. В .s перед каждой .ent
вставляется .org с исходным смещением. Тот же периодический EE assembler
собирает отдельный объект. Проверка независимо пересчитывает ссылки на
.text (J26, HI16/LO16, R_MIPS_32), сохраняет порядок relocations, проверяет
все функции/символы, .text/.rodata, прочие данные и локальные ветвления.
Это НЕ перенос отдельных функций в extension; все функции menu_screens.c
должны поместиться по прежним адресам. При несовпадении сборка прекращается.
Остальные изменённые модули по-прежнему перемещаются старым алгоритмом.

Host tests: реальные присланные объекты, identity и синтетический сдвиг +
обратное восстановление; отказ при переполнении и изменении инструкции.
FOV: исходный тест плюс сравнение вызовов перенесённого цикла.
Сам EE assembler/ld на хосте не доступен; реальный новый объект не проверен.

cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_retail_slots_v1.zip
.venv/bin/python tools/install_retail_slots_v1.py apply
.venv/bin/python tools/test_retail_slots_v1.py --probe /mnt/f/KF4/relocation_probe.zip
set -o pipefail
KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended 2>&1 | tee mod-retail-slots-v1.log
.venv/bin/python tools/report_mod_memory.py | tee mod-retail-slots-memory.log

Только после MOD BUILD OK:
mkdir -p ~/ps2dev/iso_backups
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

PS2 — отдельно, после проверки эмулятора:
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Откат режима: обычный ./build_mod.sh build --extended без переменной
использует прежнюю компоновку, но с вынесенным циклом. Для точного отката
всех трёх файлов используйте .venv/bin/python tools/install_retail_slots_v1.py clear,
затем обычную сборку. Не запускайте init повторно.

Тесты в PCSX2: загрузка игры, титульное меню Settings и Controls, игровое
System, FOV, все вкладки Controls, Load/Save, экипировка, предметы, магия,
переходы между меню, пауза, звук, выход из меню. Особое внимание к ранее
неизменённым меню: их функции теперь снова выполняются в retail .text.
```

</details>

<a id="note-20"></a>
<details>
<summary>20. README_RETAIL_SLOTS_V2_RU.txt</summary>

```text
Retail Slots v2 — расширение проверенного v1.
Требуется стабильная версия Retail Slots v1 и все предыдущие модификации.
Frozen baseline НЕ переинициализировать. MEM_END = 0x01E80000.

Установка: .venv/bin/python tools/install_retail_slots_v2.py apply
Тест перед сборкой: .venv/bin/python tools/test_retail_slots_v2.py
Или с сохранёнными исходными объектами:
.venv/bin/python tools/test_retail_slots_v2.py --probe /mnt/f/KF4/relocation_probe_v2.zip

Сборка: ./build_mod.sh build --extended
Retail Slots теперь включены по умолчанию в extended, но только для
menu_screens.c, player_update.c, magic_ladder.c, game_loop.c, input.c, game.c.
Если функция превышает свой исходный слот, только этот модуль переносится
старым методом. Ошибки проверки ассемблера и релокаций не игнорируются.
Для диагностики KF4_RETAIL_SLOTS=0 ./build_mod.sh build --extended
(это старое размещение с новыми C-обёртками, НЕ полный откат).
Полный откат v2: .venv/bin/python tools/install_retail_slots_v2.py clear
затем KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended

Извлечён код движения (включая оригинальную ветвь), копирования PadState,
применения FOV перед построением матрицы переноса. Расчёты не изменены.
Валидатор проверяет .text, .rodata, .data и прочие allocated секции,
размеры NOBITS, символы и порядок релокаций. Реальные объектные файлы
из probe не включены в комплект. Только исходники, патч и тесты.

После MOD BUILD OK:
.venv/bin/python tools/report_mod_memory.py | tee mod-retail-slots-v2-memory.log
mkdir -p ~/ps2dev/iso_backups
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
Опционально (игра закрыта, OPL не читает ISO):
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"
Ресурсы не менялись.

Host tests: девять присланных объектов, 4601 relocation, исходный
menu probe, 2097152 сравнения извлечённого движения, FOV/Pad call order.
Предсказание размещения проверено синтетическими объектами; фактическая
повторная ассемблировка и итоговая линковка на EE требуют проверки.
Особенно проверить лестницы, движение, переназначение L2/R2, вибрацию,
FOV и отражения, сохранение/загрузку, все оригинальные меню.
```

</details>

<a id="note-21"></a>
<details>
<summary>21. README_RETAIL_SLOTS_CAMERA_FIX_RU.txt</summary>

```text
Retail Slots v2 — Camera Slot Fix

База: установленный и проверенный Retail Slots v2. В последней EE-сборке
GameLoop_SetCameraMatrices = 836 байт при слоте 832 байта.
Извлекаем четыре присваивания вектора translation в существующую
KF4Slots_CameraTranslate; параметры, адрес буфера, порядок подготовки
вектора, применения FOV и sceVu0TransMatrix не меняются относительно v2.
Ни один алгоритм расчёта матрицы, режим проекции и формат данных не изменён.

cd ~/ps2dev/kfiv-decomp-main
python tools/install_retail_slots_camera_fix.py apply
python tools/test_retail_slots_v2.py --helpers-only
./build_mod.sh build --extended
python tools/report_mod_memory.py

Ожидаем RETAIL SLOTS: verified 14 functions для game_loop.c.
Это прогноз: EE GCC и EE as здесь недоступны. Если останется OVERFLOW,
обычный автоматический fallback сохранится; не отключайте проверки.
После сборки проверить Address Audit и MOD BUILD OK. Обновлять только ELF,
не ресурсы, при остановленных PCSX2/OPL. Бэкапы локально.

Тесты на хосте: 5120 векторов, включая signed zero и пять значений mode;
2097152 сравнений движения, тест копирования pad; старые 9 объектов из
relocation_probe_v2.zip проверены существующим валидатором. Это не тест
новых EE объектов. GNU89 syntax-only для slot_helpers.c прошёл с родными
заголовками. Установка, повторная установка, clear, повторная установка OK.

Откат: python tools/install_retail_slots_camera_fix.py clear
Затем обычная сборка и патч ELF. Если необходимо откатить сам Retail Slots
v2, сначала откатить этот патч. Frozen Baseline не изменяется.
```

</details>

<a id="note-22"></a>
<details>
<summary>22. README_SAVE_PERSISTENCE_V1_RU.txt</summary>

```text
KF IV Enhanced PS2 — Memory Card Settings Persistence v1
USA SLUS-203.18; prerequisite Retail Slots Final (camera fix).

Install from repo root:
  .venv/bin/python tools/install_save_persistence_v1.py apply
  .venv/bin/python tools/test_save_persistence_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-save-persistence-v1.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-save-persistence-memory.log
No init, no resource edits. Expect 42 retail slots for game.c; confirm from build log.
If build fails or game.c falls back to whole-unit relocation, investigate before deploying.
Test on a COPY of a Memory Card, not the sole copy of a save.
Read-only inspection of extracted save:
  .venv/bin/python tools/test_save_persistence_v1.py --inspect /path/to/BASLUS-20318Gxx
Optional host test with existing pre-extension save (never writes input):
  .venv/bin/python tools/test_save_persistence_v1.py --save /path/to/BASLUS-20318Gxx

Format: decoded image 0x15400 bytes; inner state size 0x14080.
Stock controls always serialized into 0x20..0x3b. Runtime globals unchanged by save.
64-byte record at 0x14304..0x14343, little endian:
  +00 4 bytes KF4E
  +04 u16 version=1
  +06 u16 size=64
  +08 u32 IEEE CRC32 (field treated as zero during calculation)
  +12 6 x u16 buttons: attack, magic, run, interact, item use, inventory
  +24 8 x u16 analog: X,Y,LS DZ,RS DZ,curve,invert,accel,decel
  +40 u8 FOV degrees
  +41 23 zero bytes (reserved; strict v1 validation)
No extra allocation, no new card file, no changes to outer/inner checksum code.
On load, absent/unknown/invalid record resets ALL Enhanced settings to defaults.
Old custom button assignments without a record are intentionally not migrated.
On save, invalid live profile results in no record, not a partial one.
Vanilla can read the stock fields; Vanilla re-save is expected to erase the record.
The current settings remain per save slot, not global across slots.

Host tests: real analog/FOV C implementations, extracted Input_SetDefaultControls body,
mock input globals, synthetic payload and real G02 (not distributed), independent zlib CRC,
512 bit errors, 18 CRC-valid malformed records, 183 individual analog values, 31 FOV values.
Game.c GNU89 syntax tested with stock headers. EE GCC/link/console tests pending.

Rollback source patch:
  .venv/bin/python tools/install_save_persistence_v1.py clear
  ./build_mod.sh build --extended
Use previous ISO/ELF and card backup for full rollback. An older Enhanced build will not
restore the new record and may interpret the stock bindings as its own mapping.
```

</details>

<a id="note-23"></a>
<details>
<summary>23. README_RUN_TOGGLE_V1_RU.txt</summary>

```text
KF IV Enhanced / Run Toggle v1 — отдельный эксперимент

Предпосылка: проверенная Save Persistence v1 + Retail Slots Final.
L3 переключает режим бега в игровом процессе. Старт новой игры/загрузка
сбрасывает его в OFF; обычная пауза и меню сохраняют состояние.
Радиальный порог 80% ПОСЛЕ deadzone, без нового порога по отдельным осям.
При разрешенном штатном беге целевая скорость относительно ходьбы:
  m <= 0.8: m; m > 0.8: m + 3*(m-0.8) (максимум 1.6).
При OFF или запрете штатного бега: m. При m > 0.8 и штатном разрешении
расход шкал и анимация определяются оригинальным кодом без изменений.
Ускорение/торможение, диагональная коррекция и коллизии сохранены.
L1 (старый Run binding) временно не имеет действия; строка Dash (pending)
резервирует прежнее сохраненное назначение. Dash еще НЕ реализован.
L3 временно фиксирован. Если L3 назначен любому из шести старых действий,
переключатель отключен (без удаления назначения и без двойного действия).
Освободите L3 в Controls перед тестированием. UI показывает предупреждение.
Полная таблица 7 действий и миграция Save v2 — отдельная будущая итерация.
Нет изменения сохранений, MEM_END, baseline, ресурсов или heap allocation.

Установка из корня репозитория:
  .venv/bin/python tools/install_run_toggle_v1.py apply
  .venv/bin/python tools/test_movement_v1.py
  .venv/bin/python tools/test_save_persistence_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-run-toggle-v1.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-run-toggle-memory.log
Откат:
  .venv/bin/python tools/install_run_toggle_v1.py clear
  ./build_mod.sh build --extended

Проверки хоста: 393216 позиций/режимов/deadzones, физические края L3,
состояния блокировки, отказ retail, отсутствие действия L1, старые проверки
движения/ввода, FOV, Q15, сохранения, helper и отчет памяти. EE GCC и
выполнение на PS2 еще не проверены. Ожидается 200 функций в retail slots;
если появится OVERFLOW, не отключайте проверки и пришлите лог.
```

</details>

<a id="note-24"></a>
<details>
<summary>24. README_DASH_MOVEMENT_V1_RU.txt</summary>

```text
KF IV Enhanced — Dash Movement v1 + Run Toggle 99%
Предпосылка: Run Toggle v1 без локальных изменений пяти затронутых файлов.

Run: радиальный порог 99% после Deadzone. До 99% — ходьба. На пороге
сохраняется непрерывная кривая; при максимуме штатный множитель 1.6.
Штатные ограничения и ускорение/торможение не изменены.

Dash: физический фронт существующего назначения Dash (по умолчанию L1).
12 игровых тактов, 2.5x локальной штатной скорости ходьбы. На ровной земле
30 единиц за такт, номинально 360 единиц без препятствий. Стик задает
направление в момент старта, нейтраль — назад. Направление фиксировано
в мировых координатах, RS не блокирован. Используются существующие поля
скорости и оригинальные интеграция, диагональная коррекция и коллизии.
При окончании скорость рывка очищается, ходьба снова через штатный ramp.
Удержание не повторяет рывок; повторные нажатия внутри рывка игнорируются.
Бег не запрашивается во время рывка, состояние Run Mode сохраняется.
Рывок запрещен в воздухе, на лестнице, при перегрузе, смерти, замедлении,
отдаче, активном действии оружия, штатном запрете бега и блокировке ввода.
Действия атак/магии/взаимодействия/предмета/меню отменяют рывок, а не
подавляются. Пауза, запросы меню, переход карты и потеря контроллера
отменяют рывок. После новой игры/загрузки сбрасывается временное состояние.
В воде используются штатные ограничения скорости; на платформе действует
штатный collision path (проверка реальной игры обязательна).

Это намеренно бесплатный прототип движения, БЕЗ цены, cooldown и I-frames.
Обычное накопление шкалы остается неизменным, Dash пока не отдельная
расходующая механика. Не использовать как финальный баланс.
Сохранения v1 не меняются, бывший Run binding теперь Dash, L3 фиксирован.
Нет динамических выделений, изменений MEM_END, baseline, ресурсов.

Изменения: analog.c (новое состояние и логика), keyconfig.c (подпись Dash),
game_loop.c (2 замены вызовов на wrappers того же интерфейса для отмены
перед меню/сменой карты), два host test файла. Player_Move не изменен.
Установщик сверяет SHA-256 до/после; поддерживает apply/clear/status.

Установка:
  .venv/bin/python tools/install_dash_movement_v1.py apply
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v1.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-dash-movement-v1.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-dash-movement-memory.log
Откат:
  .venv/bin/python tools/install_dash_movement_v1.py clear
  ./build_mod.sh build --extended

Хост: 393216 комбинаций Run, 65536 масок кнопок, 9 направлений x 12 тактов,
поворот камеры, пределы поверхностей, 18 запретов, отмена и повторный ввод,
Q15, 31 FOV, save tests на реальном G02, 2097152 сравнения ramp.
GNU89 syntax с оригинальными заголовками проверен. EE GCC недоступен;
Retail Slots, реальные коллизии, VU0 и движение проверяются на сборке PS2.
Если OVERFLOW, не отключать валидацию; прислать лог.
```

</details>

<a id="note-25"></a>
<details>
<summary>25. README_DASH_TUNING_V1_RU.txt</summary>

```text
KF IV Enhanced — Dash Tuning v1
Предпосылка: Dash Movement v1, прошедший тесты в игре, без локальных
изменений трех затронутых файлов.

Скорость рывка: 3.25x локальной штатной скорости ходьбы вместо 2.5x
(+30% максимальная скорость). Шесть полных тактов + один такт с 1.5x.
При cap=12: 6*39+18=252 вместо 12*30=360 (-30% номинальная дальность).
Общая продолжительность 7 вместо 12 тактов; средняя скорость +20%.
Коллизии и поверхность могут уменьшать фактическую дистанцию.
Порог Run 99%, направления, ввод, очистка скорости, меню, сохранения
и все предыдущие ограничения остаются без изменений.

Добавлены запреты PLAYER_IS_IN_WATER и PLAYER_IS_UNDERWATER.
Оба флага проверяются перед сбросом в Player_Update при KF4Analog_Held;
если игрок вошел в воду во время рывка, он прерывается на следующем
такте по результату предыдущего collision pass. Вход в воду не блокируем
геометрически, штатный collision path не меняется. Удержание кнопки не
вызывает отложенный рывок. Ступени, лестницы, обрывы — штатная физика.

Стоимость, зависимость дистанции от статов, cooldown и I-frames еще
не добавлены. Dash временно бесплатный для изолированного теста движения.
У луков retail обнуляет power_gauge при отсутствии прицеливания, поэтому
необходимо отдельно решить совместимость ресурса со всеми типами оружия.

Изменения: src/mod/analog.c, tools/movement_v1/test_input.c,
tools/test_movement_v1.py. Новых состояний, выделений Heap, изменений
Retail Slots, MEM_END, Frozen Baseline, ресурсов или формата сейвов нет.
Установщик сверяет SHA-256 до/после, apply/clear/status.

Установка:
  .venv/bin/python tools/install_dash_tuning_v1.py apply
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v1.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-dash-tuning-v1.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-dash-tuning-memory.log
Откат:
  .venv/bin/python tools/install_dash_tuning_v1.py clear
  ./build_mod.sh build --extended

Хост-тесты: 9 направлений x 7 тактов, суммарная скорость по пути 252,
вектор мирового перемещения, 21 запрет, 18 отмен при входе в воду,
отсутствие отложенного рывка, прошлые тесты Run, Q15, ввода, UI, save
(включая реальный G02), ramp и FOV. GNU89 syntax с оригинальными
заголовками PASS. EE GCC и реальные коллизии требуют проверки.
```

</details>

<a id="note-26"></a>
<details>
<summary>26. README_DASH_SOUND_V1_RU.txt</summary>

```text
KF IV Enhanced — Dash Sound v1
Предпосылка: Dash Tuning v1. Штатный сухой landing: Sound_PlayCommon(0x22),
src/game/player/player_update.c. Вызов в KF4Analog_Apply после принятия
движения, только при dash_ticks == DASH_TICKS. Не меняет физику, ресурс,
таймер, формат сейва, Retail Slots, MEM_END, ресурсы или Frozen Baseline.
Не добавляет переменных состояния. Звук обычной громкости SFX, без
искусственного изменения pitch. Отмена до первого такта не звучит.
Вызов оригинального проигрывателя, без гарантии выделения звукового голоса.

Установка: .venv/bin/python tools/install_dash_sound_v1.py apply
Тест: .venv/bin/python tools/test_mod_memory_v1.py
      .venv/bin/python tools/test_save_persistence_v1.py
      .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
Сборка: set -o pipefail
        ./build_mod.sh build --extended 2>&1 | tee mod-dash-sound-v1.log
Отчет: .venv/bin/python tools/report_mod_memory.py | tee mod-dash-sound-memory.log
Откат: .venv/bin/python tools/install_dash_sound_v1.py clear
       ./build_mod.sh build --extended

Проверка в игре: звук один раз за Dash, нет звука при запрете, удержании
или повторном нажатии во время активного рывка. Проверить громкость SFX,
штатное приземление и шаги, PCSX2/PS2. Реальный звук и EE GCC не проверены
на хосте. Стоимость и I-frames пока не реализованы.
```

</details>

<a id="note-27"></a>
<details>
<summary>27. README_DASH_RESOURCE_V1_RU.txt</summary>

```text
KF IV Enhanced — Dash Resource v1
Предпосылка: Dash Sound v1. Исходники должны соответствовать hashes.json.

Dash использует существующий Power Gauge (0..5000). Цена целочисленная:
  1200 + floor(1800*weight/max_weight) - 5*(clamp(power,20,100)-20).
  Вес и максимальный вес из PlayerState, Physical — effective power.
  При max_weight<=0, перегрузе или других старых запретах рывок невозможен.
  Цена 800..3000 при допустимой нагрузке. Ресурс снимается ровно один раз
  в KF4Analog_Apply, только после принятия движения. До этого проверка
  в Held и повторно в Move после Player_RecomputeStats. Отказ при нехватке
  сопровождается Sound_PlayMenu(3), не ставит рывок в очередь. Нет штрафного
  рывка. При отмене уже начатого Dash ресурс не возвращается.

Восстановление: 12 игровых тактов после окончания/отмены рывка, в течение
которых новый Dash запрещен и пассивная зарядка Power Gauge заморожена.
Регенерация также заморожена во время самого Dash. Обычная ходьба, атака,
магия и бег разрешены по исходным правилам, бег расходует штатные 83 единицы.
Атака может отменить Dash; ее собственный таймер зарядки не изменен.
Существующие melee-правила зарядки и задержки сохранены вне Dash.

Луки: action_handler_index 2 — штатное дальнобойное оружие. Теперь вне
действия оружия Power Gauge заряжается по обычной физической формуле
(с учетом веса оружия и Physical) и используется для Dash. При успешном
начале выстрела Player_FireProjectile вызывает KF4Dash_BeginRangedShot:
обнуление gauge и начальной силы стрелы, остальные поля shot прежние.
Player_DrawBow, расход стрел, движение оружия, магия не изменены.
Проверить на реальной игре натяжение, выстрел, отмену, отсутствие стрел,
смену оружия и поведение HUD. Это осознанное изменение idle gauge луков.

Дистанция, скорость, семь тактов Dash, вода, коллизии, звук 0x22,
Run Toggle 99%, формат сохранений, ресурсы, Frozen Baseline, MEM_END без
изменений. Один новый байт состояния (выравнивание уточняется EE-сборкой).
Дополнительной динамической памяти нет. I-frames еще не реализованы.
Recovery сбрасывается при новой игре/загрузке, не при меню или смене карты.

Установка: .venv/bin/python tools/install_dash_resource_v1.py apply
Тесты: .venv/bin/python tools/test_mod_memory_v1.py
       .venv/bin/python tools/test_save_persistence_v1.py
       .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
Сборка: set -o pipefail
        ./build_mod.sh build --extended 2>&1 | tee mod-dash-resource-v1.log
Отчет: .venv/bin/python tools/report_mod_memory.py | tee mod-dash-resource-memory.log
Откат: .venv/bin/python tools/install_dash_resource_v1.py clear
       ./build_mod.sh build --extended

Хостовые проверки: 25957 комбинаций стоимости, 30294 комбинации idle/run
и зарядки, границы, отмена до оплаты, повторные нажатия, 12 тактов,
регенерация, старт дальнобойного выстрела, существующие регрессии и реальный
G02 в тесте persistence. GNU89 syntax с оригинальными заголовками пройден.
Полная EE-компиляция, Retail Slots и реальная стрельба требуют проверки.
```

</details>

<a id="note-28"></a>
<details>
<summary>28. README_DASH_IFRAMES_V1_RU.txt</summary>

```text
KF IV Enhanced — Dash I-frames v1
Предпосылка: Dash Resource v1. Проверяются SHA256 исходников перед установкой.

Семь тактов движения; неуязвимость в начале рывка, от 2 до 6 тактов.
  I = floor(2 + 2*(1-weight/max_weight) + 2*clamp((power-20)/80,0,1)).
  Нагрузка и эффективный Physical фиксируются при оплате рывка.
  При перегрузе или max_weight<=0 рывок уже запрещен Resource v1.
  Последний такт и все 12 тактов Recovery без защиты. Стоимость, скорость,
  дистанция, звук, луки, вода и коллизии не изменены.
  Состояние защиты не сохраняется в сейв, динамических выделений нет.

Attack_HitPlayer: четыре штатных veto сведены в KF4Dash_CanTakeHit,
с добавлением проверки оплаченного движения в текущем frame_counter.
Порядок обновления основной игры: Player_Update -> Entity_UpdateAll ->
Effect_UpdateAll. Предшествующие Player_Update проверки (в том числе
скрипты) не используют окно предыдущего такта. Если обновление пропущено,
предыдущая отметка времени не действует. Отмена Dash обнуляет бюджет.
Дополнительные штатные veto движения, вода, воздух, пауза и т.п. также
проверяются в момент попадания. При защищенном попадании не выполняются
расчет и применение HP/MP damage, статусы, knockback, наклон камеры,
износ брони и отмена подхода к лестнице; landed_on_player не выставляется.
Поведение владельца атаки (raise attack/ranged weight) сохранено.
Геометрическое попадание и возвращаемый результат Attack_RunSphere/Swept
сохранены: снаряд может исчезнуть при контакте, хотя урона не будет.
Защита не общая: прямой Player_TakeDamage, падение, опасная поверхность,
утопление, действующие статусы, особая логика последнего босса не изменены.
Все источники урона вне Attack_HitPlayer остаются штатными. Поведение
реальных врагов и магических снарядов еще требует игровой проверки.

ModBuild: attack.c добавлен к проверяемым Retail Slots. Число функций и
тип релокаций нового модуля еще не подтверждены на реальных EE объектах.
При size-only overflow штатный fallback переносит модуль целиком.
При ошибке валидатора сборка останавливается; не отключать проверку ради
успешной сборки. Сохранять Frozen Baseline и MEM_END. При проблеме прислать
лог и baseline/objects/src/game/player/attack.c.o, objects/src/game/player/
attack.c.o, objects/src/game/player/attack.c.s (пути под build/mod).

Установка: .venv/bin/python tools/install_dash_iframes_v1.py apply
Тесты: .venv/bin/python tools/test_mod_memory_v1.py
       .venv/bin/python tools/test_save_persistence_v1.py
       .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
Сборка: set -o pipefail
        ./build_mod.sh build --extended 2>&1 | tee mod-dash-iframes-v1.log
Отчет: .venv/bin/python tools/report_mod_memory.py | tee mod-dash-iframes-memory.log
Откат: .venv/bin/python tools/install_dash_iframes_v1.py clear
       ./build_mod.sh build --extended

Хост: 745300 случаев расчета бюджета, 2..6 тактов, проверки до оплаты,
до обновления кадра, переход через UINT32_MAX, повторные попадания,
отмена, штатные veto. Тело реального Attack_HitPlayer извлекается для
хостового теста с макетами структур и обработчиков: проверены все
вышеуказанные побочные эффекты, обычные попадания после окна, cooldown.
Синтаксис GNU89 с оригинальными заголовками пройден (существующие
предупреждения хостового ABI). Предыдущие тесты движения, памяти,
сохранений на настоящем G02 и вспомогательных функций прошли.
Компиляция старым EE GCC, реальные релокации attack.c и тесты на PS2
не выполнены в среде разработки пакета.
```

</details>

<a id="note-29"></a>
<details>
<summary>29. README_CONTROLS_PERSISTENCE_V2_RU.txt</summary>

```text
KF IV Enhanced PS2 — Controls UI v4 + Persistence v2
Основа: проверенная сборка Dash I-frames v1. Применять только поверх неё.

Установка из корня репозитория:
  unzip -o /mnt/f/KF4/kfiv_controls_persistence_v2.zip
  .venv/bin/python tools/install_controls_persistence_v2.py apply
Статус: тот же инструмент с status. Откат: clear (только этот патч).
Установщик проверяет SHA256 пяти исходных файлов и не перезаписывает другие ревизии.

Семь действий по умолчанию: Attack R1, Magic R2, Dash L1, Run Mode L3,
Interact Cross, Item use Square, Inventory Circle. START и D-pad зарезервированы.
Все семь назначений должны быть уникальными, все 11 допустимых кнопок доступны.
Apply/Cancel/Restore defaults и Analog работают по старым правилам.
Run Mode остаётся переключателем; физическое назначение отделено от внутреннего PAD_L3.
Режим бега и таймеры Dash не сериализуются. Скорость, ресурсы, звук и I-frames не изменены.

Сохранение: decoded payload 0x15400, state 0x14080, блок KF4E 0x14304, 64 байта.
  0..3 signature KF4E; 4..5 version=2; 6..7 length=64; 8..11 CRC32 IEEE
  12..23 шесть прежних u16 LE (поле Run v1 теперь Dash, как в текущем патче)
  24..39 восемь analog u16 LE; 40 FOV; 41 reserved zero
  42..43 Run Mode u16 LE; 44..63 reserved zero
v1 читается с проверкой CRC, допустимых значений и нулевого reserved tail.
Сохраняются все шесть прежних кнопок и Analog/FOV. Run Mode выбирается в порядке
L3, R3, Select, L2, R2, L1, R1, Triangle, Circle, Cross, Square (первая свободная).
При следующей записи формат v2. Невалидная/неизвестная запись: настройки по умолчанию.
Поля Vanilla остаются штатными. Откат на v1: игровой прогресс ожидаемо совместим,
но старый загрузчик не знает v2 и сбрасывает Enhanced-настройки (проверено на host C).
Обратную совместимость загрузки/перезаписи на настоящей игре надо подтвердить.

Тесты:
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v2.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
Старый test_save_persistence_v1.py остаётся историческим тестом v1; для новой версии
использовать v2, который также проверяет реальный старый C-загрузчик и миграцию.
Опционально: --save /path/BASLUS-20318Gxx (старый сейв без KF4E),
--inspect /path/BASLUS-20318Gxx (проверка v1/v2, без записи).

  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-controls-persistence-v2.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-controls-persistence-memory.log
Не выполнять init; не менять Frozen Baseline, MEM_END, TMX или DAT.
Проверить 224 Retail Slots, затем обновить локальный ISO с backup по обычной процедуре.
EE-компиляция, визуальная компоновка меню и реальная загрузка Vanilla ещё не проверены.
```

</details>

<a id="note-30"></a>
<details>
<summary>30. README_QUICK_ITEMS_V1_RU.txt</summary>

```text
KF IV Enhanced — Quick Items v1 (RAM-only prototype)
Prerequisite: Controls UI v4 + Persistence v2, Dash I-frames v1.

В оригинальном меню Use Item выберите предмет. Удерживая L2, нажмите
одно физическое направление D-pad: назначение слота. Удерживая R2,
нажмите направление: очистка. Обычное перемещение по меню без модификатора
и Cross для использования не изменены. При пустом списке очистка недоступна.
Звук 0 — подтверждение, звук 3 — отказ. В игре направление применяет предмет.
Одновременные направления, удержание без нового нажатия, другие нажатия
в тот же такт, пауза, блокировка управления, лестница, активный Dash,
переход карты и занятый запрос предмета не инициируют быстрый предмет.
Исчерпанный предмет сохраняет назначение, но не применяется; после получения
нового экземпляра снова работает. Пустой слот ничего не делает.
Стрелы, предмет 0, скрытые/неактивные предметы и экипировка не назначаются.
Штатная кнопка Item use и её Shortcut item/magic не изменены.
4 слота занимают 4 байта статического состояния до выравнивания.
Слоты не записываются в сейв, сбрасываются при новой игре/загрузке.
HUD, подсказки меню и сохранение — отдельные будущие этапы.

Установка:
  cd ~/ps2dev/kfiv-decomp-main
  unzip -o /mnt/f/KF4/kfiv_quick_items_v1_install_fix.zip
  .venv/bin/python tools/install_quick_items_v1.py apply
  .venv/bin/python tools/test_quick_items_v1.py
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v2.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  ./build_mod.sh build --extended
  .venv/bin/python tools/report_mod_memory.py

Откат: .venv/bin/python tools/install_quick_items_v1.py clear
Затем повторная сборка и обновление ISO.
EE сборка и игровые тесты ещё не подтверждены. Host test использует
оригинальные заголовки и mock состояния, не полный игровой цикл.

Install fix: menu_screens.c now matches Controls UI v1 + FOV v1 + Retail Slots v1.
Only the menu hashes and hunk offsets were corrected; gameplay is unchanged.
```

</details>

<a id="note-31"></a>
<details>
<summary>31. README_QUICK_ITEMS_INPUT_FIX_RU.txt</summary>

```text
KF IV Enhanced - Quick Items Input Fix
Требуется установленный Quick Items v1 (install fix).
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_quick_items_input_fix.zip
.venv/bin/python tools/install_quick_items_input_fix.py apply
.venv/bin/python tools/test_quick_items_v1.py
.venv/bin/python tools/test_mod_memory_v1.py
.venv/bin/python tools/test_save_persistence_v2.py
.venv/bin/python tools/test_retail_slots_v2.py --helpers-only
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-quick-items-input-fix.log
.venv/bin/python tools/report_mod_memory.py

Исправляет отложенное движение курсора на отпускании D-pad: перехват
удерживается до полного отпускания направлений. Поддерживает два штатных
списка: Use Item и Visible Item/Inventory. L2 + D-pad назначает, R2 + D-pad
очищает. Звук 0 подтверждает назначение, звук 3 означает отказ. Обычная
навигация, Use Item и игровой путь применения предмета не изменены.
Проверять Herb (ID 6): потерять немного HP, выбрать Herb, удерживать L2,
нажать Up, отпустить. Курсор не должен двигаться. Закрыть меню и нажать Up.
Слот должен вызвать штатное использование Herb. Назначения пока RAM-only.

Хостовый тест компилирует реальные функции MenuPad_Update и четыре
функции MenuPad_Step*, проверяет отпускание, удержание, четыре направления,
два списка, нормальную навигацию и событие использования Herb. Моки для
остального движка. EE-сборка и реальные эффекты ещё не проверены.
Новый вызов в Menu_UpdateVisibleItem требует проверки Retail Slots.
Откат: .venv/bin/python tools/install_quick_items_input_fix.py clear
```

</details>

<a id="note-32"></a>
<details>
<summary>32. README_QUICK_ITEMS_CYCLE_V1_RU.txt</summary>

```text
KF IV Enhanced — Quick Items Cycle v1
Требуется Quick Items v1 + Input Fix (успешно установленный).
В игре: короткое Down (отпускание) — следующий предмет; удержание 30 игровых тактов — первый предмет, без повторов. Item use (текущее назначение Controls, например Triangle) — применить текущий предмет через оригинальный Player_UseItem. Up, Left, Right, L2, R3 не получают новых действий в этой версии.
В Use Item или Inventory/Visible Item: L2 + Down — добавить выделенный предмет в конец списка, R2 + Down — удалить текущий быстрый слот (не выделенный в инвентаре). После удаления список сжимается; если удалён последний слот, выбор возвращается к первому. Назначения уникальны, максимум 8. У исчерпанного предмета назначение остаётся; звук отказа, без автоматического перехода. Если список пуст, штатный Shortcut (предмет или магия) работает по старым правилам. При непустом списке Item use обслуживает только быстрые предметы.
Вес, ограничения оружия/магии, HUD, постоянное сохранение и финальный интерфейс назначения пока не реализованы. При новой игре/загрузке назначения сбрасываются. Длительность удержания в реальном времени зависит от частоты игрового цикла.
Установка: python tools/install_quick_items_cycle_v1.py apply (clear — откат, status — проверка). Не изменяет frozen baseline, MEM_END, игровые ресурсы, формат сохранения или оригинальные игровые модули. Меняются только analog.c, quick_items.c и два файла тестов. Проверки хешей обязательны.
Тесты: python tools/test_quick_items_v1.py; python tools/test_mod_memory_v1.py; python tools/test_save_persistence_v2.py; python tools/test_retail_slots_v2.py --helpers-only. Хостовые тесты и GNU89 проверены, EE и игровое тестирование остаются за пользователем.
```

</details>

<a id="note-33"></a>
<details>
<summary>33. README_QUICK_WEAPON_CYCLE_V1_RU.txt</summary>

```text
KF IV Enhanced — Quick Weapon Cycle v1

Требуется установленный Quick Items Cycle v1. Установщик проверяет SHA-256 всех трех изменяемых файлов.
  python tools/install_quick_weapon_cycle_v1.py apply / status / clear (одна команда)

Visible Item (основное меню, список всех принадлежащих предметов):
  L2 + Left на оружии — добавить в кольцо; R2 + Left на запасном оружии — удалить.
  Текущее оружие считается первым слотом при первом назначении. Максимум три вместе с текущим.
  Оружие должно быть в инвентаре, не скрыто. Дубликаты и удаление активного оружия запрещены.
  При ручной смене на оружие вне списка оно заменяет прежний активный слот.
В игре: физический Left — следующее доступное оружие. Нет повтора при удержании.
  Только при отсутствии других физических кнопок (стики разрешены), активной атаки, Dash,
  падения, лестницы, недавнего попадания и фоновой загрузки. Отказ не ставится в очередь.
  Перед штатной загрузкой модели ожидается графический DMA. Щит снимается по штатным
  правилам смены оружия; обратная смена не экипирует щит автоматически.
  Power Gauge обнуляется; текущий power_gauge_delay сохраняется. Магия оружия
  обрабатывается как после штатной смены оружия. HP/MP ограничены новым максимумом.
  Слоты только в RAM. Нет HUD, веса, ограничения вместимости или сохранения слотов.
  Синхронное чтение модели/звука может дать заметную паузу на PS2.

Тесты: python tools/test_quick_items_v1.py; python tools/test_mod_memory_v1.py;
python tools/test_save_persistence_v2.py; python tools/test_retail_slots_v2.py --helpers-only.
Хостовый тест моделирует загрузчики и проверяет порядок вызовов, а не аппаратный DMA.
EE-компиляция, Retail Slots и реальная загрузка ресурсов должны быть проверены на целевой сборке.
```

</details>

<a id="note-34"></a>
<details>
<summary>34. README_QUICK_WEAPON_DIAG_V1_RU.txt</summary>

```text
KF IV Enhanced — Quick Weapon Diagnostics v1 (temporary)
Install over Quick Weapon Cycle v1: python tools/install_quick_weapon_diag_v1.py apply.
Use PCSX2 EE console output (program log). Restart from a normal save, not save state.
Assign two reserves, cycle with physical Left including release, then try removing a reserve and adding another. Capture QW lines. IDs are absolute inventory IDs; sel is zero-based; loaded is native model ID plus 150.
Veto codes: 1 quick_allowed, 2 pause/magic request, 3 attack/idle timer, 4 airborne/damage, 5 model mismatch/weapon index, 6 map load, 7 file lock, 8 entity loading, 9 sound loading. Rejected input and unavailable slots have separate messages.
No balance or loading restrictions changed. Diagnostic prints can affect timing; this is not a release build. Extra defensive range guards reject invalid ring indices. Host tests cover three complete wraps and menu edits, but target problem not reproduced. EE compile and console output unverified.
Revert: python tools/install_quick_weapon_diag_v1.py clear. Rebuild and patch ISO after revert.
```

</details>

<a id="note-35"></a>
<details>
<summary>35. README_QUICK_WEAPON_SERIAL_V2_RU.txt</summary>

```text
KF IV Enhanced — Quick Weapon Serial Diagnostics v2 (PCSX2 only)
Install OVER Quick Weapon Diagnostics v1. python tools/install_quick_weapon_serial_v2.py apply.
Native EE kprintf replaces libc printf only for QW diagnostics; host uses printf. No gameplay changes. No save or resource changes.
Rebuild --extended, patch local ISO, cold boot, load normal memory-card save. Enable EE console and file logging. Expect QW SERIAL V2 session-reset on session reset. Capture QW lines for two reserve assignments, 4-5 Left taps, then reserve removal. No PS2 deployment: serial output may affect timing or block on hardware. Target linking/serial output not verified here.
Revert: python tools/install_quick_weapon_serial_v2.py clear; rebuild and patch ISO. To remove all diagnostic code, then clear Quick Weapon Diagnostics v1.
```

</details>

<a id="note-36"></a>
<details>
<summary>36. README_QUICK_WEAPON_MAP_FIX_V1_RU.txt</summary>

```text
Quick Weapon Map Fix v1
Требуется установленный Quick Weapon Serial v2.
Разрешена смена оружия на MAP_LOAD_STEP_WAIT_FOR_SET_UP (5), только при закрытом файле карты, отсутствии committed entry и всех прежних блокировок. Состояния чтения/активации не разрешаются. Диагностика QW сохранена.
Установка: python tools/install_quick_weapon_map_fix_v1.py apply
Откат: python tools/install_quick_weapon_map_fix_v1.py clear
Тест: python tools/test_quick_items_v1.py
EE и PCSX2 требуют проверки пользователем.
```

</details>

<a id="note-37"></a>
<details>
<summary>37. README_QUICK_MAGIC_CYCLE_V1_RU.txt</summary>

```text
Quick Magic Cycle v1
Требуется Quick Weapon Map Fix v1.
Equip → Magic: L2+Right назначить, R2+Right удалить выделенное запасное заклинание. В игре Right переключает до трёх заклинаний, с учётом уже экипированного. Если магия не экипирована, первый слот назначается без экипировки, Right активирует его. Хранятся семейства, уровни разрешаются по spell_levels. Только изученные equip-спеллы, не menu-only. При переключении magic_gauge=0, задержка и MP сохраняются, Sound_LoadMgBank загружает банк. Защиты загрузчиков включая состояние карты 5 сохранены. Диагностика QW удалена.
Установка: python tools/install_quick_magic_cycle_v1.py apply
Откат: python tools/install_quick_magic_cycle_v1.py clear
Тест: python tools/test_quick_items_v1.py
EE и PCSX2 требуют проверки. Вес, HUD, сохранения и камера не изменены.
```

</details>

<a id="note-38"></a>
<details>
<summary>38. README_QUICK_SLOTS_UI_V1_RU.txt</summary>

```text
KF IV Enhanced — Quick Slots Assignment UI v1
Требуется установленный Quick Magic Cycle v1.

Из главного игрового меню нажать Square (подсказка справа внизу).
L1/R1 — вкладки Weapons / Magic / Items; Up/Down — строка;
Left/Right — левый/правый список; Cross — выбрать/назначить/заменить;
Square в левом списке — удалить; Triangle — режим перемещения (Up/Down,
Cross — подтвердить, Circle — отменить); Circle — назад.
Изменения назначений применяются сразу и пока живут только в RAM.
Слоты компактны. + Add — добавить в конец. Активное оружие/магия
помечены >, их нельзя заменить/удалить в Quick Slots, но можно перемещать.
* справа — уже назначено. Расходники показывают остаток; исчерпанные
назначения не исчезают. В игре удержание Down возвращает к слоту 1.
Не затрагиваются L2, Up, R3 и существующие ремапы в игре.

Используется штатный шрифт (глифы), родные имена предметов/магии,
MenuDraw_Bar. Без генерации текстур и изменений DAT/TMX. Временное
назначение магии в Equip убрано: Menu_UpdateEquip восстановлен в точности.
Старые комбинации для оружия/предметов пока сохранены для миграции.
Только новый вызов в Menu_RunHandler, остальной menu_screens.c совпадает
с ревизией до Quick Magic. Цель: вернуть 224 Retail Slots; EE ещё не проверен.
Tactical Capacity, вес, HUD, формат сохранений и Head Bob без изменений.

Установка из корня репозитория:
  python tools/install_quick_slots_ui_v1.py apply
  python tools/test_quick_slots_ui_v1.py
  python tools/test_mod_memory_v1.py
  python tools/test_save_persistence_v2.py
  python tools/test_retail_slots_v2.py --helpers-only
  ./build_mod.sh build --extended
  python tools/report_mod_memory.py
Откат: python tools/install_quick_slots_ui_v1.py clear
Точный контроль хешей всех четырёх исходников. Если Menu_RunHandler
не помещается в retail slot, не увеличивать MEM_END; прислать build log.
Проверки на хосте: старые Quick тесты, прямой API, назначения всех
трёх вкладок, реальные функции MenuPad_Update, сортировка и отмена,
переключение вкладок без повторов, границы отрисовки. GS и EE — не проверены.
```

</details>

<a id="note-39"></a>
<details>
<summary>39. README_QUICK_SLOTS_UI_V2_RU.txt</summary>

```text
KF IV Enhanced — Quick Slots Assignment UI v2 (native style)
Requires Quick Slots UI v1. USA SLUS-20318.

Изменения в C:
  src/mod/quick_menu.c — исходные игровые спрайты фона, молний, шкалы, подсветки и кнопок.
  src/mod/quick_items.c — D-pad Left переключает магию, Right оружие; Down без изменений.
  Старые временные комбинации в штатных списках не меняются. Новый экран — основной способ назначения.
  В главном меню Square + Quick Slots: пиктограмма и белый штатный текст.
  Внутри Quick Slots: штатные Cross/Circle/Square/Triangle/L1/R1, белый текст с пропорциями 20x10 (полная ячейка),
  заголовок 24x12, расширенный градиентный фон, оригинальные молнии, мягкая подсветка.
  6 видимых назначений слева и 9 доступных записей справа; независимая прокрутка, включая все 8 слотов Items.
  Нижняя панель Item Slot Weight: Demo 12.4 / 20.0, 62% шкалы — только демонстрация, не вес и не ограничение.
  Динамический шрифт игры, не новая текстура. Оформление основано на существующем арте, а не на изображении-макете.
  Используются уже загруженные main_para (43), option_para (35), keyconf_para (53), bright_para (12) — без новых ресурсов.
  Ни один оригинальный SpritePacket не модифицируется, рисуются копии.
  В случае отсутствия ожидаемого набора спрайтов используется простой fallback; никаких загрузок ресурсов.
  Frozen Baseline, MEM_END, menu_screens.c, quick_slots.h, формат сохранения, вес и ограничения загрузчиков не изменены.

Установка (из корня репозитория):
  unzip -o /mnt/f/KF4/kfiv_quick_slots_ui_v2.zip
  .venv/bin/python tools/install_quick_slots_ui_v2.py apply
  .venv/bin/python tools/test_quick_slots_ui_v1.py
  .venv/bin/python tools/test_quick_items_v1.py
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v2.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-quick-slots-ui-v2.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-quick-slots-ui-v2-memory.log

Откат исходников и тестов: .venv/bin/python tools/install_quick_slots_ui_v2.py clear
После отката необходимы новая сборка и обновление ISO. Не запускать init.
Хостовые тесты Quick Items и Quick Slots пройдены. EE-компилятор и GS в данной среде недоступны.
Проверить в игре внешний вид всех трех вкладок, пиктограммы, прокрутку 8 назначений, переключение Left/Right.
Цель — 224/224 Retail Slots. Точные размеры ELF и памяти подтверждаются только EE-сборкой.
```

</details>

<a id="note-40"></a>
<details>
<summary>40. README_QUICK_SLOTS_CURSOR_V1_RU.txt</summary>

```text
Quick Slots Cursor v1 — поверх Quick Slots UI v2.
Меняет только визуал активной вкладки и строки Assigned/Available. Подложка с обычным альфа-смешиванием (54,82,88; A=48), свечению A=36 вместо 110, RGB=64,96,96 вместо 144,160,112. Центральная четверть UV по вертикали растянута на полосу. Высота строк 12, вкладки 18; заголовок не изменен. Исходная текстура не изменяется.
Установка из корня репозитория:
  .venv/bin/python tools/install_quick_slots_cursor_v1.py apply
Откат: clear; проверка: status.
  .venv/bin/python tools/test_quick_slots_ui_v1.py
  .venv/bin/python tools/test_quick_items_v1.py
  ./build_mod.sh build --extended
  .venv/bin/python tools/report_mod_memory.py
Хостовые тесты прошли. EE-компиляция и итоговый визуал GS не проверены. Ресурсы, сохранения, баланс, переключение и остальные элементы интерфейса не изменены. Frozen Baseline и MEM_END не трогать.
```

</details>

<a id="note-41"></a>
<details>
<summary>41. README_QUICK_BALANCE_V3_RU.txt</summary>

```text
KF IV Enhanced — Tactical Capacity / Progressive Item Slot Weight v3
Требуется Quick Slots UI v2 + Soft Cursor v1. Изменения только в C и тестах.

Установка: python tools/install_quick_balance_v3.py apply
Откат: python tools/install_quick_balance_v3.py clear
Статус: python tools/install_quick_balance_v3.py status
Все 6 изменяемых файлов проверяются по SHA256 до применения патча.

Вес в десятых долях фунта: max(8,ceil(clamp(Level,1,99)*1.05)).
Каждое назначение платит вес независимо от остатка в инвентаре.
Штатные модификаторы применяются только к экипировке, после них добавляется вес быстрых предметов.
Штатный max_weight не меняется. Смена оружия пересчитывает вес по оригинальным правилам.
C_base=floor((3*Physical_base+80)*2.2046), C_tactical=clamp(C_base,400,550).
Тактический расчёт использует максимальный вес комплекта из экипированного и доступных назначенных видов оружия (с текущим щитом).
R=equipment_worst/C_tactical+quick_weight/C_base. Бонусы Physical/Magical = clamp(stat_base-20,0,80)/8 процентных пунктов.
Weapons 3/2/1: строгие пороги 40/70% + бонус. Magic 3/2/1: 40/85% + бонус.
Реальный перегруз (weight>max_weight) даёт 1/1.
Активное оружие/магия остаются доступными. Остальные разрешены по порядку слотов до лимита; активный слот занимает одно место.
Заблокированные назначения не удаляются и редактируются в меню; L = weight locked.
Тяжёлый запасной предмет может ограничить весь список, но его вес не добавляется в физический вес до экипировки.
Если щит снят штатным переключением, тактический расчёт обновится. Ручная экипировка не ограничена.
Панель Item Slot Weight: общий вес (+вес одного слота), W/M вместимость, +1: прогноз при добавлении, % Tactical Load (шкала до 100%).
Курсор, шрифт, фон, ресурсы, управление и формат сохранений сохранены. Слоты пока только на сессию.

Проверки: python tools/test_quick_balance_v3.py; python tools/test_quick_slots_ui_v1.py; python tools/test_quick_items_v1.py.
Остальные регрессии и EE build --extended выполнить на рабочем ПК. Не запускать init заново.
```

</details>

<a id="note-42"></a>
<details>
<summary>42. README_BUILD_REPAIR_V1_RU.txt</summary>

```text
ModBuild — Compile Cache & Slot Probe v1

База: tools/modbuild.py SHA-256 ff990127849d80744618c3cc92beba01a492751e4cccdc0e2e9787017cd13bbe
(Dash I-frames / Retail Slots v2). Установщик не меняет игровые исходники,
Frozen Baseline, MEM_END, адресные исключения или retail_slots.py.

cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_build_repair_v1.zip
.venv/bin/python tools/install_build_repair_v1.py apply
.venv/bin/python tools/test_build_repair_v1.py

Собрать доказательства предыдущего сбоя (до следующей компиляции):
.venv/bin/python tools/collect_slot_probe.py --output /mnt/f/KF4/player_update-slot-probe.zip
Прислать архив. Он содержит исходник, базовый/обычный/фиксированный EE .o,
обычный/паддированный .s и slot-diff.txt. При отсутствующих файлах архив
содержит список недостающих. Не публиковать эти объекты в Git.

Строгая сборка:
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-build-repair-v1.log
При ошибке Retail Slots автоматически создаётся build/mod/<unit>-slot-probe.zip.
Ни одна проверка Retail Slots не ослаблена; несовпадение не исправлено без EE данных.

Кеш: приватные заголовки исключаются из retail hash только при проверенном
замкнутом наборе literal includes. При неизвестном include — прежняя глобальная
инвалидация и отключение кеша, если не удаётся доказать набор входов.
На первом запуске компилируются изменённые retail C и src/mod C (при условии,
что public headers hash равен Frozen Baseline); последующие используют CACHE.
Ключи включают исходник, заголовки, toolchain/скрипты и окружение. Проверяются
обе контрольные суммы .o/.s. Результат успешной компиляции кешируется ДО
проверок и линковки; провал поздней стадии не обнуляет кеш. При неудачной
компиляции нет cache stamp. Линковка, slot verify, layout и address audit
исполняются при каждой сборке. Не запускать две сборки одновременно.
Принудительная перекомпиляция: KF4_COMPILE_CACHE=0 ./build_mod.sh build --extended

Временный диагностический режим (только после сохранения probe):
KF4_PLAYER_RELOCATE=1 ./build_mod.sh build --extended
Переносит исключительно .text player_update.c по существующему механизму
whole-unit relocation; другие 199 функций Retail Slots остаются защищены.
Финальный audit и лимит памяти обязательны. Если не проходят — остановиться.
Это НЕ исправление verifier и не релизная сборка 224/224. Не ставить на PS2.
После успешной линковки выполнить report_mod_memory.py, проверить лимиты.

Откат: .venv/bin/python tools/install_build_repair_v1.py clear
Побочные cache stamps в build/mod безвредны. Не выполнять init повторно.

Проверено на хосте: cache invalidation/failure/tamper tests, original header
hash and include closure from restored source snapshot, exact original builder
hash, report on real old EE baseline object and synthetic one-word difference.
Реальный EE GCC/as/ld и текущие ошибочные .o/.s недоступны: новая строгая
сборка и временный перенос на ПК пользователя ещё не проверены.
```

</details>

<a id="note-43"></a>
<details>
<summary>43. README_QUICK_BALANCE_BUILDFIX_V1_RU.txt</summary>

```text
Balance v3 build fix v1
Требуется установленный Balance v3.
Установка: .venv/bin/python tools/install_quick_balance_buildfix_v1.py apply
Откат: .venv/bin/python tools/install_quick_balance_buildfix_v1.py clear
Возвращает оригинальный расчёт веса в Player_RecomputeStats; шесть конечных ограничителей ailment_defence и добавочный вес выполняет KF4Quick_FinalizeStats. Формулы, UI, MEM_END и сборщик не изменены.
Хостовые тесты: test_quick_balance_v3.py (включая реальное тело Player_RecomputeStats с заглушками двух не связанных с весом помощников), test_quick_items_v1.py, test_quick_slots_ui_v1.py. EE-сборка не проверена.
Не отключать Retail Slots для рабочей сборки; при повторном несовпадении предоставить объекты и ассемблерный вывод.
```

</details>

<a id="note-44"></a>
<details>
<summary>44. README_RETAIL_TAIL_FIX_V1_RU.txt</summary>

```text
Retail Slots Tail Fix v1

Устанавливается поверх Build Repair v1. Изменяет только tools/retail_slots.py;
игровые исходники, Frozen Baseline, MEM_END, cache stamps и modbuild.py не меняет.
Причина: в реальном EE probe последняя функция стала короче на 144 байта.
Все 21988 существующих байтов .text совпадают с прогнозом; ожидается 22132.
Добавляем завершающий .text / .org <retail text size>,0 в исходник ассемблера.
Строгий verify() полностью сохранён. Не дополняем ELF в production.

cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_retail_tail_fix_v1.zip
.venv/bin/python tools/install_retail_tail_fix_v1.py apply
.venv/bin/python tools/test_retail_tail_fix_v1.py --probe /mnt/f/KF4/player_update-slot-probe.zip
.venv/bin/python tools/test_build_repair_v1.py
set -o pipefail
KF4_PLAYER_RELOCATE=0 KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended 2>&1 | tee mod-retail-tail-fix-v1.log

Повторить ту же команду для проверки кеша. Проверить MOD BUILD OK, 224 функции
в семи группах Retail Slots, COMPILE CACHE и совпадение SHA-256 двух сборок.
При ошибке прислать лог и свежий probe; не отключать проверку.
Тест использует оригинальный присланный probe: нулевое дополнение ELF выполняется
только в временной тестовой фикстуре. Реальный EE ассемблер/линкер здесь недоступен.
Откат: .venv/bin/python tools/install_retail_tail_fix_v1.py clear
```

</details>

## Subsequent development notes (verbatim archive)

These 13 notes describe intermediate patch states. Later confirmations and superseded decisions are recorded in the milestones above.

<a id="note-45"></a>
<details>
<summary>45. DAT_PACKER_V2.md</summary>

# DAT Packer v2 — append support

Added explicit repeatable `--append PATH` mode to the existing USA template-based DAT packer. `File_LoadArchiveToc` reads 0x20000 bytes; `KF_File_Open` scans 64-byte records by case-insensitive name. Append preserves original record offsets and all original bytes except the total/count fields and verified zero TOC slots. New payloads are aligned to 0x8000. Output is read back and compared; failed writes are removed. Original replacement modes are unchanged.

Synthetic regression: original roundtrip, replacements, relayout, multi-member append, dry run, preservation and rejection cases passed. Original retail DAT and ISO/UDF integration remain to be tested. No game source or ELF changes.

</details>

<a id="note-46"></a>
<details>
<summary>46. QUICKHUD_RESOURCE_V1.md</summary>

# QuickHUD binary resource v1

Offline generator: `tools/kf4_quickhud_pack.py`. Input is the compact atlas directory (or ZIP with files at its root): atlas.json, tiles8.bin, clut8.bin. Output is local `menu/quickhud.bin`; do not commit generated game assets.

## Binary contract

All integers little-endian. Header is 64 bytes: magic QHUD followed by fifteen u32 fields, in order: version (1), header size (64), cell size (32), PSM (0x13), CPSM (0), tile count, item model record count, magic model record count, lookup offset (64), CLUT offset (2048), tile offset (4096), tile stride (1024), total file size, CRC32 of all bytes after header, reserved (0).

Lookup records are pairs of u16 (numeric model filename ID, canonical tile slot), sorted by ID within each group. Item records (select2/iNNNN.mod, including equipment) precede magic records (select/mNNNN.mod). Missing IDs have no record. These are model filename IDs, not proven gameplay item IDs. Duplicate graphics share a canonical tile slot. Lookup must fit in sector zero; reject overflow. CLUT is unchanged CSM1 PSMCT32 in sector one, with zero padding. Tiles are linear row-major PSMT8 indices, not GS-swizzled VRAM or DMA packets. Pad final odd tile count to a full sector.

Real input: 495 records, 268 tiles, 227 aliases; 278528 bytes. Host tests verify all lookup records, exact tile and CLUT bytes, sector addressing, malformed payload rejection and padding. No game code changed. Native File_Read rounds reads up to sectors; sector buffers and proper file-layer synchronization required. File_Seek only seeks to current cursor, so arbitrary sector access needs separate loader work. CRC is generated offline; runtime full-file CRC policy remains undecided. Native resource loading, GS upload, ISO/UDF deployment and gameplay ID mapping are not yet tested.

Run `python tests/regression/test_quickhud_pack.py [compact-atlas-directory]` directly. Generate with `python tools/kf4_quickhud_pack.py COMPACT_ATLAS OUTPUT/menu/quickhud.bin`. Existing output is not overwritten.

</details>

<a id="note-47"></a>
<details>
<summary>47. ISO_REBUILD_V1.md</summary>

# Compact ISO rebuild v1

Add a standalone mkps2iso rebuild wrapper using the provided compact KFIV US
layout. Extract and verify both filesystem views, replace only KF4.DAT,
preserve the existing executable verbatim and verify rebuilt payloads.
No changes to the native build or existing executable slot tool. Real-image
and hardware validation remain required.

</details>

<a id="note-48"></a>
<details>
<summary>48. QUICKHUD_VRAM_PROBE_V1.md</summary>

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

</details>

<a id="note-49"></a>
<details>
<summary>49. QUICK_SLOTS_QOL_V1.md</summary>

# Quick Slots QoL v1

Remove Tactical Capacity and Progressive Item Slot Weight by design. Retain the native equipment weight calculation and six ailment defence clamps, assignment UI, 8 item / 3 weapon / 3 magic slots, availability checks and native switching safety vetoes. Assigning and removing items no longer changes player weight. The former balance regression now checks native weight and unrestricted cycling; historical development notes remain unchanged.

VRAM Probe: narrow diagnostic sprite quads from 40x40 to 32x40, keeping their centers, for the observed widescreen output. This is a provisional display-aspect adjustment, not a universal PS2 aspect correction. Texture UVs, packet sequence and borrowed VRAM addresses are unchanged. Dynamic cache and transition animation are not implemented here.

</details>

<a id="note-50"></a>
<details>
<summary>50. QUICKHUD_DYNAMIC_ATLAS_V1.md</summary>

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

</details>

<a id="note-51"></a>
<details>
<summary>51. QUICKHUD_ANIMATION_V1.md</summary>

# QuickHUD Animation v1

- Three independent transitions on changes of canonical sprite: outgoing layer shrinks 1.0 -> 0.6 and fades 128 -> 0; incoming layer shrinks 1.3 -> 1.0 and fades 0 -> 128. Draw about the center, old before new. Nine main-loop updates (~300 ms at nominal NTSC 29.97 Hz; slower if frames stall). On rapid switches, retain the current incoming layer's visible scale/alpha as the outgoing starting state; discard the older outgoing layer. No animation for aliases of identical artwork. Reset transitions when the HUD is hidden or the session is reset.
- Magic and Weapon move up by 15 native coordinate units; Item stays in place. Item quantity is read from the native inventory byte table and drawn centered above the icon using a provisional compact seven-segment GS sprite style, without a new texture/CLUT. Quantity updates immediately, rather than fading with the icon. Suppress the quantity when its active tile is not yet available or stock is zero.
- Retain previous canonical tiles across a cache rebuild; keep surplus tiles until a new tile requires rebuilding. No extra reads on ordinary cached switches, animation completion or reordering. Existing Borrow & Restore and DMA wait protocol unchanged.
- D-pad Down return-to-first threshold: 30 -> 15 player updates; all short holds from 1 through 14 and long-hold one-shot behavior tested.
- Replace two session-reset calls in GameLoop_ResetSystems with one extension wrapper (same call order). Intended to remove 4-byte overflow of the 248-byte retail slot. EE compiler/linker verification pending; do not waive strict slot or address checks.
- Host tests passed using synthetic and actual gage.tx2/QHUD data; Quick Items, Quick Slots UI and QoL weight regression passed. Actual GS alpha, frame pacing, quantity appearance and EE slot fit still require runtime verification. No changes to DAT/ISO resources, MEM_END or native weapon/magic loading.

</details>

<a id="note-52"></a>
<details>
<summary>52. QUICKHUD_RETAIL_RECOVERY_V1.md</summary>

# QuickHUD retail slot recovery v1

Animation v1 builds and runs, but GameLoop_Run is 1072 bytes versus its 1064-byte retail slot. This relocates the entire game_loop.c unit. Replace the consecutive KF4QuickHud_Update and GameLoop_DrawFrame calls with one extension wrapper, preserving their order, argument, and frame boundary. No change to DMA, HUD appearance, resource format, gameplay, or MEM_END. Host regression checks wrapper order and ordinary cache reads. EE slot fit remains to be verified on the original toolchain. Native quantity glyphs are a separate follow-up; this patch retains the current seven-segment rendering.

</details>

<a id="note-53"></a>
<details>
<summary>53. QUICKHUD_NATIVE_FONT_V1.md</summary>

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

</details>

<a id="note-54"></a>
<details>
<summary>54. QUICKHUD_RETAIL_RECOVERY_V2.md</summary>

# QuickHUD retail slot recovery v2

Native Font v1 EE build fits GameLoop_ResetSystems and GameLoop_Run, but GameLoop_DrawFrame is 1840 bytes against its 1832-byte slot. Replace the consecutive Hud_Draw and KF4QuickHud_ProbeDraw calls with a single extension wrapper, preserving native HUD drawing even when QuickHUD is hidden. No changes to frame ordering, animation, resources or MEM_END.

Message_GetFontTexture returns a 32-bit address. On the EE ABI, pointers are 32-bit while unsigned long is 64-bit; use a direct u32-to-pointer conversion on MIPS and retain the unsigned long bridge for the LP64 host fixture. Host tests passed on synthetic and original gage/QHUD/font data, including wrapper ordering and hidden HUD passthrough. EE compilation, slot fit and actual GS font appearance remain to be verified.

</details>

<a id="note-55"></a>
<details>
<summary>55. QUICKHUD_DMA_RAM_V1.md</summary>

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

</details>

<a id="note-56"></a>
<details>
<summary>56. QUICK_SLOTS_PERSISTENCE_V3.md</summary>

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

</details>

<a id="note-57"></a>
<details>
<summary>57. AUTO_GOLD_V1.md</summary>

# Auto-Loot Gold v1

Always enabled, inspired by Voicedrew11's HolyLand `patches/game/item.patch` (`Gold_DropFromEntity`). Only enemy drops credited to the player (hit-source bits 38–39) are collected immediately. The original amount calculation, position and rotation calculation, and RNG calls remain in the retail caller. The helper uses the native 999999 cap and MSG_GOLD notice; other deaths call the original Gold_Drop with unchanged arguments and return value. Zero reward retains the retail early return (unused value). Chest and map gold, Gold_Update, saves and settings are untouched.

The helper lives in src/mod/auto_gold.c to avoid enlarging the 408-byte retail caller. gold.c is added to the existing strict retail-slot verifier. No changes to the verifier, Address Audit or MEM_END. Actual EE slot fit and runtime behaviour require target build and testing. The original function and helper are exercised by the host regression, with a host-only normalization of the retail zero-reward return for modern compilers.

</details>
