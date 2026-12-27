# RDR2 DualSense Plus · v1.7.0

[中文](README.md) · [Download the core update](https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/tag/v1.7.0)

DualSense Plus adds touchpad gestures, PS shortcuts, speaker effects and adaptive bow tension to **RDR2 Story Mode on Windows**. It builds on TochaRude’s community edition of OldKrab’s original mod. Use USB for controller audio and detailed haptics.

## Install

The update includes the core, optional Simplified Chinese translations, setup script, docs and licenses. Game files, loaders and icons are excluded.

1. Install [standard DualSense v2.2.4](https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4) and its prerequisites. Close the game and launcher.
2. Back up `DualSenseRDR2/DualSenseCore.dll` and `DualSenseRDR2/translations.json` in your game installation.
3. Extract Plus separately. Replace the DLL and, for Simplified Chinese, the JSON.
4. In PowerShell, from the extracted folder, point `$game` to the folder containing `RDR2.exe`. Preview the mappings with `-WhatIf`, then apply them.

```powershell
$game = 'D:\Games\RDR2'
.\tools\Configure.ps1 -GameDir $game -WhatIf
.\tools\Configure.ps1 -GameDir $game
```

Optionally add `-TuneFeedback` to the last command to enable microphone whistle detection, set the controller speaker to **100%** and tune haptics and full-travel aim resistance.

## Controls

Use gestures during free play with RDR2 in the foreground. Keep the touchpad unpressed for swipes and taps.

| Input | Action |
| --- | --- |
| Click and release within 0.5 s | Open the map by simulating a 0.7 s Options hold |
| Hold the click for 0.5 s | Eagle Eye (L3 + R3) with a light pulse. Releasing skips the map |
| Swipe left / right | Open the journal / satchel |
| Swipe up / down | Call your horse / briefly expand the radar and status display |
| Tap with two fingers and lift both within 0.35 s | Request Photo Mode (F6) |
| Tap PS / hold PS for 0.7 s | Send Alt+Z on release / Alt+F1 once for a screenshot |
| Tap / hold Create | Change camera / enter cinematic mode |
| Tap / hold Options | Pause / open the map |
| Mic mute button | Toggle whistle detection |

Aiming disables the Eagle Eye gesture and vertical swipes. PS shortcuts require RDR2 in the foreground and no held keyboard modifiers. Overlay and screenshot results depend on NVIDIA’s shortcut settings.

**Bow tension** estimates draw length from the character’s hand bones to adjust R2 resistance. The trigger keeps tightening even if the player has already pressed it all the way. When bone data drops out, a timed estimate takes over. Gun profiles shape the R2 pull and distribute the recoil pulse across the same time window. Set AimResistance=2 for full-travel L2 weight, 1 for light initial contact or 0 for none. Please report which weapon you tried and where the pull felt too light or heavy.

## Roll back

Close the game. **Run `.\tools\Configure.ps1 -GameDir $game -Restore` before removing the Plus DLL.** This reinstates the entire first backup (`DualSenseRDR2.ini.before-plus.bak`) and saves your current INI separately. Then restore your original DLL and any replaced JSON.

## Build from source

The MIT-licensed source is in [mod/](mod/) and [tools/](tools/). Use a checkout path without spaces and put WinLibs GCC 16.2.0 x64 UCRT, CMake and Ninja on your PATH. From the repository root, run `.\tools\Build.ps1`.
