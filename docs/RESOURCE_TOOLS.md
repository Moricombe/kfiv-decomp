# Resource tools

All commands run from the repository root using `.venv/bin/python`. Use only locally supplied original game resources. Never commit DAT, TMX, extracted textures or diagnostic previews. TMX and title tools require Pillow; the ISO tools require PyCdlib with the public `get_file_byte_extents` API. Pillow is not currently listed in the archived requirements; install it in the local environment when needed.

## DAT repacking

```bash
.venv/bin/python tools/kf4_dat_pack.py ORIGINAL.DAT EXTRACTED NEW.DAT
.venv/bin/python tools/kf4_dat_pack.py ORIGINAL.DAT OVERLAY NEW.DAT --overlay --dry-run
```

Use the original DAT as a read-only template. Output must be new and outside the input folder. Overlay replaces known paths only. Default layout preserves allocation sizes (0x8000-byte blocks); `--relayout` permits changed allocations only for supported contiguous layouts. Remove `--dry-run` to produce the overlay archive. For a full unchanged roundtrip verify with `cmp` and `sha256sum`. No ISO modification occurs.

### Append new members (v2)

```bash
.venv/bin/python tools/kf4_dat_pack.py ORIGINAL.DAT OVERLAY NEW.DAT --append menu/quickhud.bin --dry-run
```

Remove `--dry-run` to write the archive. Repeat `--append PATH` for multiple new members. This mode is separate from `--overlay` and `--relayout`. It requires zero-filled space for the new TOC records within the original 128 KiB runtime buffer and before the first payload. Existing names (case-insensitive), unsafe paths, empty inputs and 32-bit overflow are rejected. Existing member records, offsets, payloads and padding are preserved; the original archive is read-only. The output is verified against the source and new payloads. An expanded DAT needs separate ISO/UDF deployment validation; do not use the fixed-size ISO patcher to expand it.

## QuickHUD resource

```bash
.venv/bin/python tools/kf4_quickhud_pack.py COMPACT_ATLAS OVERLAY/menu/quickhud.bin
.venv/bin/python tools/kf4_dat_pack.py ORIGINAL.DAT OVERLAY NEW.DAT --append menu/quickhud.bin
```

The compact atlas is locally generated from original sprite assets and contains `atlas.json`, `tiles8.bin` and `clut8.bin` at its root (directory or ZIP). The packer does not overwrite existing output. QHUD v1 has a 64-byte header, sorted item/magic model-ID lookup, shared PSMT8 CLUT at offset 2048 and 32×32 tile payloads at offset 4096. The tested resource contains 495 IDs and 268 unique tiles; 278,528 bytes total. The runtime validates the structure and reads selected sectors; it does not calculate the full-file CRC. Use the [compact ISO rebuild](ISO_REBUILD.md) to deploy an expanded DAT. The original font is read from existing runtime game data; no generated digit resource is needed. Keep all extracted artwork and generated binary resources local.

## Controls title and TMX

```bash
.venv/bin/python tools/kf4_tmx.py list ORIGINAL.tmx
.venv/bin/python tools/kf4_tmx.py roundtrip ORIGINAL.tmx
.venv/bin/python tools/kf4_tmx.py export ORIGINAL.tmx 18 Controls-original.png
.venv/bin/python tools/make_controls_title.py ORIGINAL.tmx Controls.png
.venv/bin/python tools/kf4_tmx.py import ORIGINAL.tmx 18 Controls.png NEW.tmx
```

Index 18 is the documented USA Controls title workflow. Preserve palette mode P, dimensions and indices. `--replace-palette` is optional and alpha conversion is not lossless. Use new output paths. The title generator checks the original input version.

## Incremental resource deployment

```bash
.venv/bin/python tools/kf4_iso_resource.py TEST.iso ORIGINAL.DAT menu/menu.tmx NEW.tmx
.venv/bin/python tools/kf4_iso_resource.py TEST.iso ORIGINAL.DAT menu/menu.tmx NEW.tmx --apply --backup NEW_BACKUP.tmx
```

Stop the game first. Only same-size members up to 16 MiB are supported; TOC and ISO/UDF extents must match. Use `--expect CURRENT.tmx` when replacing a previously modified member. To restore, use the trusted original member as replacement and the known current member with `--expect`; always use a fresh backup path. Do not boot after interrupted writes until verified recovery. See [DEPLOYMENT.md](DEPLOYMENT.md).

## Read-only diagnostics

```bash
.venv/bin/python tools/inspect_native_menu.py ORIGINAL.DAT LOCAL_REPORT_DIR
.venv/bin/python tools/inspect_controls_parts.py ORIGINAL.DAT
```

Previews are not exact GS rendering and must remain local.
