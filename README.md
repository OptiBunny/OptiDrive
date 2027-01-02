# OptiDrive

OptiDrive is a fork of [**Krzysztof Kania’s Test Drive Enhanced v1.2.0**](https://github.com/kylofon/testdrive-enhanced/releases/tag/v1.2.0). It focuses on quality-of-life improvements and bug fixes.

[Test Drive Enhanced](https://github.com/kylofon/testdrive-enhanced) already includes the high-resolution road view, smoother animation, the Windows launcher and 11 Amiga options.

OptiDrive groups those options on one tab, lets you choose the scoring rules separately and adds optional mouse controls. It also fixes problems with gas stations, traffic and saving high scores. The [changelog](CHANGELOG.md) credits the contributors whose code and proposed fixes went into this fork.

[Windows setup](#how-to-play-on-windows) · [Game rules](#game-rules) · [Controls](#controls) · [Launcher guide](launcher/README.md) · [Build from source](#build)

## How to play on Windows

You’ll need your own **DOS EGA copy of Test Drive** (Accolade, 1987). The original game files aren’t included.

### Download and unzip

Already using OptiDrive? Follow [Upgrading and keeping scores](#upgrading-and-keeping-scores) first.

1. Download `OptiDrive-v1.2.0-r1-win64.zip` from [OptiDrive Releases](https://github.com/OptiBunny/OptiDrive/releases).
2. Right-click the ZIP and choose **Extract All**. Choose a new folder you can write to and click **Extract**.

### Where to put your game files

Open the extracted folder containing `INSTALL.txt` (sometimes shown as `INSTALL`). This is your OptiDrive folder.

1. Create a folder named `Game` next to `INSTALL.txt`.
2. Copy everything **inside** your original DOS Test Drive folder into `Game`.
3. Open `Game`. You should see `TDEGA.EXE` (or `TDEGA`) right away. If it’s inside another folder, copy that folder’s contents into `Game`.

**Optional Amiga disk.** For Amiga features or rules, create `Game Amiga` beside `Game` and put your `.adf` file there. You can also select the disk in the launcher.

### Which program do I open?

Both programs are in your OptiDrive folder. If Windows hides `.exe`, look for the spaces or the hyphen.

| File | What to do |
| --- | --- |
| `Test Drive Enhanced.exe` (spaces) | **Double-click this one** to open the launcher. |
| `testdrive-enhanced.exe` (hyphen) | Leave it where it is. The launcher runs it when you click **Play**. |

Open **Game settings**, choose **PC** or **Amiga**, then click **Apply** and **Play**.

**If Play is disabled**, read the message below the paths. **Program** should point to `testdrive-enhanced.exe` in your OptiDrive folder. **Folder** should contain the complete DOS game, including `TDEGA.EXE`, `CARS.TXT`, `TDSND.SND`, the `.PES` archives and the `.BIN` and `.SS` car files.

The launcher saves [your settings](launcher/README.md#settings-and-backups) in `settings.ini` beside `Test Drive Enhanced.exe`. Each copy starts with its own defaults. To take your settings with you, close the launcher and move the whole folder.

## Launcher

Open **Game settings** and switch tabs with a click, Ctrl+Tab or Ctrl+Shift+Tab. **Apply** saves all tabs together. **Cancel** or Esc discards your edits.

**Reset to defaults** restores all three tabs without changing your file paths. Review the defaults or make further changes before you click **Apply**.

| Tab | What you can change |
| --- | --- |
| Version and Amiga | PC or Amiga preset, game rules and all 11 Amiga features |
| Graphics | Window size, fullscreen, resolution, sprite detail, frame rate and an optional CRT shader |
| Controls | Mouse controls, keyboard handling and key bindings |

**PC** turns off Amiga features and remembers your choices. **Amiga** restores them. For the Amiga showroom, gas station and replay menu together, select **Menus and stations**. With that option off, you get the DOS screens. Both versions have the same five cars. If OptiDrive cannot match the selected car’s filename to an entry on the Amiga disk, it uses the DOS station.

### CRT shaders

In a [Windows build with shaders](REFERENCE.md#optional-crt-shaders-on-windows), open **Game settings → Graphics → CRT shader (Retro Crisis)**. Start with **Low Res – Clean** for the original 320×200 picture. Choose **Dirty** for more colour blending, or try **High Res** with the enhanced road view.

Press **F12** in menus or while driving to cycle through **Off → High Res – Clean → High Res – Dirty → Low Res – Clean → Low Res – Dirty → Off**. The name appears briefly on screen. If you assigned F12 to a driving control, that control takes priority while driving.

The effect starts **Off** by default. Each launch uses the preset saved in the launcher. F12 changes only the current session and leaves the road resolution, game rules and scores alone.

### Game rules

Choose **DOS** or **Amiga** to set how you score, what qualifies you for the next stage and which high scores you see. Both use the driving simulation and clock from Test Drive Enhanced.

At each of the four gas stations, qualifying lets you continue and earns you two extra lives. The final stage ends at the dealership. Your score counts without another qualification check.

| Rules | Scoring and qualification | High scores |
| --- | --- | --- |
| DOS | Original DOS scoring. Average at least 50 mph at each stop. | `SCORES` keeps your existing DOS scores. |
| Amiga | The Amiga disk supplies the scoring formula and time limits. Reach each gas station at or before its time limit. | `SCORES.AMG` starts as a separate table. |

**Try Amiga graphics with DOS scoring.** Choose **Amiga** first, then set **Game rules** to **DOS** and click **Apply**. Selecting a preset sets its matching rules again. Changing an individual feature leaves your rules alone.

### Upgrading and keeping scores

1. Close the game and any open launchers. Keep the old folder. Back up `settings.ini` beside the old launcher and any `SCORES` and `SCORES.AMG` files in your DOS game folder.

   **Upgrading from RC1 or RC2?** Those versions shared settings with Test Drive Enhanced. Paste `%APPDATA%\Test Drive Enhanced` into File Explorer’s address bar and press Enter. Copy `settings.ini` from there and leave the original in place.

2. Extract the new [Windows ZIP](https://github.com/OptiBunny/OptiDrive/releases) into a separate folder. Copy your old `Game` and `Game Amiga` folders beside the new launcher if you used them. If you keep your game files elsewhere, leave them there.
3. To keep your settings, copy your backed-up `settings.ini` beside the new `Test Drive Enhanced.exe` before opening it. Only use a file you trust because it can change which program **Play** starts. Skip this step to start with defaults.
4. Open the new launcher. Check that **Program** points to the new `testdrive-enhanced.exe`. Check **Folder** and, if shown, **Amiga disk**. A copy of your old DOS folder already has your scores. If you set up a fresh DOS folder, copy your saved `SCORES` and `SCORES.AMG` into it. Back up any tables there before replacing them.
5. Click **Play** and check your settings and high scores. Keep any folders the new copy still uses.

Saving a qualifying name creates a missing table. If you see **SCORE NOT SAVED** or **TABLE UNAVAILABLE**, see [score recovery](launcher/README.md#score-messages).

## Controls

| Action | Default control |
| --- | --- |
| Accelerate or brake | Up or Down arrow, or keypad 8 or 2 |
| Steer left or right | Left or Right arrow, or keypad 4 or 6 |
| Steer while accelerating or braking | Keypad 7, 9, 1, 3 or Home, Page Up, End, Page Down |
| Shift up or down | A or Z |
| Toggle the gear display | D |
| Toggle gate shifting with a gamepad | O |
| Pause or leave a drive | P or Esc |
| Select gamepad or keyboard | Ctrl+J or Ctrl+K |
| Turn sound on or off | Ctrl+S or Ctrl+Q |
| Toggle fullscreen | Alt+Enter |
| Cycle CRT shaders in Windows shader builds | F12 |

On a gamepad, use the left stick or D-pad and the A button to confirm. To change the driving keys, open **Game settings → Controls**.

**High scores.** Type your name and press Enter to save. With mouse controls on, click **CANCEL** to discard the entry. Esc leaves the editor open. After about 30 seconds of inactivity, the game accepts the current entry.

### Mouse controls

Mouse controls start off. Enable **Mouse controls** on the **Controls** tab and click **Apply**. You can still use the keyboard and gamepad.

Move the pointer to steer. Hold the left button on the road to accelerate. Hold **BRAKE** to slow down and click the up or down arrow to shift. Double-click the road to pause. The [mouse guide](launcher/README.md#mouse-controls) covers menus, dashboard buttons and entering a name.

## Run

To play with the DOS defaults, double-click `testdrive-enhanced.exe` (the one with the hyphen). This leaves your launcher settings alone. See the [technical reference](REFERENCE.md#command-line-options) for more options.

## Build

The game uses C11, CMake 3.24 or newer and SDL3. The launcher also needs a C++17 compiler and wxWidgets 3.2. See [building from source](REFERENCE.md#building-from-source) for Windows, Apple Silicon and Makefile instructions.

For the code layout, timing and porting conventions, see [the engine guide](ENGINE.md). The original port and reverse-engineering material are in [test-drive-sdl3](https://github.com/kylofon/test-drive-sdl3).

## Support

Find your OptiDrive version in **About**. When reporting a problem, include the version, the options you selected and the steps to reproduce it. Omit game files, disk images, scores and personal settings. Report sensitive issues [privately](SECURITY.md).

You can [support Krzysztof Kania’s work on Test Drive Enhanced](https://buymeacoffee.com/krzysztofkania).

## License

The original port, OptiDrive code and launcher use the [MIT license](LICENSE). The Windows game with the embedded Retro Crisis presets is distributed under [GPL version 3](https://www.gnu.org/licenses/gpl-3.0.html). See the [shader credits and source instructions](licenses/CRT.md).

*Test Drive* and the original game data belong to their respective owners.

[Amiga Topaz](https://fontstruct.com/fontstructions/show/675155) by Patrick H. Lauke is licensed under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). It recreates the Amiga’s `topaz.font`. The upstream project’s only change was to convert it to 8×8 cells in [font8.c](src/amiga/font8.c). See the [font archive and notices](licenses/amiga-topaz/).
