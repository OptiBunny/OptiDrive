# OptiDrive launcher

The [full Windows package](../README.md#how-to-play-on-windows) keeps the original filename `Test Drive Enhanced.exe`. Check **About** for **OptiDrive v1.2.0-r1**. The launcher uses [wxWidgets](https://www.wxwidgets.org/) 3.2 and starts `testdrive-enhanced.exe` with your chosen options.

## The window

The window shows only the game files:

* **Game files**
  * **Folder:** the DOS game's files (default `Game` beside the launcher). Always needed.
  * **Amiga disk** appears when the version or rules are Amiga. Choose the `.adf`, a folder holding it or a
    folder with the disk's files (default `Game Amiga`). Amiga rules and Amiga features need this disk.
  * **Program:** `testdrive-enhanced.exe` (default: beside the launcher).
  * The line below says what was found or what is missing. **Play** stays greyed out until the files are there.
* **Play** starts the game; the launcher stays open.

The main page and the settings pages are the same width (520 DIP, as in the other game launchers); only Key
bindings, with its two columns, is wider (780 DIP). The window's height follows the page.

## Menus

* **File:** **Preferences** (**Always on top** keeps the launcher above other windows) and **Exit**.
* **Game settings:** each item is a page shown in the window in place of the main one, with **Apply** (keeps the
  changes, saves them and goes back) and **Cancel** (or Esc: goes back without changing anything). The items are
  greyed out while a page is open.
  * **Version** selects **PC** or **Amiga** and sets **Game rules** to **DOS** or **Amiga** respectively.
    Change **Game rules** on the same page to choose scoring, qualification and high scores independently of
    the menus and graphics. DOS keeps the existing `SCORES` file. Amiga uses `SCORES.AMG`.
  * **Options** includes **Original keyboard handling** (`--bios-keys`) and **Mouse controls** (`--mouse`).
    Mouse controls are off by default. Turn them on and click **Apply** to steer with the pointer and use the
    left mouse button for driving, menus and high-score entry. The launcher remembers this choice for both
    PC and Amiga.
  * **Graphics:**
    * **Window:** **Window size** (`--scale`) and **Start in full screen** (`--fullscreen`; Alt+Enter switches).
    * **Picture:** **Resolution** (`--res-scale`, 320 x 200 to 2560 x 1600, default 1280 x 800), **Sprite detail**
      (`--sprite-detail`: maximum or by distance) and **Frame rate** (`--frame-rate`, default 60, 0 = as fast as
      possible).
    * **Amiga version** (greyed out unless the version is Amiga): the Amiga features that only change the
      picture, **Amiga dashboards**, **projection**, **sky** and **cliffs** (`--amiga`).
    * **Default** puts everything on the page back.
  * **Amiga features** becomes available after you apply the Amiga version. **All features on this page** checks
    all seven if any are off. Click it again to clear them. The seven are **Amiga intro**, **menu**, **music**, **traffic speed**, **cops**,
    **wide roads** and **road signs**. **Amiga menu** selects the showroom, gas station and replay menu together.
    **Amiga wide roads** adds a passing lane in your direction on parts of the first two stages.
    **Amiga traffic speed** gives each car type its own starting speed. After the first sign the RX-7 runs
    faster than the limit in your direction. The truck slows down on wide sections.
    The other four options are under **Graphics**. Point at an option for a description.
  * **Key bindings:** the driving and game keys, in two groups. Click a key and press the new one ("Press new
    key"; Shift, Ctrl or Alt can be held with it, Esc cancels, **No key** leaves the action without one). Keys are
    the keyboard's places, whatever its layout. A key already used by another action can be moved, leaving that
    one without a key. **Default** puts every key back. The game gets the changed keys with `--keys` and applies
    them while driving; the menus and the name entry keep the game's own keys. The keypad, Home / PgUp / End /
    PgDn, Esc, Enter and Alt+Enter keep their jobs.
* **About:** version, author and links.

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
* `launcher.h`, `launcher.cpp`: the window, its menus, the Game settings pages (Version, Options, Graphics,
  Amiga features, Key bindings), Preferences and About.
* `game.h`, `game.cpp`: the file checks, the Amiga features' list and starting the game.
* `keys.h`, `keys.cpp`: the keys that can be changed, their names and the "Press new key" prompt (the game's own
  list is `src/keybind.c`).
* `settings.h`, `settings.cpp`: `settings.ini`.
* `icon.h`, `icon.cpp`: the app icon, a chequered flag drawn in code. `make_icon.py` (Pillow) writes the same
  drawing to `app.ico` for Explorer.
* `app.rc`, `app.manifest`, `app.ico`, `version.h`: icon, visual styles, DPI awareness, version info.
* `copy_dlls.cmake`: the post-build DLL copy.
* `CMakeLists.txt`: the build, standalone or from the main project.
