KF IV Enhanced — Quick Weapon Serial Diagnostics v2 (PCSX2 only)
Install OVER Quick Weapon Diagnostics v1. python tools/install_quick_weapon_serial_v2.py apply.
Native EE kprintf replaces libc printf only for QW diagnostics; host uses printf. No gameplay changes. No save or resource changes.
Rebuild --extended, patch local ISO, cold boot, load normal memory-card save. Enable EE console and file logging. Expect QW SERIAL V2 session-reset on session reset. Capture QW lines for two reserve assignments, 4-5 Left taps, then reserve removal. No PS2 deployment: serial output may affect timing or block on hardware. Target linking/serial output not verified here.
Revert: python tools/install_quick_weapon_serial_v2.py clear; rebuild and patch ISO. To remove all diagnostic code, then clear Quick Weapon Diagnostics v1.
