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
