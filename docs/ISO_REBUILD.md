# Compact ISO rebuild

Requires the project Python environment (PyCdlib) and mkps2iso on PATH.
Use a native Linux executable in WSL. The supplied compact XML lists the
original game files without DUMMY entries; order and timestamps are preserved.

```sh
.venv/bin/python tools/kf4_iso_build.py \
    /mnt/f/KF4/aKF4test.ISO /mnt/f/KF4/KF4_ENHANCED.DAT \
    /mnt/f/KF4/aKF4hud.ISO
```

The builder extracts only the XML-listed files from ISO9660 and checks their
UDF counterparts, replaces data/kf4.dat, builds a new hybrid image with
mkps2iso, then verifies every listed file in both filesystem views by size
and SHA-256. It preserves the input executable exactly, including any
existing 8 MiB padding. No executable patching or reservation is performed.
Use the existing iso_slot.py tool for later development ELF updates.

The input image and replacement DAT are read-only. The output must not exist.
Temporary files are staged beside the output and removed after the run.
Allow free space for extracted files and two copies of the output image.
Pass --xml for another supported single-layer layout and --mkps2iso for an
explicit builder executable. Custom XML with source overrides is unsupported.
This tool does not generate release deltas or guarantee boot compatibility;
verify the first rebuilt image in PCSX2 and on the target console.
