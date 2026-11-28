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
