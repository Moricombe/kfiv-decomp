# ISO deployment

Use a dedicated test ISO prepared with an ELF slot (8 MiB in the original workflow). Never patch the original disc image. Stop PCSX2 or OPL before any writes; keep backups locally, not on the PS2 storage device.

## Existing prepared ISO

Only after a successful strict Enhanced build:

```bash
ISO=/mnt/f/KF4/aKF4test.iso
.venv/bin/python tools/iso_slot.py patch "$ISO" build/mod/kfiv.elf
mkdir -p "$HOME/ps2dev/iso_backups"
.venv/bin/python tools/iso_slot.py patch "$ISO" build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
```

For the separate OPL copy, set `ISO=/mnt/opl/DVD/aKF4test.iso` and repeat with a fresh backup directory only when OPL is stopped. The patcher checks ISO9660/UDF extents, writes changed sectors and verifies readback. Without `--apply` it is read-only. An oversized ELF requires a newly prepared test image.

The prepared Enhanced image must also contain the locally generated `menu/quickhud.bin` and the modified Controls menu resource. Subsequent code-only updates (including KF4E v3 and Auto-Loot Gold) require only the ELF patch. Back up the Memory Card before save-format migration.

## New test image

`tools/iso_slot.py prepare build/mod/kfiv.elf PATH_TO_NEW_BOOT_FILE` prepares the reserved boot file for a local MKPS2ISO project. Use your own extracted disc files and XML, then build a separate test ISO with `mkps2iso`. Verify on PCSX2 and hardware before using incremental updates. No original game data or generated images belong in Git.

For an expanded DAT use the [compact ISO rebuild workflow](ISO_REBUILD.md); the fixed-size resource patcher cannot enlarge an archive. See [Resource tools](RESOURCE_TOOLS.md) for QHUD generation.

## Recovery

If a write is interrupted, do not boot. Restore the trusted previous ELF using `patch ISO BACKUP_ELF --recover --apply --backup NEW_BACKUP_PATH`; retain both backups and require successful readback. Recovery does not bypass ISO layout checks. For resource changes see [RESOURCE_TOOLS.md](RESOURCE_TOOLS.md). If both code and resources are updated, do not boot until both writes succeed.
