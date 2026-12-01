# Public Release ISO Builder v1

Build an Enhanced ISO locally from an original USA King's Field IV DVD image
(SLUS-20318). No PS2 compiler, decompilation tree, frozen baseline, original game
executable, generated art or complete game image is distributed by the builder.

## Requirements

- Python 3.10+ and `python -m pip install -r requirements-release.txt` (Pillow,
  pycdlib; use the tested versions).
- `dumps2iso` and `mkps2iso` from [N4gtan/mkps2iso](https://github.com/N4gtan/mkps2iso).
  These are the PS2 DVD tools, not the PS1 `dumpsxiso`/`mkpsxiso` tools.
- `xdelta3` and the matching `KFIV_Enhanced.xdelta` release patch.
- A lawfully obtained original USA DVD image. A whole-disc SHA-256 match is not
  mandatory, but the extracted retail ELF must exactly match the manifest;
  the original menu TMX and required model set must also pass validation.
  Translated/modified executables and unsupported resource formats are not supported.
- Enough free disk space for an ISO working copy, extracted contents, a new DAT
  and a rebuilt ISO. The default workspace is on the output drive. Allow several
  GB (roughly two to three image sizes, depending on DUMMY size and filesystem).

Put the patch at `release/KFIV_Enhanced.xdelta` or pass its path via `--patch`.
The included `config/release/elf.json` identifies the verified compact target
(3,505,684 bytes; no development-slot padding). The supplied XDelta must match
this exact manifest. Update both together for future releases.

## Build

```sh
python tools/build_release_iso.py original.iso enhanced-opl.iso --opl
python tools/build_release_iso.py original.iso enhanced-dvd.iso --dvd
```

Explicit paths (works with spaces):

```sh
python tools/build_release_iso.py "King's Field IV.iso" "KFIV Enhanced.iso" --opl \
    --patch /path/to/KFIV_Enhanced.xdelta \
    --dumps2iso /path/to/dumps2iso --mkps2iso /path/to/mkps2iso --xdelta3 /path/to/xdelta3 \
    --work-dir /path/to/new-debug-workspace
```

On Windows use `py -3` or `python` and paths to the corresponding `.exe`
programs. Use a single command line or the shell's own line continuation syntax.
The builder never overwrites an existing output or modifies the input ISO.
By default temporary files are cleaned up on completion/failure. `--work-dir`
retains the extracted files, generated resources and XML for debugging; it must
be a new directory. The final ISO is published only after readback checks.

## Pipeline

1. Copy the input into a private workspace and invoke `dumps2iso source.iso`
   with its documented default extraction behavior. Locate the generated XML
   and extracted USA disc root, then remove the staged ISO copy.
2. Process the original XML. OPL mode removes explicit `<dummy>` elements and
   conventional named `DUMMY`, `DUMMY.BIN`, `DUMMY1.DAT`, etc. files. DVD mode
   preserves them. All other names, dates, order and disc metadata are retained.
   No DUMMY content is fabricated. This is a layout choice, not a guarantee of
   compatibility with every OPL version or physical DVD boot method.
3. Check retail ELF size/SHA-256, decode XDelta, check target size/SHA-256, then
   replace the ELF inside the extracted working tree only.
4. Read the original DAT TOC and extract exactly `menu/menu.tmx`, the 404
   `menu/select2/iNNNN.mod` and 91 `menu/select/mNNNN.mod` billboard resources.
   Generate the Controls title using raster letters and the original palette;
   patch TMX block 18 with unchanged file size. Generate the 32x32 PSMT8 QHUD
   tile resource with 495 IDs, 268 unique tiles and 227 aliases. Quantization is
   performed before compaction using the original 1024x512 canvas.
5. Create the new DAT in one streaming pass. Replace the same-size menu payload,
   append `menu/quickhud.bin` in a verified free TOC record and align its payload
   to 0x8000. Preserve every other original byte, original entry order and file
   offsets. Read back the full unchanged spans and both new resources before
   replacing the working DAT.
6. Run `mkps2iso enhanced-project.xml`. Verify every retained file's size and
   SHA-256 through both ISO9660 and UDF, and verify removed named DUMMY files are
   absent. Publish the result without an 8 MiB ELF slot.

## Independent tools

```sh
python tools/kf4_release_resources.py extract original.dat extracted
python tools/kf4_release_resources.py generate extracted overlay
python tools/kf4_release_resources.py repack original.dat overlay enhanced.dat
# or do all three steps together:
python tools/kf4_release_resources.py build original.dat enhanced.dat --work-dir resource-work

python tools/kf4_release_xml.py original.xml opl.xml --files extracted-disc --opl
python tools/kf4_release_xml.py original.xml dvd.xml --files extracted-disc --dvd
```

These tools require new output paths. The original XML, DAT and extracted source
resources are not modified. The standalone repack command expects the generated
same-size TMX and QHUD overlay (the full build validates the original TMX).

## Tests

```sh
python tests/regression/test_public_release_builder.py
```

Optional supplied retail fixtures (not included in the repository):

```sh
python tests/regression/test_public_release_builder.py \
    --menu /path/to/original/menu.tmx --models /path/to/extracted-resources \
    --reference-qhud /path/to/previous/quickhud.bin
```

Host tests cover untouched DAT bytes and nonzero padding, TOC capacity, QHUD CRC,
XML OPL/DVD selection, ELF hash guards and pipeline ordering with mocked external
commands. The optional test builds a synthetic DAT with actual retail menu and
495 model payloads. The new atlas has the same lookup table as the tested atlas,
but quantization can differ; Pillow 12.3.0 was used in development. It passes
existing QuickHUD C host tests; visual/runtime confirmation is still required.

The developer has since reported a successful real automatic ISO build and
PCSX2 gameplay test, including the newly generated resources. Full native PS2
and DVD-mode testing is still pending.

## Public archive (maintainer)

Generate the three-file release from the same tested tools and the matching
XDelta, after checking the exact original/target ELF hashes:

```sh
python tools/package_public_release.py \
    --retail baserom/us/SLUS_203.18 \
    --patch /path/to/KFIV_Enhanced.xdelta \
    --output /path/to/KF4Enhanced.zip
```

The archive contains exactly `KF4E-Install.py`, `KF4E.xdelta`, `README.TXT`.
The script embeds the tested Python helper modules and the ELF manifest;
there are no extra project files or game assets. It locates the patch beside
itself and searches for external tools on PATH or beside itself. OPL is the
default mode, DVD is explicit, and the output path is optional. The generated
installer is not a separate source of truth: edit the maintained modules or
packaging adapter and regenerate the archive. Python libraries and external
executables are still installed by the user, as documented in README.TXT.

Keep the original game and complete executables private. Review patch contents
and applicable licenses before publishing. See the repository's Installation
section and the release README for end-user instructions.
