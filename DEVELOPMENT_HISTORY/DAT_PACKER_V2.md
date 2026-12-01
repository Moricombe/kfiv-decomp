# DAT Packer v2 — append support

Added explicit repeatable `--append PATH` mode to the existing USA template-based DAT packer. `File_LoadArchiveToc` reads 0x20000 bytes; `KF_File_Open` scans 64-byte records by case-insensitive name. Append preserves original record offsets and all original bytes except the total/count fields and verified zero TOC slots. New payloads are aligned to 0x8000. Output is read back and compared; failed writes are removed. Original replacement modes are unchanged.

Synthetic regression: original roundtrip, replacements, relayout, multi-member append, dry run, preservation and rejection cases passed. Original retail DAT and ISO/UDF integration remain to be tested. No game source or ELF changes.
