KF IV Enhanced — Quick Weapon Diagnostics v1 (temporary)
Install over Quick Weapon Cycle v1: python tools/install_quick_weapon_diag_v1.py apply.
Use PCSX2 EE console output (program log). Restart from a normal save, not save state.
Assign two reserves, cycle with physical Left including release, then try removing a reserve and adding another. Capture QW lines. IDs are absolute inventory IDs; sel is zero-based; loaded is native model ID plus 150.
Veto codes: 1 quick_allowed, 2 pause/magic request, 3 attack/idle timer, 4 airborne/damage, 5 model mismatch/weapon index, 6 map load, 7 file lock, 8 entity loading, 9 sound loading. Rejected input and unavailable slots have separate messages.
No balance or loading restrictions changed. Diagnostic prints can affect timing; this is not a release build. Extra defensive range guards reject invalid ring indices. Host tests cover three complete wraps and menu edits, but target problem not reproduced. EE compile and console output unverified.
Revert: python tools/install_quick_weapon_diag_v1.py clear. Rebuild and patch ISO after revert.
