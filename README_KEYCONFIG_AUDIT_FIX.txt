Apply from the repository root after Key Config v2:
.venv/bin/python tools/install_keyconfig_audit_fix.py
./build_mod.sh build --extended
Do not re-init or reapply the old Key Config installer. The exact data exceptions are recorded in address-audit.txt. Three unaligned entries have unverified data type. All other existing audit checks remain. No game source changes.
