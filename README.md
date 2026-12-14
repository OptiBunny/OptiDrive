# Test Drive Enhanced — SDL3

An enhanced version of the EGA *Test Drive* (1987) by Accolade / Distinctive Software, running natively on
SDL3. The game itself is the faithful C reimplementation from
[test-drive-sdl3](https://github.com/kylofon/test-drive-sdl3) Parts of the Amiga release can be mixed in through the launcher. It is not an emulator - the original data is not redistributed, and you need to get it yourself.

## Credits

OptiDrive is a fork of [Test Drive Enhanced](https://github.com/kylofon/testdrive-enhanced) by Krzysztof Kania.

* [Felipe dos Santos](https://github.com/felipe-dos-santos81) contributed the
  [Makefile](https://github.com/kylofon/testdrive-enhanced/pull/1) to Test Drive Enhanced.
  In [his fork](https://github.com/felipe-dos-santos81/testdrive-enhanced/tree/903269eae9fb7368ef0449b84cc165ed7f48c2b1),
  he added one-button mouse driving, clickable dashboard controls and menus, and an on-screen keyboard
  for entering high scores. He also improved the Makefile and fixed a linker warning on Apple Silicon.
* [pillowcloud](https://github.com/pillowcloud) traced the gas station crash after Amiga car selection
  to a missing archive filename. [Upstream PR #4](https://github.com/kylofon/testdrive-enhanced/pull/4)
  shows how to match cars across the DOS and Amiga versions, display the Amiga gas station and
  clear leftover frames during screen transitions.

## How to play (Windows)

The first OptiDrive release is in development as **v1.2.0-r1**. The launcher's **About** dialog shows this version.

For [optional mouse controls](#mouse-controls), the gas station fixes and [Game rules](#game-rules),
[build OptiDrive from source](#build)
and run the game and launcher from the same build. The upstream v1.2.0
download predates these changes. See the [changelog](CHANGELOG.md) for details.

You need your own original DOS *Test Drive* files. Amiga features and Amiga rules also require the Amiga disk.

### Using the upstream Windows release

1. Open the [upstream releases](https://github.com/kylofon/testdrive-enhanced/releases/latest) and download
   `testdrive-enhanced-…-win64.zip`.
2. Put your original game files in a folder named `Game`.
3. Open the zip. Copy everything inside its `testdrive-enhanced-…-win64` folder into the folder that holds
   `Game`, so that `testdrive-enhanced.exe` sits next to `Game`:

   ```text
   Test Drive\
   ├── Game\                    <- your original game files (TDEGA.EXE, CARS.TXT, SCORES, ...)
   ├── Game Amiga\              <- optional: the Amiga disk image (.adf), for the Amiga features
   ├── Test Drive Enhanced.exe  <- the launcher
   ├── testdrive-enhanced.exe   <- the game
   ├── SDL3.dll
   ├── libiconv-2.dll
   └── (the other files from the zip)
   ```

4. Double-click `Test Drive Enhanced.exe`, choose **PC** or **Amiga** and the options, and press **Play**
   (or start `testdrive-enhanced.exe` directly).

Keep the folder somewhere you can save files, such as Documents or the Desktop, not Program Files. The game
saves its high scores in `Game`. If Windows says "Windows protected your PC", click **More info**, then
**Run anyway**. Press Alt+Enter for fullscreen. The keys are listed under [Controls](#controls).
If driving stutters on an older PC, see `--res-scale` under [Run](#run).

## Requirements

* Your game files in a folder. The game needs `TDEGA.EXE`, `CARS.TXT`, `TDSND.SND`, the `*.PES`
  archives and the car `*.BIN` / `*.SS` files. By default it looks in `Game` under the working directory.
* For Amiga features or Amiga rules, supply the Amiga disk as the `.adf`, a folder holding it, or a folder with the files
  from it (default `Game Amiga`).
* For compiling, CMake 3.24+, a C11 compiler and SDL 3. The launcher needs a C++17 compiler and wxWidgets 3.2 (it is left out
  when wxWidgets isn't found, or with `-DTDE_LAUNCHER=OFF`).
* A multi-core CPU for the default resolution. Rendering is split across all cores.

## Build

From the repository root, in Git Bash or an MSYS2 MinGW64 shell:

```bash
export PATH="/c/msys64/mingw64/bin:$PATH"
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

A `Makefile` wraps the same commands if you prefer: `make build`, `make check`, `make run`,
`make rebuild`, `make clean`, and `make syntax` to compile-check the sources without linking. `make help`
lists every target with its options. Git Bash has no `make`; use MSYS2's `mingw32-make`.

### Apple Silicon

With the native arm64 version of Homebrew, build and run the game from the repository root.

```sh
brew install cmake ninja sdl3
make run ARGS="--mouse"
```

The launcher is optional. To use a different game folder or override the display settings, try
`make run game_dir=TestDrive scale=3 res_scale=4 frame_rate=60 bios-keys=1`. The uppercase
options still work and take precedence. `make rebuild` reconfigures CMake and recompiles the
targets. It leaves unrelated files in the build folder alone.

## Run

```bash
./build/testdrive-enhanced.exe --game-dir Game
```

Or `make run GAME_DIR=Game SCALE=3`.

| Option | Meaning |
|---|---|
| `--game-dir DIR` | Folder with the original game files (default `Game`) |
| `--scale N` | Initial window size as a multiple of 320×240 (default 3) |
| `--res-scale N` | Output resolution as a multiple of 320×200 (default 4 = 1280×800, range 1–8; lower it on slower CPUs) |
| `--frame-rate FPS` | Drawing rate while driving (default 60, `0` = unpaced) |
| `--sprite-detail max\|auto` | Sprite sizes: `max` (default) the most detailed sprite everywhere, `auto` chosen by distance |
| `--bios-keys` | Original keyboard behaviour for driving: keys act only through key repeat (see below) |
| `--mouse` | Enable steering with the pointer, clickable controls and a high-score keyboard. Off by default. |
| `--fullscreen` | Start in full screen |
| `--keys NAME=CODE,...` | Key bindings while driving (the launcher's Game settings > Key bindings; names in `src/keybind.c`) |
| `--amiga LIST` | Amiga features: `all`, or any of `intro,menu,dashboards,music,projection,sky,cliffs,traffic,cops,wide-roads,signs` |
| `--rules dos` or `--rules amiga` | Select scoring, qualification and high scores. Without this option, the game uses Amiga rules if you request Amiga features and DOS rules otherwise. |
| `--amiga-disk PATH` | The Amiga disk: the `.adf`, a folder holding it, or a folder with its files (default `Game Amiga`) |
| `--check` | Verify `TDEGA.EXE` loads and exit, without opening a window |

Alt+Enter toggles fullscreen. The window keeps the 4:3 aspect of a 200-line EGA monitor.

## Launcher

`Test Drive Enhanced.exe` starts the game from its window, which shows the game files; under **Game settings** are
the **Version** (**PC**, or **Amiga** with the Amiga features to mix in), the **Options** (keyboard and mouse), the
**Graphics** (window, resolution, sprite detail, frame rate and the Amiga picture features), the **Amiga
features** and the **Key bindings**. See [`launcher/README.md`](launcher/README.md).

### Game rules

Open **Game settings → Version**. Selecting **PC** sets **Game rules** to **DOS**. Selecting **Amiga**
sets it to **Amiga**. You can change the rules before clicking **Apply**.

| Game rules | How to advance | High scores |
|---|---|---|
| DOS | Average at least 50 mph | `Game/SCORES`, including your existing scores |
| Amiga | Finish within each stage’s time limit | `Game/SCORES.AMG`, initially empty |

Amiga rules use the Amiga disk’s timing tables and scoring formula. Both choices use the Enhanced driving
clock and award two extra lives at a stop. A score file is created when you save your first entry.
The **Amiga menu** option controls the showroom, gas station and replay menu independently of the rules.
A car without an Amiga counterpart uses its DOS station. To keep the DOS rules and existing high scores
with all Amiga features enabled, run `testdrive-enhanced.exe --amiga all --rules dos`.

## Controls

* Arrow keys / numeric keypad: steer, accelerate, brake and shift through the gear gate, as in the original.
* Esc: quit the current drive or menu.
* Ctrl-J / Ctrl-K: joystick / keyboard control. A connected gamepad acts as the joystick (left stick or
  D-pad, A = fire).
* Ctrl-Q / Ctrl-S: sound off / on.
* The launcher's Game settings > Key bindings moves the driving and game keys to others.

### Mouse controls

In the launcher, open **Game settings → Options**, check **Mouse controls** and click **Apply**.
The launcher remembers the choice for both PC and Amiga. To enable it for one run from a
terminal, start `testdrive-enhanced --mouse`. Keyboard and gamepad controls remain available.

| Action | Use the pointer and left button |
| --- | --- |
| Steer | Move left or right of centre. The middle of the road and the button strip stop further steering input. |
| Accelerate | Hold the road, or hold a left or right arrow to accelerate into a turn. |
| Brake and shift | Hold **BRAKE**. Click the up or down arrow to shift one gear. **GBOX** toggles the gear display. |
| Pause or continue | Double-click the road to pause. Click to resume or to continue past a stop or crash. |
| Sound and exit | Click **SND** to toggle sound. Hold **QUIT** for 0.6 seconds to leave a drive. A brief click is safe. |
| Choose a car or replay | Move up or down to change the selection, then click to confirm. You can also click a replay choice directly. **BACK** returns where available. |
| Enter a high score | Type or click letters. Use **SPC** for a space, `<` and `>` to move the cursor, and **DEL** to erase the previous character. **OK** saves the name. **CANCEL** discards the entry. |

Only the left button is used. Moving outside the game picture releases the controls.

## Changes from original

### Road view

* **Resolution:** the road is drawn at 4× the original resolution by default, with smoothed edges. The cockpit,
  mirror and sprites keep their original pixel art, scaled up.
* **Draw distance:** 120 road rows instead of 40. The road and cliffs get lighter and hazier in the distance.
* **Smooth motion:** 60 fps instead of 8. The road, the traffic and the scenery move continuously instead of
  stepping with the simulation, and steering drift is smoothed. The rows nearest the car keep straight edges.
* **Horizon:** on the open side, a horizon below eye level with mountains above it and a valley floor below it
  that moves as you drive. 
* **Distance and time** in the top right, in Test Drive II's style: miles left to the end of the stage and
  the stage clock, counting the same seconds the results screen shows.

### Game (from the faithful port)

* **Held-key driving:** arrows / keypad and A / Z are read while held, not only through key repeat
  (`--bios-keys` restores the original).
* **Speedometer:** the needle follows the car past 160 mph. The original stops it at 160, although the
  Countach and Testarossa reach about 172 and 175 mph and their dials go to 200.
* **Timing:** the gear-shift panel close delay and the windscreen crash animation keep the original 8 fps timing.
  The driving model is unchanged. For example, the brake does nothing while the tyres are skidding, as in the original.
* **Removed:** copy protection, the TD.EXE launcher password, and Hercules / CGA modes.
* **Missing SCORES:** starts with an empty table instead of exiting.
* **Extended-ASCII keys:** ignored instead of crashing.
* **Key bindings:** the driving and game keys can be moved to others (`--keys`).

## Layout

See `ENGINE.md` for the architecture and the rules the engine follows. In short:
* `src/enhanced/` holds the enhanced road renderer, the screen overlay and the distance and time readout.
* `src/mem.*` emulates the real-mode address space the game ran in.
* `src/host.*` wraps SDL3 and runs the render worker threads.
* `src/platform/` holds the EGA graphics, timer/sound, input and resource layers.
* `src/game/` holds game flow, scene rendering and simulation; `flow_amiga.c` and `sim_amiga.c` the Amiga
  features of the flow and the simulation.
* `src/amiga/` holds the Amiga release's engine from test-drive-sdl3 (its globals renamed by `anames.h`), with a
  host on top of this game's (`ahost.c`) and the parts the Amiga features use (`abridge.h`, `aimage.c`).
* `launcher/` holds the wxWidgets launcher.

Reverse-engineering tools, specs and file formats are in
[test-drive-sdl3](https://github.com/kylofon/test-drive-sdl3).

## License

MIT, see [LICENSE](LICENSE). *Test Drive* and its data belong to their respective owners.

The Amiga engine draws its text with a recreation of the Amiga's `topaz.font`:

> The FontStruction "Amiga Topaz" (https://fontstruct.com/fontstructions/show/675155) by Patrick H. Lauke is
> licensed under a Creative Commons Attribution license (http://creativecommons.org/licenses/by/3.0/).

It is rasterised to 8x8 cells in `src/amiga/font8.c` (the only change made to it); the font archive and its licence
are in `licenses/amiga-topaz/`.

## Support

https://buymeacoffee.com/krzysztofkania
