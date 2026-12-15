# How the engine works

Krzysztof Kania’s [test-drive-sdl3](https://github.com/kylofon/test-drive-sdl3) ports the DOS EGA game to C and SDL3. His [Test Drive Enhanced](https://github.com/kylofon/testdrive-enhanced) builds on that port. OptiDrive forks **Test Drive Enhanced v1.2.0**. The [changelog](CHANGELOG.md) identifies the fixes and additions in this fork.

For build commands, see [Building from source](REFERENCE.md#building-from-source). For the scoring options, see [Game rules](README.md#game-rules).

## What the fork inherits

The port preserves the original driving behaviour, including details such as the brakes having no effect during a skid. It supports held keys, allows the speedometer to pass 160 mph and ignores unsupported extended ASCII keys. It runs the EGA game without the old password prompt or copy protection. CGA and Hercules modes are absent.

Test Drive Enhanced changes how you see the drive.

- **Road view.** The default road image is 1280×800, four times the original width and height. The cockpit, mirror and sprites retain the original pixel art. The renderer draws 120 rows of road, up from 40, with haze in the distance. The valley floor moves below the mountains.
- **Motion.** The road, traffic and scenery move smoothly between simulation updates. The default target is 60 frames per second. The gear panel and windscreen crash sequence retain the original 8 fps timing.
- **Readouts.** The upper right shows miles remaining and the same elapsed seconds used on the results screen.

Kania’s release also includes the Windows launcher, key remapping and eleven selectable Amiga features.

## Finding the code

Paths in this table are relative to [src](src).

| Area | Files | Start here to trace |
| --- | --- | --- |
| Startup | `main.c`, `mem.c`, `mem.h` | Argument parsing, loading `TDEGA.EXE` and calling `game_main()` |
| Host | `host.c`, `host.h`, `keybind.c` | Window, input queue, gamepad, key bindings, timing, audio and file access |
| Game flow | `game/flow*.c` | Title, car selection, stages, results and score tables |
| Driving | `game/sim*.c` | Stage setup at `0x4792` and driving interrupt at `0x3B1F` |
| Drawing | `game/scene*.c`, `platform/gfx.c` | Road projection, objects, EGA planes, cockpit and effects |
| Enhanced view | `enhanced/` | Road renderer, overlay, distance and time |
| Input and sound | `platform/input.c`, `platform/timer.c` | Driving input, name entry, timer, delays and songs |
| Resources | `platform/res.c` | DOS memory blocks, archives, PES data and random numbers |
| Amiga options | `amiga_opts.h`, `game/flow_amiga.c`, `game/sim_amiga.c`, `enhanced/enh_amiga_dash.c` | Which Amiga features are active and how they enter a drive |

Game and platform code use the interface in `host.h`. The Amiga engine in `src/amiga/` shares the window, keyboard and gamepad through `amiga/ahost.c`. Its host uses `host_set_pump_hook`, `host_set_key_hook` and the frame source save and restore functions.

The build includes `amiga/anames.h` before each Amiga translation unit. It prefixes global names with `am_` to prevent collisions with the DOS engine. Regenerate the header when adding an Amiga global.

## Launcher

The [launcher](launcher/README.md) is a separate wxWidgets application. To trace a setting from a checkbox to the game, start in `launcher/launcher.cpp`, follow the value through `settings.cpp` and check the arguments in `game.cpp`.

| Files in `launcher/` | Responsibility |
| --- | --- |
| `app.cpp`, `launcher.cpp` | Startup, main window, tabs, menus, Preferences and About |
| `game.cpp` | File checks, Amiga feature names and launching the game |
| `keys.cpp`, `settings.cpp` | Key prompts, bindings and `settings.ini` |
| `icon.cpp`, `make_icon.py` | Drawing the application icon and generating the Windows icon with Pillow |
| `app.rc`, `app.manifest`, `app.ico`, `version.h` | Windows resources, visual styles, DPI awareness and version |
| `copy_dlls.cmake` | Copying runtime libraries for shared builds |

## How a frame advances

1. `run_stage()` in [flow_stage.c](src/game/flow_stage.c) starts each frame with `host_frame_begin()`. The host processes input and advances the timer before `snapshot_sim_state()` takes a consistent snapshot.
2. `timer_init()` registers `timer_host_tick()` at 100.0404 Hz. During a drive, `sim_timer_isr()` calls the base `timer_isr()` first. Outside a drive the base routine runs directly.
3. The game projects the road and mirror and composes the EGA picture. The enhanced renderer hooks into the stage loop and uses `gfx_set_overlay()` to draw over the composed image.
4. The host presents changes. Effects with their own pacing, such as the results dissolve, call `host_present_now()` at each step.

**Keep waits responsive.** A loop waiting for a key, button or deadline must call `host_pump()` on each iteration. The platform wait helpers already do this. A loop that skips the pump can also stop the timer it is waiting for.

## Preserving DOS behaviour

The original port’s [source repository](https://github.com/kylofon/test-drive-sdl3) holds the reverse-engineering notes. Paths beginning with `port/` and `tools/` in this section refer to that repository.

Read `port/README.md` and `port/RE_GUIDE.md` before using `port/spec/*.md`. The symbol list in `port/symbols.csv` generates `src/symbols.h`. Where the specification is uncertain, check the original instruction order, register widths, signedness and carries against the disassembly.

### Memory and arithmetic

- Keep persistent game state in `mem[]` at its original addresses. The executable starts at segment `0x1000`, DGROUP at `0x1C9A` and the heap above it. This includes tables, the road stream, fonts, sprites and the car buffer at `DS:268F`. Reserve static storage for host caches.
- Use named offsets such as `DSW(DS_road_pos)`, `DSB(DS_run_state)` and `DSS(DS_car_x)`. Comment unnamed offsets, for example `DSW(0x1873) /* heading_acc */`. Access code-segment data with helpers such as `CSW(0x5A64)`.
- Pass `FarPtr {off, seg}` by value. For example, `far_rd(DGROUP, DS_spr_dash)` reads a sprite pointer. Text can point into DGROUP via `(const char *)mp(DGROUP, 0x0B16)`. Only the graphics module interprets `0xA000` as EGA screen memory.
- Use `u8`, `s8`, `u16`, `s16`, `u32` and `s32` to match register widths. Truncate at the same steps as the original. Use `(s16)x >> n` for a signed shift on supported compilers. Model carries and borrows explicitly for `adc`, `sbb`, `rcl` and `rcr`.
- Route each original DIV or IDIV through `div32_16`, `idiv32_16`, `div16_8` or `idiv16_8`. These reproduce the game’s `0xFFFF` result on a divide error.
- Keep documented overlaps confined to emulated memory. For example, the traffic copy at `0x45D1` writes across `DS:0945–0A14`. Never write outside `mem[]`.

### Porting a routine

1. Map each original routine to one C function. Follow the `FN_` name in `symbols.h` and record its address and specification section in a leading comment. Give register arguments explicit names, as in `s16 proj_x_main(s16 bx_x, s16 dx_z)`.
2. Follow the specification and check uncertain details with `python tools/x86dis.py work/TDEGA_unp.exe dis <image hex offset> <len>` from the original port repository.
3. Mark deliberate differences with `/* PORT: ... */` and open questions with `/* TODO(verify): ... */`. Record remaining questions in the change description. Existing `ENH:` and `AMIGA:` comments mark integration points outside the faithful DOS behaviour.
4. Keep changes local to the relevant module. Declare its interfaces in its own header and avoid unrelated formatting.
5. [Build the affected targets](REFERENCE.md#building-from-source) without warnings. For a quick syntax check, use `make syntax`. See [the project checks](AGENTS.md) for gameplay coverage.

## Diagnostics

Set these environment variables for a test process and clear them afterwards. Use disposable copies of your own game files. Keep captures and game data out of commits and packages.

| Variable | Effect |
| --- | --- |
| `TD_ENH_DEMO=1` | Start an autopilot drive with the first car. |
| `TD_ENH_CAR=n` | Select car `n` in demo mode. The first entry in `CARS.TXT` is 0. |
| `TD_ENH_STAGE=n` | Start the first drive on stage 0 through 4. |
| `TD_ENH_UNIT=n` | Begin `n` road units into the first stage of the drive. |
| `TD_ENH_SHOT=folder` | Save the displayed frame once a second as a BMP in that folder. |
| `TD_ENH_STATS=1` | Print rendering time, overlay time and actual frame rate to standard error every 300 frames. |

The frame rate setting is a target. If a frame takes longer than its allotted time, the next frame starts later.
