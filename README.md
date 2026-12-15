# OptiDrive

**OptiDrive v1.2.0-r1** lets you drive the original DOS *Test Drive* (Accolade, 1987) with your choice of DOS or Amiga menus, graphics and scoring. The Windows launcher offers **PC** and **Amiga** presets. You can change the rules independently, and each ruleset keeps its own high scores.

OptiDrive is an independent fork of [Krzysztof Kania’s Test Drive Enhanced v1.2.0](https://github.com/kylofon/testdrive-enhanced/releases/tag/v1.2.0), built on [test-drive-sdl3](https://github.com/kylofon/test-drive-sdl3). It runs natively with SDL3 and uses the Enhanced driving simulation and clock. See the [changelog](CHANGELOG.md) for fixes and contributor credits.

## How to play on Windows

**Bring your own game files.** Both modes need the original DOS EGA game. Amiga features and Amiga rules also need your Amiga disk. Neither ZIP includes game data, disk images or saved scores.

Until **v1.2.0-r1** is published, follow the [build instructions](#build) to run OptiDrive from source. Once the Windows x64 ZIPs appear on [OptiDrive Releases](https://github.com/OptiBunny/OptiDrive/releases), choose a package below. The word `unofficial` in the filenames identifies this independent fork.

| Package | What you get |
|---|---|
| **Full** · `OptiDrive-unofficial-v1.2.0-r1-mouse-win64.zip` | The game, matching launcher, [Game rules](#game-rules) selector and optional [mouse controls](#mouse-controls). Recommended for a new installation. |
| **Game only** · `OptiDrive-unofficial-v1.2.0-r1-win64.zip` | The game for the original v1.2.0 launcher or the command line. This build omits the launcher and mouse controls. |

To check a download, run `Get-FileHash -Algorithm SHA256 .\filename.zip` in PowerShell with the actual ZIP name. Compare the hash with the matching `.zip.sha256` file before extracting.

### Full installation

1. Extract the entire ZIP into a new writable folder of your choice. Open the extracted folder containing `INSTALL.txt`.
2. Copy your complete DOS game folder beside the programs and name it `Game`. Check that `Game\TDEGA.EXE` is one level below the programs. For Amiga play, put your `.adf` file in `Game Amiga` or choose its location in the launcher.
3. Open **`Test Drive Enhanced.exe`**. Both programs keep their original names for compatibility. Check **Folder** and **Program** before starting, especially if you have another installation. **About** should show **OptiDrive v1.2.0-r1**.
4. Click **Game settings**, choose **PC** or **Amiga**, check **Game rules** and click **Apply**. For Amiga, check **Amiga disk** on the main screen. Click **Play**.

```text
OptiDrive\
├── Test Drive Enhanced.exe     launcher
├── testdrive-enhanced.exe      game
├── Game\                       your DOS files, including TDEGA.EXE
├── Game Amiga\                 your Amiga disk image, if used
└── INSTALL.txt                 keep the other extracted files too
```

If **Play** is unavailable, read the status line below the file paths. **Folder** points to the directory containing `TDEGA.EXE`. **Program** points to the hyphenated `testdrive-enhanced.exe`. OptiDrive shares [launcher settings](launcher/README.md) with Test Drive Enhanced. You can [run the game directly](#run) to leave those settings alone.

### Game-only installation

For a standalone installation, extract the game-only ZIP and add your game folders as above. Start `testdrive-enhanced.exe` directly. For an existing Test Drive Enhanced v1.2.0 installation, first copy that installation into a separate folder. Replace **only** `testdrive-enhanced.exe` in the copy. Keep the original launcher and all its DLLs together. Follow the enclosed `INSTALL.txt` for details.

### Upgrading and keeping scores

Close the game and launcher before copying files. Back up `SCORES` and `SCORES.AMG` if present in your DOS game folder. Keep the previous installation until you have checked your new one. To go back, open the older launcher and restore its previous paths. Keep any newer score files you want to carry over.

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

Fresh Windows builds link SDL3 into the game by default, so the Windows ZIPs need no separate SDL3 DLL. Use an SDK that provides `SDL3::SDL3-static`. If CMake cannot find it, set `-DSDL3_DIR` to the directory containing its `SDL3Config.cmake`. To use the SDK's preferred library, configure with `-DTDE_STATIC_SDL=OFF`. This is the default on other platforms. Existing build directories keep the cached setting. The launcher uses wxWidgets separately.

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

In PowerShell, open the folder containing `testdrive-enhanced.exe` and run one command at a time.

```powershell
.\testdrive-enhanced.exe --check
.\testdrive-enhanced.exe --rules dos
.\testdrive-enhanced.exe --amiga all --rules amiga
```

The first command checks the DOS executable only. The next two start the DOS and Amiga configurations. If you built from source, use `.\build\testdrive-enhanced.exe` from the repository root or `make run GAME_DIR=Game SCALE=3`.

| Option | Meaning |
|---|---|
| `--game-dir DIR` | Folder with the original game files (default `Game`) |
| `--scale N` | Initial window size as a positive whole multiple of 320×240 (default 3) |
| `--res-scale N` | Output resolution as a multiple of 320×200 (default 4 = 1280×800, range 1–8; lower it on slower CPUs) |
| `--frame-rate FPS` | Whole frames per second while driving (default 60, `0` = unpaced) |
| `--sprite-detail max\|auto` | Sprite sizes: `max` (default) the most detailed sprite everywhere, `auto` chosen by distance |
| `--bios-keys` | Original keyboard behaviour for driving: keys act only through key repeat (see below) |
| `--mouse` | Full build only. Enable pointer steering, clickable controls and a high-score keyboard. Off by default. |
| `--fullscreen` | Start in full screen |
| `--keys NAME=CODE,...` | Key bindings while driving (the launcher's Game settings > Controls; names in `src/keybind.c`) |
| `--amiga LIST` | Amiga features: `all`, or any of `intro,menu,dashboards,music,projection,sky,cliffs,traffic,cops,wide-roads,signs` |
| `--rules dos` or `--rules amiga` | Select scoring, qualification and high scores. Without this option, the game uses Amiga rules if you request Amiga features and DOS rules otherwise. |
| `--amiga-disk PATH` | The Amiga disk: the `.adf`, a folder holding it, or a folder with its files (default `Game Amiga`) |
| `--check` | Verify `TDEGA.EXE` loads and exit, without opening a window |

Alt+Enter toggles fullscreen. The window keeps the 4:3 aspect of a 200-line EGA monitor.

Quote paths that contain spaces. If a folder name starts with two hyphens, use a full path or put `./` in front of it. For example, `--game-dir ./--racing --check` checks the DOS executable inside a folder named `--racing`.

## Launcher

Click **Game settings** and move freely between **Version and Amiga**, **Graphics** and **Controls**. **Apply** saves changes across all three tabs. **Cancel** or Esc discards them. See the [launcher guide](launcher/README.md) for details.

On **Version and Amiga**, **PC** turns off Amiga features and remembers your choices. **Amiga** restores them. To use all 11, choose **Amiga** and check **All features**. You can also pick any combination of menus, sound, driving and graphics. The command-line equivalent for all 11 is `--amiga all`.

### Game rules

Selecting **PC** sets **Game rules** to **DOS**. Selecting **Amiga** sets it to **Amiga**. To override that choice, change **Game rules** on the same page before clicking **Apply**.

| Game rules | How to advance at a gas station | High scores in the DOS game folder |
|---|---|---|
| DOS | Average at least 50 mph | `SCORES` keeps your existing scores |
| Amiga | Finish within the stage time limit | `SCORES.AMG` starts empty |

Amiga rules use the disk’s scoring formula and time limits. Both choices use the Enhanced clock and award two extra lives at a qualifying stop. Saving the first entry creates a missing score file. Only **Game rules** determines which table you see.

**Amiga menu** controls the showroom, gas station and replay menu together. With it turned off, you get the DOS screens. A car without an Amiga counterpart uses its DOS station. To play with all Amiga features and keep DOS scoring, run `.\testdrive-enhanced.exe --amiga all --rules dos`.

## Controls

| Action | Default controls |
|---|---|
| Accelerate, brake and steer | Up, Down, Left and Right arrows or the numeric keypad |
| Shift up or down | **A** to shift up, **Z** to shift down |
| Pause or leave a drive | **P** to pause, **Esc** to leave |
| Switch input | **Ctrl+J** for gamepad, **Ctrl+K** for keyboard. Use the left stick or D-pad and the gamepad's A button for fire. |
| Toggle sound | **Ctrl+S** for on, **Ctrl+Q** for off |
| Toggle full screen | **Alt+Enter** |

Change driving keys under **Game settings → Controls** in the launcher.

### Mouse controls

In the full package, open **Game settings → Controls**, check **Mouse controls** and click **Apply**.
The launcher remembers the choice for both PC and Amiga. To enable it for one run from a
PowerShell window, run `.\testdrive-enhanced.exe --mouse`. Keyboard and gamepad controls remain available.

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
* **High scores** start with an empty table if the file is missing. If the game cannot read an existing table, it leaves that file alone. Saving needs permission to write a temporary file in the DOS game folder and replace the old table.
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

When reporting a problem, include your OptiDrive version, the options you selected and the steps to reproduce it. Keep game data, disk images, saved scores and personal settings out of reports. For sensitive issues, follow the [private reporting guidance](SECURITY.md).

You can also [support the original Test Drive Enhanced developer](https://buymeacoffee.com/krzysztofkania).
