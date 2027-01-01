# Using the OptiDrive launcher

OptiDrive uses the launcher from Krzysztof Kania’s [Test Drive Enhanced](https://github.com/kylofon/testdrive-enhanced). The fork groups the settings into three tabs and lets you save them together.

Open **`Test Drive Enhanced.exe`**. Check **About** for **OptiDrive v1.2.0-r1**. **Source** opens Kania’s Test Drive Enhanced repository. **OptiDrive fork** at the bottom opens this project’s repository. For a first installation, start with [Windows setup](../README.md#how-to-play-on-windows).

## Before you press Play

| Field | What to select |
| --- | --- |
| Folder | Your complete DOS game folder. You should see `TDEGA.EXE` directly inside it. The default is `Game` beside the launcher. |
| Program | The copy of `testdrive-enhanced.exe` that came with this launcher. Look for the hyphen. |
| Amiga disk | Your `.adf` file, a folder containing it, or a folder of extracted Amiga files. The default is `Game Amiga` beside the launcher. |

**Play** starts the game and leaves the launcher open. If the button is grey, read the message under the paths. The launcher checks for essential files. It cannot verify that every archive and car file is complete.

The disk field appears when you choose the Amiga preset or Amiga rules. You need the disk whenever an Amiga feature or Amiga rules are active. With DOS rules and all Amiga features off, the field can remain visible without needing a disk.

## Game settings

Click **Game settings** or open a tab from the **Game settings** menu. Click another tab to switch, or press Ctrl+Tab to move forward and Ctrl+Shift+Tab to move back. Your edits stay in place as you switch.

- **Reset to defaults** restores all three tabs. You can still change individual options before saving. Your file paths, launcher preferences and scores stay intact.
- **Apply** saves all three tabs and returns to the main screen.
- **Cancel** or Esc discards changes on all tabs. Closing the launcher without applying also discards pending edits.

### Version and Amiga

Choose a preset first, then adjust the rules and individual features.

| Preset | Game rules | Amiga features |
| --- | --- | --- |
| PC | DOS | Off. The grey boxes remember your selections. |
| Amiga | Amiga | Restores your selections. All 11 are selected on a fresh setup. |

**All features** checks all 11 boxes if some or none are selected. Click it again to clear them. Neither preset changes the window size, rendering quality, mouse option or key bindings.

| Group | Options | What changes |
| --- | --- | --- |
| Menus and sound | Intro, Menus and stations, Music | Title sequence, car selection, showroom, gas stations, replay and music |
| Driving | Traffic speed, Police, Wide roads, Road signs | Traffic and police behaviour, passing lanes on parts of the first two stages, and signs |
| Graphics | Dashboards, Road projection, Sky, Cliffs | Cockpit artwork, the shape of the road, sky and rock faces |

Point at a checkbox for details. To change only the menus, choose **Amiga**, clear **All features** if necessary, select **Menus and stations**, then set **Game rules** to **DOS**. Click **Apply**.

#### Game rules

**Game rules** selects the scoring formula, the requirement for continuing at a stop and the high-score table. Both rulesets use the driving simulation and clock from Test Drive Enhanced.

DOS requires an average of at least 50 mph. Amiga uses the stage time limit on the disk. You can use Amiga rules with the PC preset or DOS rules with Amiga features. Changing presets resets the rules to the preset’s default. [Compare the two rulesets](../README.md#game-rules).

### Graphics

**Window size** and **Start in full screen** control how the game opens. Press Alt+Enter to switch during play.

| Picture setting | When to change it |
| --- | --- |
| Resolution | Lower it if driving stutters. The default is 1280×800. |
| Sprite detail | Choose **Maximum** for the most detailed artwork at every distance, or **By distance** to use smaller sprites farther away. |
| Frame rate | The default is 60 frames per second. Set it to 0 to draw as fast as the computer allows. |
| CRT shader (Retro Crisis) | Choose **Off** for the original output. Try **Low Res** for 320×200 or **High Res** for more detail. **Clean** keeps colours distinct. **Dirty** blends neighbouring colours more. |

The shader starts **Off**. It applies to the whole game, including PC and Amiga menus. **Low Res** and **High Res** change the CRT effect only. Use **Resolution** to change how much detail the game draws.

Press **F12** in the game to try the next choice in the list. After **Low Res – Dirty** it returns to **Off**. Your saved choice stays the same. A custom F12 driving control takes priority during a drive.

Use the launcher and game from the same [Windows shader build](../REFERENCE.md#optional-crt-shaders-on-windows). The option is greyed out in builds without the shaders. If the graphics device cannot run the effect, the game continues with the normal picture.

**Reset graphics** restores display defaults. Your Amiga artwork choices stay on the **Version and Amiga** tab.

### Controls

**Mouse controls** and **Original keyboard handling** both start off. By default, holding a driving key keeps it active. Original keyboard handling uses key repeat, as in the DOS game.

To rebind an action, click its key and press the new one. You can hold Shift, Ctrl or Alt with it. Choose **No key** to clear the binding. While the key prompt is open, Esc cancels that prompt. If another action already uses the key, the launcher asks before moving it.

**Reset keys** restores the default bindings. The fixed shortcuts, menus and name editor keep their own keys. See [default controls](../README.md#controls).

## Mouse controls

Turn on **Game settings → Controls → Mouse controls** and click **Apply**. The launcher remembers this for both presets. The game uses the pointer and left button.

| Action | What to do |
| --- | --- |
| Steer | Move left or right of centre. Return to the middle or the button strip to stop steering. |
| Accelerate | Hold the button on the road. Hold a left or right arrow to accelerate into a turn. |
| Brake or shift | Hold **BRAKE**. Click the up or down arrow to shift one gear. **GBOX** toggles the gear display. |
| Pause or continue | Double-click the road to pause. Click to resume or continue after a stop or crash. |
| Sound or exit | Click **SND** to toggle sound. Hold **QUIT** for 0.6 seconds to leave a drive. |
| Car selection and replay | Move up or down, then click to confirm. You can also click a replay choice directly. **BACK** returns where available. |
| High-score entry | Type or click letters. **SPC** inserts a space. `<` and `>` move the cursor. **DEL** erases the previous character. **OK** saves the name and **CANCEL** discards it. |

Moving outside the game picture releases the controls.

You can always type your name and press Enter to save. With mouse controls on, **CANCEL** discards your entry and leaves both score files unchanged. Esc leaves the editor open. After about 30 seconds of inactivity, the game accepts the current entry.

## Settings and backups

The launcher saves `settings.ini` in its own folder. Choose a folder you can write to. If the file is missing, the launcher starts with defaults. It leaves the shared `%APPDATA%\Test Drive Enhanced\settings.ini` used by RC1 and RC2 untouched.

When [upgrading OptiDrive](../README.md#upgrading-and-keeping-scores), close both programs before copying your settings and scores. If you move the whole folder, paths inside it move with the launcher. Paths outside it still point to their original locations.

To reset just the game options, use **Game settings → Reset to defaults → Apply**. To start over with fresh paths and launcher preferences too, close the launcher and rename `settings.ini`. Only restore a settings file you trust because it can change which program **Play** starts.

**File → Preferences → Always on top** keeps the launcher above other windows. To play without changing launcher settings, [start the game directly](../README.md#run).

### Score messages

Both score files live in your DOS game folder. Back up `SCORES` and `SCORES.AMG` before upgrading or restoring a table.

| Message | What to do |
| --- | --- |
| **SCORE NOT SAVED** | The new entry is on screen only. Check that you can create and replace files in the DOS game folder. The previous save remains intact. |
| **TABLE UNAVAILABLE** | The game could not read the file or tell the records apart. It skips saving. Check read access, close other programs using the file and keep a copy before restoring a backup. |

## Building the launcher

See [build instructions](../REFERENCE.md#building-the-launcher) for dependencies and commands. The [engine guide](../ENGINE.md#launcher) describes the source files.
