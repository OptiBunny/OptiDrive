# OptiDrive changelog

## v1.2.0-r1

### Changes since RC1

- Both score tables keep the previous save if writing, closing or replacing the new file fails. The score screen shows **SCORE NOT SAVED** and you can keep playing. Each row needs its own valid checksum. If an existing table cannot be read, the game shows **TABLE UNAVAILABLE** and skips saving.
- After repeated interruptions, leftover temporary files no longer block new high scores from being saved. The game leaves those files untouched.
- If a checksum is missing or split across lines, the game keeps the valid scores below it. If damage makes the rows ambiguous, it leaves the file untouched.
- Windows accepts game folders with Unicode names. The updated launcher resolves relative paths and keeps a trailing separator from swallowing later options such as `--rules`.
- A folder named `TD` no longer hides a valid Amiga disk image. Blank lines in `CARS.TXT` are ignored, and the final car name stays intact without a trailing newline.
- If W accelerates and Shift+W brakes, holding Shift+W now applies only the brake. Commands such as Pause require their exact modifiers, so an unmatched shortcut leaves the driving control active.
- The game checks the entire list of key bindings and Amiga options and reports invalid numeric arguments.
- Disconnecting the active controller lets the game pick up another connected controller without requiring you to unplug it first.
- The road renderer copies complete rows when no dashboard mask or screen change requires individual pixels.

### Game rules and high scores

- Choose **PC** or **Amiga** in **Game settings → Version and Amiga** to select matching rules. You can override **Game rules** before clicking **Apply**, or pass `--rules dos` or `--rules amiga` on the command line.
- DOS keeps the original scoring and requires a 50 mph average at each stop. Amiga uses the scoring formula and stage time limits from the Amiga disk. Both use the Enhanced driving clock and award two extra lives at a qualifying stop.
- DOS keeps existing scores in `SCORES`. Amiga saves to `SCORES.AMG` in the same DOS game folder. Changing the menus or graphics alone leaves the score table unchanged. Cancelling name entry leaves both files untouched.

### Menus and gas stations

- **Amiga menu** selects the Amiga showroom, gas station and replay menu together. The DOS menu keeps the DOS station.
- Fixed a crash after choosing a car in the Amiga showroom. The DOS station now looks up the current car at every stop, including after a replay or a change of car.
- Returning to the Amiga title clears the previous driving frame, even when you skip the intro.

Thanks to [pillowcloud](https://github.com/kylofon/testdrive-enhanced/pull/4) for diagnosing the archive and screen problems and showing how to select the station, match the car to its archive and clear the screen during the transition.

### Amiga features

- Fixed **Amiga traffic speed** for vehicles going your way. Car types now start at different speeds, the RX-7 travels faster after the first speed sign and the truck slows down on wide roads.
- The full launcher puts both presets, game rules and all 11 Amiga features on one tab. **All features** selects the entire set from a mixed selection. Click it again to clear the set.
- Switch between **Version and Amiga**, **Graphics** and **Controls** without losing edits. **Apply** saves all tabs together. **Cancel** or Esc discards the edits.
- The **Amiga wide roads** description now explains where the extra passing lane appears.

### Optional mouse controls

- The full Windows package adds one-button driving, clickable dashboard controls, navigation in both menu styles and an on-screen keyboard for high scores. Enable **Mouse controls** in **Game settings → Controls** or use `--mouse`. The default controls stay the same.
- Leaving the game area, losing focus or overflowing the input queue clears pending clicks and shifts. An uninterrupted double-click on the road still pauses the drive.

### Builds and compatibility

- Both Windows packages include SDL3 in the game executable. You can run the game without a separate `SDL3.dll`. Keep the original launcher's DLLs if you still use it.
- The full launcher shows **OptiDrive v1.2.0-r1** in About. The game-only ZIP works with the original Test Drive Enhanced v1.2.0 launcher and omits mouse controls.
- Added `make rebuild` and lowercase run options, and fixed an Apple Silicon linker warning.
- Cleared two Clang warnings in the Amiga simulation and PC speaker timer. Both Windows game executables remained byte-identical across this cleanup.

Thanks to [Felipe dos Santos](https://github.com/felipe-dos-santos81) for the [original Makefile](https://github.com/kylofon/testdrive-enhanced/pull/1) and the [mouse controls, score keyboard and build improvements](https://github.com/felipe-dos-santos81/testdrive-enhanced/tree/903269eae9fb7368ef0449b84cc165ed7f48c2b1) adapted here. Four of the original mouse commits credit Claude Fable 5.1 as coauthor.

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
