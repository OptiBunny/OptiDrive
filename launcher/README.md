# OptiDrive launcher

The [full Windows package](../README.md#how-to-play-on-windows) keeps the original filename `Test Drive Enhanced.exe`. Check **About** for **OptiDrive v1.2.0-r1**. The launcher uses [wxWidgets](https://www.wxwidgets.org/) 3.2 and starts `testdrive-enhanced.exe` with your chosen options.

## The window

The main screen shows the game files and launch controls.

* **Game files**
  * **Folder:** the DOS game's files (default `Game` beside the launcher). Always needed.
  * **Amiga disk** appears when the version or rules are Amiga. Choose the `.adf`, a folder holding it or a
    folder with the disk's files (default `Game Amiga`). Amiga rules and Amiga features need this disk.
  * **Program:** `testdrive-enhanced.exe` (default: beside the launcher).
  * The line below says what was found or what is missing. **Play** stays greyed out until the files are there.
* **Play** starts the game; the launcher stays open.

## Game settings

Use **Game settings** on the main screen or choose a tab from the **Game settings** menu. Switch tabs at any time with a click, Ctrl+Tab or Ctrl+Shift+Tab. **Apply** saves all three tabs and returns to the main screen. **Cancel** or Esc discards edits across all tabs. Closing the launcher without applying also discards pending edits.

### Version and Amiga

- **PC** sets DOS rules and turns off Amiga features. The disabled boxes show your saved choices. **Amiga** sets Amiga rules and restores those choices. All 11 features start selected on a fresh setup. Switching presets leaves graphics quality, controls and key bindings alone.
- **Game rules** overrides the preset for scoring, qualification and high scores. DOS requires a 50 mph average at each stop and uses the existing `SCORES` file. Amiga uses stage time limits and `SCORES.AMG`.
- **All features** selects every Amiga option when only some are checked. Click it again to clear them. Changing the features leaves **Game rules** alone.
- **Menus and sound** covers the intro, menus and music. **Menus and stations** changes the showroom, gas station and replay menu together.
- **Driving** covers traffic speeds, police, wide roads and signs. Wide roads add a passing lane on parts of the first two stages.
- **Graphics** in the Amiga features group changes the dashboards, road projection, sky and cliffs. Point at any checkbox for details.

### Graphics

Change the window size and startup fullscreen setting, or adjust the resolution, sprite detail and frame rate. **Reset graphics** restores the display defaults and leaves the Amiga selections alone. Alt+Enter toggles fullscreen during play.

### Controls

**Mouse controls** and **Original keyboard handling** are optional. Both start off. Click a key to edit a binding, then press the new key or choose **No key**. Esc cancels key capture. When a key is already in use, the launcher asks before moving it. **Reset keys** restores the default bindings. The fixed shortcuts, menus and name entry keep their own keys.

## Other menus

**File** contains **Preferences** and **Exit**. In Preferences, **Always on top** keeps the launcher above other windows. **About** shows the version, author and links.

On Windows, OptiDrive and Test Drive Enhanced share `%APPDATA%\Test Drive Enhanced\settings.ini`. Close both
launchers before backing up or restoring this file. On Linux, settings live in `~/.config/test-drive-enhanced`
by default. Default paths follow the launcher when you move it. Check any custom paths before clicking **Play**.

## Building

Needs CMake 3.24, a C++17 compiler and wxWidgets 3.2 (MSYS2 `mingw64`: `mingw-w64-x86_64-wxwidgets3.2-msw`;
Debian and Ubuntu: `libwxgtk3.2-dev`). The main build makes it beside `testdrive-enhanced.exe` when wxWidgets is
found (`-DTDE_LAUNCHER=OFF` leaves it out). It also builds on its own (`cmake -S launcher -B launcher/build -G
Ninja`); then choose the program in the window or copy the launcher next to it.

In the full Windows ZIP, the launcher links wxWidgets statically and the game links SDL3 statically.
If you build against shared wxWidgets libraries on Windows, keep the DLLs copied by `copy_dlls.cmake` beside the launcher.

## Files

* `app.cpp`: the wxWidgets application.
* `launcher.h`, `launcher.cpp`: the window, its menus, the three Game settings tabs, Preferences and About.
* `game.h`, `game.cpp`: the file checks, the Amiga features' list and starting the game.
* `keys.h`, `keys.cpp`: the keys that can be changed, their names and the "Press new key" prompt (the game's own
  list is `src/keybind.c`).
* `settings.h`, `settings.cpp`: `settings.ini`.
* `icon.h`, `icon.cpp`: the app icon, a chequered flag drawn in code. `make_icon.py` (Pillow) writes the same
  drawing to `app.ico` for Explorer.
* `app.rc`, `app.manifest`, `app.ico`, `version.h`: icon, visual styles, DPI awareness, version info.
* `copy_dlls.cmake`: the post-build DLL copy.
* `CMakeLists.txt`: the build, standalone or from the main project.
