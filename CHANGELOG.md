# Changelog

## OptiDrive v1.2.0-r1 (unreleased)

### Optional mouse controls

- Enable **Mouse controls** in the launcher or pass `--mouse` to steer, shift, brake and navigate with the left button. The default controls and display stay the same.
- Choose cars and replay options in the PC and Amiga menus. Enter high scores with the clickable keyboard or the original editing keys.
- Added `make rebuild`, lowercase run options and a fix for a linker warning on Apple Silicon.

Thanks to [Felipe dos Santos](https://github.com/felipe-dos-santos81/testdrive-enhanced/tree/903269eae9fb7368ef0449b84cc165ed7f48c2b1) for the mouse controls, dashboard buttons, menu navigation, high-score keyboard and build improvements that OptiDrive adapts.

### Game rules, scores and gas stations

- Choose **DOS** or **Amiga** under **Game settings → Version → Game rules** or pass `--rules dos` or `--rules amiga`. DOS uses the original scoring and 50 mph minimum. Amiga uses the Amiga scoring formula and stage time limits. Both use the Enhanced clock and two-life bonus.
- DOS keeps high scores in `SCORES`. Amiga starts with a separate table in `SCORES.AMG`. Cancelling name entry leaves both files untouched.
- The Amiga menu option selects the Amiga gas station along with the showroom and replay menu. The DOS menu keeps the DOS station.
- The DOS station looks up the current car at every stop to avoid a missing or stale archive name. Returning to the Amiga title clears the previous driving frame.

Thanks to [pillowcloud](https://github.com/kylofon/testdrive-enhanced/pull/4) for diagnosing the archive and screen problems and showing how to select the station and match the car.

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
