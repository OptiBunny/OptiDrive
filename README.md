# OptiDrive

OptiDrive is a fork of [**Krzysztof Kania’s Test Drive Enhanced v1.2.0**](https://github.com/kylofon/testdrive-enhanced/releases/tag/v1.2.0). It focuses on quality-of-life improvements and bug fixes.

[Test Drive Enhanced](https://github.com/kylofon/testdrive-enhanced) already includes the high-resolution road view, smoother animation, the Windows launcher and 11 Amiga options.

OptiDrive groups those options on one tab, lets you choose the scoring rules separately and adds optional mouse controls. It also fixes problems with gas stations, traffic and saving high scores. The [changelog](CHANGELOG.md) credits the contributors whose code and proposed fixes went into this fork.

[Windows setup](#how-to-play-on-windows) · [Game rules](#game-rules) · [Controls](#controls) · [Launcher guide](launcher/README.md) · [Build from source](#build)

## How to play on Windows

**You need your own DOS EGA copy of Test Drive (Accolade, 1987).** Keep the complete game folder, including `TDEGA.EXE`, `CARS.TXT`, `TDSND.SND`, the `.PES` archives and the `.BIN` and `.SS` car files. You also need an Amiga disk image if you use Amiga features or rules. The download contains neither game’s data.

### Download and install

1. On [OptiDrive Releases](https://github.com/OptiBunny/OptiDrive/releases), download `OptiDrive-v1.2.0-r1-win64.zip` and its `.zip.sha256` checksum from the **same release**. Different builds can have the same filename.
2. In PowerShell, run `Get-FileHash -Algorithm SHA256 .\OptiDrive-v1.2.0-r1-win64.zip` in the download folder. Compare the hash with the one in the checksum file before extracting.
3. Right-click the ZIP and choose **Extract All**. Pick a new folder you can write to. Keep all the extracted files together.

### Where to put your game files

In File Explorer, open the extracted folder that contains `INSTALL.txt` (shown as `INSTALL` if Windows hides file extensions). **This is your OptiDrive folder.**

1. **Create a folder named `Game`** next to `INSTALL.txt`.
2. **Copy your DOS files.** Open your original DOS Test Drive folder. Press Ctrl+A to select everything inside, then Ctrl+C to copy. Open `Game` and press Ctrl+V to paste.
3. **Check the copy.** You should see `TDEGA.EXE` (or `TDEGA`) directly inside `Game`. If you have to open another folder to find it, copy that folder’s contents directly into `Game`.

**Optional Amiga disk.** Skip this step for DOS only. For Amiga features or rules, go back to your OptiDrive folder and create a second folder named `Game Amiga` beside `Game`. Put your `.adf` file in `Game Amiga` or select it in the launcher.

### Which program do I open?

Both programs are in your OptiDrive folder. If Windows hides `.exe`, look for the spaces or the hyphen.

| File | What to do |
| --- | --- |
| `Test Drive Enhanced.exe` (spaces) | **Double-click this one** to open the launcher. |
| `testdrive-enhanced.exe` (hyphen) | Leave it where it is. The launcher runs it when you click **Play**. |

In the launcher, **About** should show **OptiDrive v1.2.0-r1**. Open **Game settings**, choose **PC** or **Amiga**, then click **Apply** and **Play**.

**If Play is disabled**, check the message below the paths. **Folder** should contain `TDEGA.EXE`. **Program** should point to this copy of `testdrive-enhanced.exe`.

The launcher saves [your settings](launcher/README.md#settings-and-backups) in `settings.ini` beside `Test Drive Enhanced.exe`. Each copy starts with its own defaults. To take your settings with you, close the launcher and move the whole folder.

## Launcher

Open **Game settings** and switch tabs with a click, Ctrl+Tab or Ctrl+Shift+Tab. **Apply** saves all tabs together. **Cancel** or Esc discards your edits.

**Reset to defaults** restores all three tabs without changing your file paths. Review the defaults or make further changes before you click **Apply**.

| Tab | What you can change |
| --- | --- |
| Version and Amiga | PC or Amiga preset, game rules and all 11 Amiga features |
| Graphics | Window size, fullscreen, resolution, sprite detail and frame rate |
| Controls | Mouse controls, keyboard handling and key bindings |

**PC** turns off Amiga features and remembers your choices. **Amiga** restores them. For the Amiga showroom, gas station and replay menu together, select **Menus and stations**. With that option off, you get the DOS screens. A car without an Amiga counterpart uses its DOS station.

### Game rules

Choose **DOS** or **Amiga** to set how you score, what qualifies you for the next stage and which high scores you see. Both use the driving simulation and clock from Test Drive Enhanced.

At each of the four gas stations, qualifying lets you continue and earns you two extra lives. The final stage ends at the dealership. Your score counts without another qualification check.

| Rules | Scoring and qualification | High scores |
| --- | --- | --- |
| DOS | Original DOS scoring. Average at least 50 mph at each stop. | `SCORES` keeps your existing DOS scores. |
| Amiga | The Amiga disk supplies the scoring formula and time limits. Reach each gas station at or before its time limit. | `SCORES.AMG` starts as a separate table. |

**Try Amiga graphics with DOS scoring.** Choose **Amiga** first, then set **Game rules** to **DOS** and click **Apply**. Selecting a preset sets its matching rules again. Changing an individual feature leaves your rules alone.

### Upgrading and keeping scores

Close the game and launcher. Back up `settings.ini` beside the launcher and `SCORES` and `SCORES.AMG` in the DOS game folder if present. Keep the old installation until you have checked the new one.

Saving a qualifying name creates a missing table. Cancelling leaves both files alone. If you see **SCORE NOT SAVED** or **TABLE UNAVAILABLE**, see [score recovery](launcher/README.md#score-messages).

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

On a gamepad, use the left stick or D-pad and the A button to confirm. To change the driving keys, open **Game settings → Controls**.

### Mouse controls

Mouse controls start off. Enable **Mouse controls** on the **Controls** tab and click **Apply**. You can still use the keyboard and gamepad.

Move the pointer to steer. Hold the left button on the road to accelerate. Hold **BRAKE** to slow down and click the up or down arrow to shift. Double-click the road to pause. The [mouse guide](launcher/README.md#mouse-controls) covers menus, dashboard buttons and entering a name.

## Run

To leave the launcher settings alone, open PowerShell in the extracted folder and choose one command.

```powershell
.\testdrive-enhanced.exe --rules dos
.\testdrive-enhanced.exe --amiga all --rules amiga
.\testdrive-enhanced.exe --mouse --amiga all --rules dos
```

The last command uses all Amiga features, mouse controls and DOS scoring. See the [command-line reference](REFERENCE.md#command-line-options) for individual options and examples.

## Build

The game uses C11, CMake 3.24 or newer and SDL3. The launcher also needs a C++17 compiler and wxWidgets 3.2. See [building from source](REFERENCE.md#building-from-source) for Windows, Apple Silicon and Makefile instructions.

For the code layout, timing and porting conventions, see [the engine guide](ENGINE.md). The original port and reverse-engineering material are in [test-drive-sdl3](https://github.com/kylofon/test-drive-sdl3).

## Support

When reporting a problem, include your OptiDrive version, the options you selected and the steps to reproduce it. Omit game files, disk images, scores and personal settings. Report sensitive issues [privately](SECURITY.md).

You can [support Krzysztof Kania’s work on Test Drive Enhanced](https://buymeacoffee.com/krzysztofkania).

## License

The code is available under the [MIT license](LICENSE). *Test Drive* and the original game data belong to their respective owners.

[Amiga Topaz](https://fontstruct.com/fontstructions/show/675155) by Patrick H. Lauke is licensed under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). It recreates the Amiga’s `topaz.font`. The upstream project’s only change was to convert it to 8×8 cells in [font8.c](src/amiga/font8.c). See the [font archive and notices](licenses/amiga-topaz/).
