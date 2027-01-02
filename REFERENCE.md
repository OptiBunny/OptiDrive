# Running and building OptiDrive

For the Windows download, follow [the setup guide](README.md#how-to-play-on-windows). This page covers direct launches, individual options and builds from source.

## Command-line options

These examples assume you’re in the folder containing `testdrive-enhanced.exe`. A direct launch uses the game’s defaults and any options you supply. It leaves the launcher settings alone.

### Examples

| What you want | Windows command |
| --- | --- |
| Check that the DOS executable loads | `.\testdrive-enhanced.exe --check` |
| Start with the DOS defaults | `.\testdrive-enhanced.exe` |
| Use the Amiga menus and music with DOS scoring | `.\testdrive-enhanced.exe --amiga menu,music --rules dos` |
| Keep PC graphics and use Amiga scoring | `.\testdrive-enhanced.exe --rules amiga` |
| Turn on all Amiga features and the mouse | `.\testdrive-enhanced.exe --amiga all --mouse` |
| Lower the rendering resolution while keeping the window size | `.\testdrive-enhanced.exe --res-scale 2` |

The launcher always passes your selected rules. On the command line, `--amiga` selects Amiga rules unless you override them. Without any Amiga features, the default is DOS. Passing a disk path alone leaves the rules unchanged. See [Game rules](README.md#game-rules) for qualification and scoring.

### Files and game options

| Option | Effect |
| --- | --- |
| `--game-dir DIR` | Read your DOS files and scores from this folder. Default `Game`. |
| `--amiga-disk PATH` | Use an Amiga `.adf` file, a folder containing one or a folder of extracted disk files. Default `Game Amiga`. |
| `--amiga LIST` | Select individual Amiga features separated by commas, or use `all`. |
| `--rules dos` or `--rules amiga` | Choose scoring, qualification and high scores together. |
| `--check` | Load `TDEGA.EXE` and exit without opening a window. This does not check the remaining files or the Amiga disk. |

Relative paths start in the working directory. Quote paths containing spaces. For a folder whose name starts with two hyphens, use its full path or prefix the name with `./`, as in `--game-dir ./--racing`.

### Amiga features

Use one `--amiga` list without spaces. You need the Amiga disk for any of these options or for Amiga rules.

| Launcher checkbox | Name | What it changes |
| --- | --- | --- |
| Intro | `intro` | Opening title sequence |
| Menus and stations | `menu` | Car selection, showroom, gas stations and replay |
| Music | `music` | Amiga music played through the emulated Paula audio chip |
| Traffic speed | `traffic` | Starting speeds and responses to speed limits |
| Police | `cops` | Radar traps and police behaviour |
| Wide roads | `wide-roads` | Passing lanes on parts of the first two stages |
| Road signs | `signs` | Sign artwork, speed limits and lane signs |
| Dashboards | `dashboards` | Cockpits, gauges and mirrors |
| Road projection | `projection` | How the road bends and crests appear |
| Sky | `sky` | Blue sky with moving clouds |
| Cliffs | `cliffs` | Rock faces beside the road |

### Display and controls

| Option | Effect |
| --- | --- |
| `--scale N` | Set the initial window to a positive whole multiple of 320×240. The default of 3 gives 960×720. |
| `--res-scale N` | Draw the road at 1 to 8 times 320×200. The default of 4 gives 1280×800. |
| `--crt off\|low-clean\|low-dirty\|high-clean\|high-dirty` | Select a Retro Crisis DOS Flat display preset. The default is `off`. See [Windows shader builds](#optional-crt-shaders-on-windows). |
| `--frame-rate FPS` | Set a whole number of frames per second while driving. The default is 60. Use 0 for no limit. |
| `--sprite-detail max` or `--sprite-detail auto` | Use the most detailed sprites everywhere by default, or select sprites by distance with `auto`. |
| `--fullscreen` | Start in full screen. Alt+Enter switches during play. |
| `--mouse` | Enable pointer steering, dashboard controls and the on-screen score keyboard. |
| `--bios-keys` | Use DOS key repeat instead of continuous input while a driving key is held. |
| `--keys NAME=CODE,...` | Rebind driving actions using numeric key codes. See [action names](src/keybind.c) and [code definitions](src/keybind.h). |

For most players, [Controls in the launcher](launcher/README.md#controls) is the easiest way to remap keys. The window keeps the original 4:3 aspect ratio. Rendering uses multiple CPU cores when available.

## Building from source

Build the game with CMake 3.24 or newer, a C11 compiler and the SDL3 development files. The examples use Ninja. To build the launcher too, install a C++17 compiler and wxWidgets 3.2 before configuring.

### Windows

Run these commands from the repository root in Git Bash or the MSYS2 MinGW64 shell with the MinGW64 tools installed.

```bash
export PATH="/c/msys64/mingw64/bin:$PATH"
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/testdrive-enhanced.exe --game-dir Game --check
```

The last command needs your DOS game files. Compiling does not.

Fresh Windows builds expect the static SDL3 library, `SDL3::SDL3-static`. If CMake cannot locate it, add `-DSDL3_DIR=path/to/lib/cmake/SDL3` to the configure command. The directory must contain `SDL3Config.cmake`.

If you have a shared-only SDK, add `-DTDE_STATIC_SDL=OFF` to use the SDK’s preferred library. Other platforms use that setting by default. Existing build directories keep the cached value. If your build uses shared libraries, keep the required DLLs beside the program.

### Optional CRT shaders on Windows

Build the game and launcher together on Windows. The regular build leaves this feature out. Use SDL 3.4 or newer, Python 3.10 or newer, the Windows Direct3D compiler development files, glslang and SPIRV-Cross. Put `glslang` (or `glslangValidator`) and `spirv-cross` on your build path. The local Windows build used glslang 16.7.0 and SPIRV-Cross 1.4.370.0.

From the source folder, use a fresh directory outside the checkout for the original shader inputs. The preparation tool never overwrites an earlier input set. Only the first command needs network access when that directory is missing.

```bash
python tools/prepare_crt.py --output ../optidrive-crt-inputs
cmake -S . -B build-crt -G Ninja -DCMAKE_BUILD_TYPE=Release -DTDE_CRT=ON -DTDE_CRT_ASSETS=../optidrive-crt-inputs
cmake --build build-crt
```

The preparation tool checks the original files against pinned SHA-256 values. Add `--check` to verify an existing directory offline. The 18 passes use twelve Guest shaders and OptiDrive’s passthrough and NTSC stages. The game embeds the compiled shaders and preset values. All twelve preset files disable colour lookup, so the build omits the lookup images. The build tools, RetroArch and external shader files are unnecessary at play time.

The game uses Direct3D 11 feature level 11.0 or higher for the effect. It picks the nearest preset family by the height of the displayed 4:3 picture. Below 1260 pixels it uses 1080p tuning, from 1260 through 1799 it uses 1440p, and from 1800 it uses 4K. Resizing can change that tuning. The Low Res or High Res choice stays yours. If the device cannot run the shader the game reports the fallback on standard error and displays the unfiltered picture.

**F12** advances from the current preset in the order `off` → `high-clean` → `high-dirty` → `low-clean` → `low-dirty` → `off`. Each press changes just this session. A driving action bound to F12 takes precedence while driving.

The [shader credits and licensing notes](licenses/CRT.md) cover the inputs and the Windows game with shaders. Keep the matching source available with any binary distribution.

The Windows x64 package uses LLVM-MinGW Clang 23.1.7, wxWidgets 3.2.12 and [SDL 3.4.16](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.16). To build the same static SDL library, unpack the official `SDL3-3.4.16.zip` source next to this checkout and run the following from the OptiDrive source folder with LLVM-MinGW on your path.

```bash
cmake -S ../SDL3-3.4.16 -B build-sdl -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_RC_COMPILER=windres -DSDL_STATIC=ON -DSDL_SHARED=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DCMAKE_C_FLAGS="-ffunction-sections -fdata-sections" -DCMAKE_INSTALL_LIBDIR=lib
cmake --build build-sdl
cmake --install build-sdl --prefix "$PWD/sdk-sdl"
```

Add `-DSDL3_DIR="$PWD/sdk-sdl/lib/cmake/SDL3"` to the shader configure command. Use `-DTDE_LAUNCHER=OFF` for the game alone. For the separate launcher, set `wxWidgets_DIR` to the folder containing the static wxWidgets CMake configuration.

### Apple Silicon

Use a native arm64 Homebrew installation. From the repository root, run

```sh
brew install cmake ninja sdl3
make run ARGS="--mouse"
```

The launcher is optional. The game expects your DOS files in `Game` unless you specify another location.

### Makefile

Run `make help` to see all targets. In an MSYS2 MinGW64 shell, use `mingw32-make` if that is the installed command. Git Bash does not include Make.

| Target | Purpose |
| --- | --- |
| `make configure` | Set up the CMake build directory. |
| `make build` | Configure if needed and compile. |
| `make check` | Build and check that the DOS executable loads. |
| `make run` | Build and start the game. |
| `make rebuild` | Reconfigure and recompile the targets. |
| `make syntax` | Check C source syntax without linking. |
| `make clean` | Clean the build output. |

If `make syntax` cannot find the SDL3 headers through `pkg-config`, pass their location with `make syntax SDL_CFLAGS=-I/c/msys64/mingw64/include`.

Use `make run game_dir=TestDrive scale=3 res_scale=4 frame_rate=60 bios-keys=1` to pass common run options. Uppercase variables such as `GAME_DIR` take precedence over their lowercase equivalents. Use `ARGS` for extra game options.

### Building the launcher

The main project builds the launcher alongside the game when it finds wxWidgets. Use `-DTDE_LAUNCHER=OFF` to skip it. The wxWidgets package is `mingw-w64-x86_64-wxwidgets3.2-msw` in MSYS2 MinGW64 and `libwxgtk3.2-dev` on Debian and Ubuntu.

To build the launcher separately from the repository root, run

```sh
cmake -S launcher -B launcher/build -G Ninja
cmake --build launcher/build
```

Select the game executable in **Program** or place the launcher beside it. In a shared wxWidgets build on Windows, keep any DLLs copied by [copy_dlls.cmake](launcher/copy_dlls.cmake) with the launcher. The distributed Windows ZIP links wxWidgets and SDL3 statically.

See [the engine guide](ENGINE.md) for the source layout and diagnostic options.
