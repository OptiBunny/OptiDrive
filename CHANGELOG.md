# OptiDrive changelog

## v1.2.0-r1

OptiDrive is a fork of [Krzysztof Kania’s Test Drive Enhanced v1.2.0](https://github.com/kylofon/testdrive-enhanced/releases/tag/v1.2.0).

### Game rules

- Choose DOS or Amiga scoring, qualification and high scores independently of the menus and graphics. **Game rules** also works from the command line (`--rules dos` or `--rules amiga`).
- DOS requires an average of at least 50 mph at each of the four gas stations. Amiga uses the disk’s scoring formula and time limits. Reaching a station exactly on time qualifies.
- Both retain the driving simulation and clock from Test Drive Enhanced. Qualifying earns two extra lives. The final stage counts toward your score without another check.

### Amiga menus, stations and traffic

- **Menus and stations** now shows the Amiga gas station for all five original cars.
- The showroom and gas station prefer an exact car name when custom entries share a prefix. Short DOS names such as `counta` still match their Amiga counterparts.
- DOS stations now load the current car at every stop. This fixes a crash after using the Amiga showroom and incorrect car artwork on replay.
- Skipping the Amiga intro no longer leaves the road visible behind the menu.
- Leave the Amiga replay menu idle and the showroom cycles through the cars every nine seconds. Returning to the showroom reuses the loaded car list.
- Restored vehicle-specific starting speeds for Amiga traffic travelling in your direction. The RX-7 exceeds the limit after the first sign and the truck slows down on wide roads.

The menu and station fixes build on [pillowcloud’s diagnosis and proposed changes](https://github.com/kylofon/testdrive-enhanced/pull/4).

### CRT shaders on Windows

- Choose **High Res** or **Low Res** in **Game settings → Graphics**. **Clean** keeps colours distinct. **Dirty** blends neighbouring colours. All four [Retro Crisis DOS Flat presets](https://github.com/RetroCrisis/Retro-Crisis-GDV-NTSC/releases/tag/20260927) start disabled.
- Press **F12** in menus or while driving to cycle through **Off → High Res – Clean → High Res – Dirty → Low Res – Clean → Low Res – Dirty → Off**. The name appears briefly. Your saved choice stays the same. A driving control assigned to F12 takes priority while driving.
- The effect covers DOS and Amiga screens. It selects 1080p, 1440p or 4K tuning as the picture size changes. If Direct3D 11 cannot run it, you can still play with the normal picture.
- The presets build on work by guest(r), Dr. Venom, Themaister and other [shader contributors](https://github.com/libretro/slang-shaders/tree/3f4b8a3570d77de3f954effe053f62e855350885/crt/shaders/guest). OptiDrive supplies its own NTSC signal stages. The Windows ZIP includes shader credits, the GPLv3 license and directions to the matching source.

### Launcher

- **Version and Amiga** brings both presets, game rules and all 11 Amiga options together. Each preset selects matching rules. Switching to PC preserves your Amiga choices.
- Switch tabs without losing edits. **Apply**, **Cancel** and **Reset to defaults** cover all three tabs. Reset preserves paths, launcher preferences and scores.
- Fixed **All features** when only some options were checked. Clarified the presets, traffic, passing lanes and disk requirements.
- Cancelling a key reassignment leaves every previous binding intact, even when several controls share the key.
- The launcher recognises mixed-case disk extensions such as `.AdF` on case-sensitive drives.
- **About** shows the [OptiDrive](https://github.com/OptiBunny/OptiDrive) version and repository alongside Kania’s name and links.

### Portable settings

- Each copy saves `settings.ini` beside the launcher and leaves AppData untouched. If saving fails, the launcher warns you and keeps your changes for the session.
- Moving the folder preserves paths to files inside it. Fixed path handling for shortcuts, Unicode, dollar signs and trailing separators.
- If a saved key code is invalid, the launcher uses that control’s default so the game can start.
- The launcher adjusts a saved window position to keep the controls on screen after a display change.

### Optional mouse controls

- **Mouse controls** (`--mouse`) are off by default. They add one-button driving, clickable dashboard controls, hover highlights and navigation in both menu styles.
- Enter high scores with the original editor or the new on-screen keyboard. Both cursor arrows display correctly.
- You can toggle sound or double-click to pause while holding a driving key.
- Holding **Quit** for 600 milliseconds works even when you release it between input checks.
- Leaving the game area, losing focus or overflowing the input queue clears pending clicks and shifts.

OptiDrive adapts [mouse controls, the score keyboard and build improvements](https://github.com/felipe-dos-santos81/testdrive-enhanced/tree/903269eae9fb7368ef0449b84cc165ed7f48c2b1) by [Felipe dos Santos](https://github.com/felipe-dos-santos81), who also contributed the [original Makefile](https://github.com/kylofon/testdrive-enhanced/pull/1). Four mouse commits credit Claude Fable 5.1 as coauthor.

### High scores

- DOS keeps `SCORES`. Amiga uses `SCORES.AMG`. Cancelling name entry leaves both files unchanged.
- Blank names and unfinished entries that time out no longer replace a driver. Viewing the table with a zero score no longer prompts for a name.
- Failed saves preserve the previous table and show **SCORE NOT SAVED**. Temporary files left by interruptions no longer block new saves.
- Damaged checksums no longer displace valid scores. If the game cannot safely read the table, it shows **TABLE UNAVAILABLE** and skips saving.
- An unexpected end marker inside a score file blocks saving. Imported scores still display if a car logo is missing.

### Controls, files and rendering

- Specific driving shortcuts take priority, so Shift+W can brake without triggering W. Commands such as Pause require their exact modifiers.
- Taps and held controls use the same bindings. Extra modifiers no longer restore a reassigned default, and keyboard repeats no longer dismiss Pause.
- Another connected gamepad can take over after a disconnect.
- A folder named `TD` no longer hides the Amiga disk. The game handles DOS line endings, blank lines and missing final newlines in `CARS.TXT`.
- The game checks every key binding and Amiga option. It rejects unmapped key codes, invalid numbers and missing path arguments. A key code of zero still clears a binding.
- Amiga car lists support Windows line endings and a final name without a newline. Incomplete lists stop with an error.
- Fixed a burst of clock ticks after about four hours and 18 minutes of continuous play.
- The renderer copies whole rows, keeps one copy of each scaled EGA row and skips scenery hidden by the road. It also averages pixels faster at every scale.
- Amiga screens reuse low-resolution pixels and skip background pixels hidden by sprites. The road renderer does less work on clouds and mountains. It retries on the next frame if it runs out of memory for mist.

### Windows package and builds

- One Windows x64 ZIP includes the game, launcher, instructions, licenses and checksums. Windows builds default to static SDL3. The ZIP needs no separate `SDL3.dll` or wxWidgets DLLs.
- Separated Windows setup (**Extract All**, game folders and hidden extensions) from the command-line reference. Expanded checks for game data, personal files and missing notices.
- Added `make rebuild` and lowercase run options. Fixed Clang warnings and an Apple Silicon linker warning.
- Windows release builds omit debugging records from the game executable. The packager verifies the ZIP and checksum before placing them in the output folder.
- The packager checks for local paths in documentation and programs, including redirected folders, network shares and UTF-16 text.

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
