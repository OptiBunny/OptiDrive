# OptiDrive changelog

## v1.2.0-r1

OptiDrive builds on [Krzysztof Kania’s Test Drive Enhanced v1.2.0](https://github.com/kylofon/testdrive-enhanced/releases/tag/v1.2.0), which already included the high-resolution road view, Windows launcher and 11 Amiga options.

### Game rules and high scores

- **Game rules** lets you choose how the game scores a drive, what qualifies you for the next stage and which high scores you see. The **PC** and **Amiga** presets select matching rules. You can then change the rules independently of the menus, graphics and other features.
- **DOS** keeps the original scoring and requires an average of at least 50 mph at each of the four gas stations.
- **Amiga** uses the scoring formula and stage time limits from the disk. Arriving exactly at the time limit qualifies.
- Both rulesets retain the driving simulation and clock from Test Drive Enhanced. Qualifying earns two extra lives. The final stage ends at the dealership and counts toward your score without another qualification check.
- DOS keeps your existing `SCORES` file. Amiga uses `SCORES.AMG` in the same DOS game folder. Changing the menus or graphics leaves your scores alone. Cancelling name entry leaves both files untouched.
- The command line accepts `--rules dos` and `--rules amiga`. By default, enabling Amiga features selects Amiga rules. Supplying a disk path alone keeps DOS rules.

### Amiga menus, gas stations and traffic

- Fixed a crash after choosing a car in the Amiga showroom. **Menus and stations** selects the Amiga showroom, gas station and replay menu together. Turning it off keeps the DOS screens. Cars without an Amiga counterpart use the DOS station.
- The DOS station loads the current car’s archive at every stop, including after a replay or a change of car.
- Returning to the Amiga title clears the previous driving frame even if you skip the intro.
- Corrected the speeds of Amiga traffic travelling in your direction. Vehicles start at different speeds, the RX-7 drives 25% above the limit after the first sign and the truck slows down on wide roads.

The menu and station fixes build on [pillowcloud’s diagnosis and proposed changes](https://github.com/kylofon/testdrive-enhanced/pull/4) for station selection, car archive lookup and screen clearing.

### Launcher and portable settings

- **Version and Amiga** brings both presets, the rules and all 11 Amiga options onto one tab. Switching to PC remembers your Amiga choices. **All features** checks all 11 options even when some are already selected. Click it again to clear them.
- Updated the descriptions of the presets, scoring rules, traffic speeds, the passing lane on the first two stages and the Amiga disk requirement.
- Switch between **Version and Amiga**, **Graphics** and **Controls** with a click, Ctrl+Tab or Ctrl+Shift+Tab without losing edits. **Apply** saves all three tabs together. **Cancel** or Esc discards pending edits.
- **Reset to defaults** restores the PC preset, DOS rules, graphics and controls across all three tabs. It keeps file paths, launcher preferences and scores. Select **Apply** to save the reset or **Cancel** to undo it.
- Each copy saves `settings.ini` beside the launcher. A fresh copy starts with defaults and leaves AppData settings untouched. If the folder is read-only, the launcher warns you and keeps your changes for the current session.
- Moving the whole folder preserves paths to programs, game folders and disk images inside it. External paths keep pointing to their original locations. Relative paths resolve from the launcher folder even when you start from a shortcut. Folder names can include literal dollar signs.
- **About** shows **OptiDrive v1.2.0-r1** and adds the [OptiDrive repository](https://github.com/OptiBunny/OptiDrive) below Krzysztof Kania’s website, source and support links. His credit and all three links remain in place.

### Optional mouse controls

- Enable **Game settings → Controls → Mouse controls** or pass `--mouse` for one-button driving. Mouse controls start off.
- Move the pointer to steer, hold the left button on the road to accelerate, double-click to pause and click to resume. Dashboard controls cover braking, steering, shifting, gear display, sound and quitting.
- Navigate DOS and Amiga menus, select a car and choose whether to replay with the mouse. Hover highlights show the active control. The score screen keeps the results visible beside the buttons.
- The on-screen keyboard lets you enter, edit, save or cancel a high-score name. Both cursor arrows appear even when the DOS font lacks one. The original keyboard editor still works.
- While holding a driving key, you can still click **SND** to toggle sound or double-click the road to pause. Moving outside the game picture, losing focus or overflowing the input queue clears pending clicks and shifts. The next click starts a new gesture.

OptiDrive adapts the [mouse controls, high-score keyboard and build improvements](https://github.com/felipe-dos-santos81/testdrive-enhanced/tree/903269eae9fb7368ef0449b84cc165ed7f48c2b1) by [Felipe dos Santos](https://github.com/felipe-dos-santos81). He also contributed the [original Makefile](https://github.com/kylofon/testdrive-enhanced/pull/1) to Test Drive Enhanced. Four of the original mouse commits credit Claude Fable 5.1 as coauthor.

### Safer high-score saves

- Both rulesets finish writing and closing the new score table before replacing the old one. If a write, close or replacement fails, the previous save stays intact. The game shows **SCORE NOT SAVED** and lets you keep playing.
- Temporary files left by repeated interruptions no longer block new saves. The game leaves those files untouched.
- Each score needs its own complete checksum. A missing, split or overlong checksum no longer displaces valid scores below the damaged row. If the game cannot read the complete file or tell the records apart, it shows **TABLE UNAVAILABLE** and skips saving.

### Controls, files and rendering

- More specific driving shortcuts take priority. If W accelerates and Shift+W brakes, Shift+W applies only the brake. Commands such as Pause require their exact modifiers, so an unmatched shortcut leaves the driving control active.
- If the active gamepad disconnects, the game can switch to another connected controller without asking you to reconnect it.
- Windows accepts Unicode game paths. The launcher handles trailing separators so later options such as `--rules` reach the game.
- A folder named `TD` no longer hides a valid Amiga disk image. The game handles DOS line endings and end-of-file markers, skips blank lines in `CARS.TXT` and keeps the final car name intact without a trailing newline.
- The game checks every key binding and Amiga option in a list and rejects invalid numeric arguments. A missing path can no longer consume the next option, including `--check`.
- The road renderer copies entire rows when the dashboard mask and screen changes allow it.

### Windows package and documentation

- One Windows x64 download, `OptiDrive-v1.2.0-r1-win64.zip`, includes both programs. Open `Test Drive Enhanced.exe` for the launcher or run `testdrive-enhanced.exe` directly. Mouse controls remain optional either way.
- The ZIP, extracted folder and SHA-256 checksum file use the same OptiDrive version. The package includes installation instructions, license notices and checksums for the files inside.
- The README and `INSTALL.txt` walk you through **Extract All**, copying the DOS files, adding an optional Amiga disk and opening the launcher in File Explorer. The guide distinguishes the two programs even when Windows hides file extensions.
- Reorganized the launcher and engine guides and moved command-line examples into the technical reference. Clarified the fork’s origins, how to qualify at gas stations, how to back up scores and recover from save errors, and how to report security issues privately.
- Expanded package checks for original game data, personal paths and missing notices. Source exclusions also cover game files in custom folders and interrupted score saves.

### Build improvements

- The Windows package links SDL3 into the game and wxWidgets into the launcher. A separate `SDL3.dll` is no longer needed.
- Fresh Windows CMake builds default to static SDL3. Use `-DTDE_STATIC_SDL=OFF` for the SDK default. Other platforms keep the SDK default, and existing builds keep their cached choice.
- Added `make rebuild` and lowercase run options, and fixed an Apple Silicon linker warning.
- Cleared Clang warnings in the Amiga driving simulation and PC speaker timer without changing the compiled Windows game.

---

The entries below describe the upstream Test Drive Enhanced releases.

## v1.2.0

- Launcher: the window shows only the game files and Play; Version, Options, Graphics, Amiga features and Key bindings are pages of the Game settings menu, each with Apply and Cancel.
- Launcher: the Amiga dashboards, projection, sky and cliffs are on the Graphics page.

## v1.1.0

- Launcher (`Test Drive Enhanced.exe`): the version (PC or Amiga), the game folders and the options, with menus
  (File > Preferences with Always on top, Game settings, About), Game settings > Graphics and Game settings > Key
  Bindings.
- Amiga features (`--amiga`, `--amiga-disk`), each on its own or all together: the Amiga intro, menu, dashboards,
  music, projection, sky, cliffs, traffic speed, cops, wide roads and road signs. They need the Amiga disk.
- Key bindings while driving (`--keys`).
- `--fullscreen`.
- Developer aids: `TD_ENH_DEMO=1` (straight to an attract-mode drive), `TD_ENH_STAGE=n`, `TD_ENH_UNIT=n` (start
  stage n, n units in) and `TD_ENH_SHOT=<folder>` (the shown frame once a second as BMP).

### Fixes

- The stage clock stops at 45:30. Left running for many hours, it used to overflow and could end the stage
  early ([#3](https://github.com/kylofon/testdrive-enhanced/issues/3)).

## v1.0.4

- The speedometer needle follows the car past 160 mph. The Countach and Testarossa reach about 172 and 175 mph,
  but the original stopped their needles at 160.

## v1.0.3

- Increased framerate for smooth gameplay.
- Cars, signs, poles, roadside pieces and hazards always use their largest, most detailed sprite.
- Far sprites no longer sparkle as they are scaled down.
- Test Drive II's distance and time readout in the top right replaces the stage clock.
- Minor scenery and police adjustments.

### Parameters

- `--sprite-detail max|auto`: sprite sizes, the most detailed everywhere (default) or chosen by distance.
- `TD_ENH_STATS=1`: render and overlay times on stderr every 300 frames.

## v1.0.2

- `--check` no longer opens an error box when `TDEGA.EXE` cannot be loaded. The reason goes to the console
  and the exit status is 1, so scripts and `make check` no longer wait for a click.
- Building: a `Makefile` wraps the CMake build (`make build`, `make check`, `make run`, ...). Contributed by
  @felipe-dos-santos81.
- README: step-by-step "How to play" instructions for Windows at the top.
- The zip now includes the SDL3 and libiconv licences.

## v1.0.1

- Smoother horizon: the valley floor and the foot of the mountains now meet at the same haze level, so the
  bright mist band between them is gone. The mist builds up gradually towards the horizon and thins out
  evenly a few rows up the mountains.

## v0.1.0

- First release: enhanced renderer on the faithful Test Drive engine, higher-resolution road view, sprite
  detail levels.
