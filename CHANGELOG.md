# OptiDrive changelog

## v1.2.0-r1

OptiDrive is a fork of [Krzysztof Kania’s Test Drive Enhanced v1.2.0](https://github.com/kylofon/testdrive-enhanced/releases/tag/v1.2.0). That release already included the high-resolution road view, the Windows launcher and the 11 Amiga options. The changes below are specific to OptiDrive, including work adapted from other contributors.

### Launcher

- **About** now links to the OptiDrive repository below Krzysztof Kania’s website, source and support links.
- Each copy saves `settings.ini` beside the launcher. Move the whole folder to keep your options and paths to files inside it. The launcher ignores old settings in AppData.
- **Version and Amiga** puts both presets, the rules and all 11 Amiga options on one tab. Each preset explains what it changes. Switching to PC keeps your Amiga selections for later.
- Switch between **Version and Amiga**, **Graphics** and **Controls** without losing edits. **Apply** saves all three tabs. **Cancel** or Esc discards pending changes.
- **Reset to defaults** restores the PC preset, DOS rules, graphics and controls on all three tabs. **Apply** saves the reset. **Cancel** undoes it. Game paths and scores stay intact.
- **All features** checks all 11 boxes from a partial selection. Click it again to clear them. The **Wide roads** description explains where the extra passing lane appears.

### Game rules and high scores

- Choose **PC** or **Amiga**, then override **Game rules** if you want to mix the features of one version with the scoring of the other. The command-line choices are `--rules dos` and `--rules amiga`.
- DOS keeps the original scoring and requires an average of at least 50 mph at each stop. Amiga uses the scoring formula and stage time limits from the disk. Both use the driving simulation and clock from Test Drive Enhanced and award two extra lives at a qualifying stop.
- DOS keeps your scores in `SCORES`. Amiga uses `SCORES.AMG` in the same DOS game folder. Changing the menus or graphics alone leaves the score table unchanged. Cancelling name entry leaves both files untouched.

### Menus and gas stations

- **Menus and stations** selects the Amiga showroom, gas station and replay menu together. Turning it off keeps the DOS station.
- Fixed a crash after choosing a car in the Amiga showroom. The DOS station now looks up the current car at every stop, including after a replay or a change of car.
- Returning to the Amiga title clears the previous driving frame, even when you skip the intro.

These fixes build on [pillowcloud’s diagnosis and proposed changes](https://github.com/kylofon/testdrive-enhanced/pull/4). They showed how to select the station, match the car to its archive and clear the screen during the transition.

### Traffic

- Fixed Amiga traffic speeds for vehicles going your way. Car types now start at different speeds, the RX-7 speeds up after the first speed sign and the truck slows down on wide roads.

### Optional mouse controls

- Turn on **Game settings → Controls → Mouse controls** or pass `--mouse` for one-button driving, clickable dashboard controls, navigation in both menu styles and an on-screen keyboard for high scores. The existing keyboard editor still works. Mouse controls start off.
- Moving outside the game picture, losing focus or overflowing the input queue clears pending clicks and shifts. An uninterrupted double-click on the road still pauses the drive.

OptiDrive adapts the [mouse controls, high-score keyboard and build improvements](https://github.com/felipe-dos-santos81/testdrive-enhanced/tree/903269eae9fb7368ef0449b84cc165ed7f48c2b1) by [Felipe dos Santos](https://github.com/felipe-dos-santos81). He also contributed the [original Makefile](https://github.com/kylofon/testdrive-enhanced/pull/1) to Test Drive Enhanced. Four of the original mouse commits credit Claude Fable 5.1 as coauthor.

### Builds and compatibility

- One Windows x64 ZIP includes both programs. Open `Test Drive Enhanced.exe` for the launcher or run `testdrive-enhanced.exe` directly. Check **About** for **OptiDrive v1.2.0-r1**.
- The Windows package links SDL3 into the game and wxWidgets into the launcher. You no longer need a separate `SDL3.dll`.
- Added `make rebuild` and lowercase run options, and fixed an Apple Silicon linker warning.
- Cleared two Clang warnings in the Amiga simulation and PC speaker timer. This cleanup left the compiled Windows game unchanged.

### Changes since RC1

#### Safer high-score saves

- If writing, closing or replacing a score file fails, the previous save stays intact. The game shows **SCORE NOT SAVED** and you can keep playing. If it cannot read the existing table, it shows **TABLE UNAVAILABLE** and skips saving.
- Leftover temporary files from interrupted saves no longer block new high scores. The game leaves those files untouched.
- Each row needs its own valid checksum. If a checksum is missing or split across lines, the game keeps the valid scores below it. If the rows are ambiguous, the original file stays untouched.

#### Files, input and rendering

- Windows accepts Unicode game paths. The launcher resolves relative paths and handles trailing separators so later options such as `--rules` reach the game.
- A folder named `TD` no longer hides a valid Amiga disk image. The game ignores blank lines in `CARS.TXT` and keeps the final car name intact if the file lacks a final newline.
- If W accelerates and Shift+W brakes, holding Shift+W applies only the brake. Commands such as Pause require their exact modifiers, so an unmatched shortcut leaves the driving control active.
- The game checks every key binding and Amiga option in a list and reports invalid numeric arguments.
- If you disconnect the active controller, the game can switch to another connected controller without asking you to reconnect it.
- The road renderer copies whole rows when the dashboard mask and screen changes allow it.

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
