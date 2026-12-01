KING'S FIELD IV - PS2 ENHANCED
Experimental fan modification for the original PlayStation 2 game.

ABOUT
Modern dual-analog controls, remappable buttons, adjustable camera sensitivity,
deadzones, response curve, movement acceleration, deceleration and FOV;
run toggle, directional dash and dodge; Quick Slots (8 items, 3 weapons,
3 spell families) with an animated HUD, native quantity font and persistent
assignments; automatic gold rewards for enemies killed by the player.
Chest and map gold, native equipment weight and ordinary gameplay remain intact.

Requires your own original, unmodified USA DVD ISO (SLUS-20318).
Other regions and translated/modified versions are not supported.
Tested in PCSX2; full physical PS2/OPL validation is pending.
Back up your Memory Card before playing. Enhanced saves use KF4E v3;
older Enhanced versions may reset the added settings.

FILES
  KF4E-Install.py   All-in-one installer
  KF4E.xdelta       ELF binary patch (keep beside the installer)
  README.TXT       This guide
No PS2 compiler or game assets need to be downloaded separately.

REQUIREMENTS
Python 3.10+ (3.12 or 3.13 recommended):
  https://www.python.org/downloads/
PS2 DVD tools dumps2iso and mkps2iso (NOT mkpsxiso):
  https://github.com/N4gtan/mkps2iso/releases
XDelta3 command-line program:
  https://github.com/jmacd/xdelta/releases
Python libraries: Pillow 12.3.0 and pycdlib 1.22.0.
Allow several GB of temporary space (roughly 3 times the original ISO size
is a conservative starting point; more may be needed). Use a filesystem
that supports large files. The installer does not overwrite your original ISO.

WINDOWS
1. Extract KF4Enhanced.zip into a folder.
2. Install Python from the link above. Open PowerShell in that folder.
3. Download the Windows releases of mkps2iso and xdelta3. Extract their
   executables (and required DLLs) into the same folder or add their folders
   to PATH. Use the actual xdelta3 executable, not a GUI patcher. If its
   filename is versioned, rename it to xdelta3.exe or use --xdelta3 PATH.
4. Install Python dependencies:
     py -3.13 -m pip install Pillow==12.3.0 pycdlib==1.22.0
5. Create the Enhanced ISO:
     py -3.13 KF4E-Install.py "C:\Games\KFIV.iso" --opl
   For an image retaining the original DVD filler instead:
     py -3.13 KF4E-Install.py "C:\Games\KFIV.iso" --dvd
   Replace -3.13 with your installed compatible Python version if needed.
   If py is unavailable, use python instead (for both commands).

LINUX (Ubuntu/Debian example)
1. Extract KF4Enhanced.zip, open a terminal in that folder.
2. Install Python and xdelta3:
     sudo apt install python3 python3-venv xdelta3
3. Download the Linux build of mkps2iso from the link above and extract
   both tools into the installer folder or a directory in PATH. Make them
   executable if needed:
     chmod +x dumps2iso mkps2iso
4. Create a virtual environment and install dependencies:
     python3 -m venv .venv
     .venv/bin/python -m pip install Pillow==12.3.0 pycdlib==1.22.0
5. Create the Enhanced ISO:
     .venv/bin/python KF4E-Install.py "/path/to/KFIV.iso" --opl
   Or retain the original DVD filler:
     .venv/bin/python KF4E-Install.py "/path/to/KFIV.iso" --dvd
For other distributions use their package manager or the upstream releases.

USAGE
  python KF4E-Install.py SOURCE_ISO [OUTPUT_ISO] [--opl | --dvd]
  python KF4E-Install.py --help
--opl (default) removes named DUMMY files and explicit padding entries.
--dvd retains them, for users preparing an image for DVD media.
If OUTPUT_ISO is omitted, the result is written next to the source as
<source stem>_Enhanced_OPL.iso or <source stem>_Enhanced_DVD.iso.
An explicit output must not already exist. Quote paths containing spaces.
Optional: --dumps2iso PATH --mkps2iso PATH --xdelta3 PATH for custom tool
locations; --patch PATH for a matching patch outside the installer folder;
--work-dir PATH to retain a NEW debug workspace (requires extra disk space).
Otherwise temporary files are removed. Success is reported as RELEASE ISO OK.
The installer extracts the image, verifies and patches the ELF, generates
Controls and QuickHUD from your game's resources, repacks DAT, rebuilds and
verifies the ISO. No manual replacement of files is needed.

DEFAULT GAMEPLAY CONTROLS (new/default Enhanced profile)
  Left analog stick   Move / strafe
  Right analog stick  Look / turn
  R1                  Attack
  R2                  Magic
  L1                  Directional dash / backward dodge when neutral
  L3                  Toggle Run Mode
  Cross               Interact
  Square              Use selected item
  Circle              Inventory / main menu
  D-pad Left          Cycle assigned magic
  D-pad Right         Cycle assigned weapons
  D-pad Down          Cycle assigned items
  Hold D-pad Down     Return to first assigned item
Change gameplay bindings, analog and FOV settings in the native Controls
menu. Existing saves may restore a different profile.

QUICK SLOTS MENU
  Square in main menu       Open Quick Slots
  L1 / R1                   Switch category
  Left / Right              Switch Assigned / Available columns
  Up / Down                 Select entry
  Cross                     Choose / assign / replace / confirm move
  Square (Assigned column)  Remove assignment
  Triangle (Assigned)       Reorder; Up/Down then Cross to confirm
  Circle                    Back / cancel
Assignments and active slots are saved on the Memory Card. Empty consumable
assignments remain available for reacquisition. Quick Slots add no weight.

CREDITS AND LEGAL NOTICE
Unofficial, non-commercial fan modification. Not affiliated with FromSoftware
or the publishers. Original game code, assets and trademarks belong to their
respective rights holders. No complete game executable, original game assets
or game ISO is supplied. Licenses for original project contributions do not
grant rights to the underlying proprietary game content.
Voicedrew11: KFIV decompilation and HolyLand PC port/inspiration:
  https://github.com/Voicedrew11/kfiv-decomp
  https://github.com/Voicedrew11/holyland
TheStolenBattenberg: ToolsForKFIV:
  https://github.com/TheStolenBattenberg/ToolsForKFIV
The installer includes the project's MIT license notice in its source.
