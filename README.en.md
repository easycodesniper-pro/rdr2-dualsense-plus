# RDR2 DualSense Plus · v1.8.0

[中文](README.md) · [Download the Windows x64 update][zip] · [Listen to the mechanical effects (MP3)][preview] · [Controls](#controls)

Draw a bow against a progressively heavier R2, hear your rifle’s action through the controller, and click the touchpad to open the map. DualSense Plus builds on TochaRude’s [community edition v2.2.4][upstream] of OldKrab’s original mod for **Red Dead Redemption 2 Story Mode on Windows**. Use USB for the built-in speaker and microphone. Remove mods before playing Red Dead Online.

![DualSense button and touchpad guide](docs/controller.svg)

## What's new in 1.8

- **Bow draw.** Hold L2 to aim. R2 starts with resistance and gets heavier as the character draws, even if your finger has reached the trigger stop. A single pulse in the **right grip** signals near-full draw while R2 stays loaded. Release R2 to shoot or L2 first to let down. Draw length is estimated from the distance between the character’s hand bones, with a timer as backup.
- **29 mechanical sound cues.** Hear the hammer cock, a bolt slide home or a shell click into place. The speaker uses local game audio where available and dedicated foley for missing cues. Grip feedback stays independent.
- **Quieter riding.** Use `-QuietRiding` to stop the repeating trigger pulse while keeping hoofbeats in the grips.
- **Optional Create icon.** Replace the camera prompt in a [supported PS5 icon pack](#optional-create-icon) without changing the controls.

## Install

**Upgrading from Plus 1.7?** Close the game, back up the DLL and INI, then replace only `DualSenseRDR2/DualSenseCore.dll`. This keeps your current mappings and sound levels. Run `-QuietRiding` separately if you want to turn off automatic riding pulses.

**First installation**

1. Close the game and launcher. Install the standard [`DualSenseRDR2-v2.2.4.zip`][upstream] and follow the [upstream installation guide][guide]. You need [ScriptHookRDR2 V2 and its Mod Loader][hook], plus [Lenny’s Mod Loader][lml] for the in-game settings menu and icons. Skip the experimental DS4 edition.
2. Start the base mod once and check that the controller works, then exit the game. Back up `DualSenseRDR2/DualSenseCore.dll`, `DualSenseRDR2/translations.json` and `DualSenseRDR2.ini` outside the game folder. Keep the existing `DualSenseRDR2.asi`, INI and data files.
3. Extract [`RDR2-DualSense-Plus-v1.8.0-win64.zip`][zip] separately. Copy its `DualSenseRDR2/DualSenseCore.dll` over the installed DLL. For Simplified Chinese menus, also replace `translations.json` and set `Language=zh-cn` under `[General]` in `DualSenseRDR2.ini`.

The update includes the core, optional translation, tools, documentation and licenses. Obtain the game, loaders and icon pack separately.

## Configure

Open PowerShell in the extracted update folder. Enter the directory containing `RDR2.exe` when prompted. The default command changes only the PS and touchpad mappings. Use `-WhatIf` to preview changes.

```powershell
$game = Read-Host 'Folder containing RDR2.exe'
.\tools\Configure.ps1 -GameDir $game -WhatIf
.\tools\Configure.ps1 -GameDir $game
```

For other configurations, choose one of the following commands with the game closed. You can use either command independently of the default mapping command.

| Command | What changes |
| --- | --- |
| `.\tools\Configure.ps1 -GameDir $game -QuietRiding` | Sets only `[Triggers] RidingPulse=0`. Your current `[Haptics] Horse` value and all mappings stay intact. |
| `.\tools\Configure.ps1 -GameDir $game -TuneFeedback` | Applies the mappings, enables microphone whistle detection and full-travel L2 resistance, tunes haptics, sets `RidingPulse=0` and `Horse=0.5`, and raises speaker volume to **100%**. |

Keep the DualSense audio device enabled, close DSX or DS4Windows and disable Steam Input for RDR2. Start Story Mode. Look for `Speaker+ 1.8 loaded` in `DualSenseRDR2.log` beside the game executable. F9 reloads the INI. Replacing the DLL requires a game restart.

## Controls

Use gestures during free play with the game in the foreground. Keep the touchpad unpressed for swipes and two-finger taps.

| Input | Action |
| --- | --- |
| Click and release before 0.5 s | Open the map by simulating a 0.7 s Options hold |
| Hold the click for 0.5 s | Eagle Eye (L3 + R3) with a light pulse. Releasing skips the map |
| Swipe left / right | Open the journal / satchel |
| Swipe up / down | Call your horse / briefly expand the radar and status display |
| Tap with two fingers and lift both within 0.35 s | Request Photo Mode (F6) |
| Tap PS / hold PS for 0.7 s | Send Alt+Z on release / Alt+F1 once for a screenshot |
| Tap / hold Create | Change camera / enter cinematic mode |
| Tap / hold Options | Pause / open the map |
| Mic mute button | Toggle microphone listening for whistles |

Aiming disables the Eagle Eye gesture and vertical swipes. PS shortcuts are sent only when RDR2 is in the foreground and no keyboard modifiers are held. Enable the NVIDIA overlay and match its shortcuts. Check the gallery to confirm screenshots.

Gun profiles vary R2 pull and recoil by weapon. In `[Triggers]`, set `AimResistance` to `2` for full-travel L2 resistance, `1` for light initial contact or `0` for none. When reporting how a trigger feels, include the weapon, whether you were mounted or aiming, and where in the pull the resistance changed.

## Optional Create icon

This tool targets only [vStar925’s PlayStation Icons Replacement 2.0][icons] **PS5 variant**. Back up the community edition’s `lml/DualSenseRDR2/data/gamepad_icons_pc.ytd` outside the game directory and replace it with the matching file from the PS5 pack. Keep the original menu mapping and avoid enabling a second LML override. With the game closed, preview and apply the change separately.

```powershell
.\tools\Set-CreateIcon.ps1 -GameDir $game -WhatIf
.\tools\Set-CreateIcon.ps1 -GameDir $game
```

The tool draws the Create key locally for all prompts that use the Back icon. It leaves the other 141 textures and your controls untouched. If you use another icon pack, skip this step.

## Troubleshooting

- **Xbox prompts** — confirm LML has the community mod enabled and check for duplicate replacements of `gamepad_icons_pc.ytd` or `startup_data.rpf`.
- **Haptics work but the speaker is silent** — use a USB data cable, enable the controller playback device, and check `[Haptics] Enabled=1`, `[Speaker] Mechanics=2` and a nonzero `Volume`. Keep your usual speakers or headphones for the main game audio.
- **Subtle bow tension** — hold L2, then take half a second to squeeze R2. Pressing against the physical stop can mask further changes. The `bow HID` entries log USB or Bluetooth output and controller reports, not physical force measurements.
- **Clicking while riding** — try `-QuietRiding`. If the sound persists, note the terrain, weather, equipment and whether it continues while stationary. [Report an issue](https://github.com/easycodesniper-pro/rdr2-dualsense-plus/issues) with a short log excerpt after removing private paths.

## Roll back

Close the game. **Restore the INI before removing the Plus DLL.** Run only the commands for tools you used.

```powershell
.\tools\Set-CreateIcon.ps1 -GameDir $game -Restore
.\tools\Configure.ps1 -GameDir $game -Restore
```

The icon command restores the original vStar925 PS5 file. To return to the community edition’s icons, put back your manual backup. The configuration tool restores the entire first backup (`DualSenseRDR2.ini.before-plus.bak`) and saves the current INI separately. Finally, copy back your original DLL and any replaced JSON.

## Build from source

Check out the source in a path without spaces. Add WinLibs GCC 16.2.0 x64 UCRT (including `dlltool`), CMake and Ninja to PATH. From the repository root, run `.\tools\Build.ps1` to build and test. Install only `build/DualSenseCore.dll`. The ScriptHook DLL under `build/test_reload` is for offline tests only.

[Source](mod/) · [Tools](tools/) · [MIT license](LICENSE) · [Credits and third-party notices](NOTICE.md)

[zip]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/download/v1.8.0/RDR2-DualSense-Plus-v1.8.0-win64.zip
[preview]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/download/v1.8.0/Action-1.8.mp3
[upstream]: https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4
[guide]: https://github.com/TochaRude/rdr2-dualsense/blob/v2.2.4/release/README.txt
[hook]: https://www.nexusmods.com/reddeadredemption2/mods/1472
[lml]: https://www.rdr2mods.com/downloads/rdr2/tools/76-lennys-mod-loader-rdr/
[icons]: https://www.rdr2mods.com/downloads/rdr2/other/155-playstation-icons-replacement/
