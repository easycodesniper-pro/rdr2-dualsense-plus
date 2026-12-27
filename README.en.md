# RDR2 DualSense Plus

**A DualSense controller mod for Red Dead Redemption 2 Story Mode on Windows.**

Feel the bowstring tighten under your trigger finger and the change in hoofbeats as your horse crosses a wooden bridge. Hear a rifle bolt slide home through the controller speaker. Use the touchpad to open the map, journal or satchel. You can even whistle into the controller microphone to call your horse.

[Download Plus][download] · [Setup guide](docs/setup.en.md) · [Controls](#controls) · [Troubleshooting](docs/setup.en.md#troubleshooting) · [中文](README.md)

## Features

| In the game | On the controller |
| --- | --- |
| Walking and riding | Each foot or hoof landing triggers a response in the grips. Snow, gravel, wooden planks and shallow water feel different. |
| Firearms and bows | Trigger resistance, the break and recoil vary by weapon. R2 gets heavier as the character draws a bow. The right grip pulses once near full draw. |
| Weapon handling | Hear draws, holstering, hammer clicks, bolt travel and reloading through the speaker, with separate feedback in the grips. [Listen to a 7-second sample][audio] |
| Fishing and roping | Feel casts and bites on R2 and line tension on L2. Both triggers respond when a lassoed target struggles. |
| Weather and health | Feel raindrops, thunder, shivering in the cold and a heartbeat at low health. Adjust footsteps, hoofbeats and weather independently. |
| Lightbar and LEDs | Dead Eye turns the lightbar amber, Eagle Eye turns it ice blue, and a wanted level triggers alternating red and blue. The five player LEDs can show remaining ammunition. |
| Aiming and shortcuts | Fine-tune free aim with optional gyro controls, use touch gestures for common actions and open the NVIDIA overlay or take screenshots with the PS button. |

## What Plus adds

[OldKrab’s original mod][original] and [TochaRude’s community edition][upstream] provide controller input, environmental haptics, lighting and in-game settings. Plus tunes trigger curves by firearm, estimates bow tension from the distance between the character’s hands and times weapon sounds to draw and holster actions. It also improves whistle detection and adds touchpad gestures, PS shortcuts, Simplified Chinese menus and an optional [Create button prompt](docs/setup.en.md#optional-create-icon).

## Getting started

Use a **DualSense or DualSense Edge** on Windows. Bluetooth supports adaptive triggers, haptics and lighting. Connect with a **USB data cable** to use the built-in speaker or microphone.

1. Follow the [installation guide](docs/setup.en.md#first-installation) to install the loaders and the standard [DualSense for RDR2 community edition][upstream]. The Plus download contains the enhanced core, localization and tools.
2. Close the game, back up the original files and replace the core with the one from the [Plus release][download]. [Choose your mappings and feedback settings](docs/setup.en.md#configure).
3. Enter Story Mode and adjust feedback under **Settings → Controls → Controller → DualSense**. The in-game menu and PlayStation button prompts require Lenny’s Mod Loader.

> Story Mode only. Remove mods before playing Red Dead Online.

## Controls

![Controller layout showing Create to the left of the touchpad, Options to the right and PS between the sticks.](docs/controller.svg)

These bindings use the Plus mapping preset. **Click** the touchpad for the map or Eagle Eye. For swipes and two-finger taps, touch the surface without pressing down.

| Input | Action |
| --- | --- |
| Click and release the touchpad | Open the map |
| Hold the touchpad click for 0.5 s | Activate Eagle Eye with a short confirmation pulse |
| Swipe left / right | Journal / satchel |
| Swipe up / down | Call your horse / briefly expand the radar and status display |
| Tap with two fingers and lift both within 0.35 s | Photo Mode (F6) |
| Tap / hold Create | Change camera / cinematic mode |
| Tap / hold Options | Pause / map |
| Tap PS / hold PS for 0.7 s | NVIDIA overlay (Alt+Z) / screenshot (Alt+F1) |
| Mic mute button | Pause or resume microphone listening |

Gestures work during free play. Aiming disables the Eagle Eye gesture and vertical swipes. PS shortcuts require the game in the foreground and the NVIDIA overlay enabled with matching key bindings.

## Development and support

[Build from source](docs/setup.en.md#build-from-source) · [Trigger profiles](mod/src/trigger_profiles.h) · [Mechanical sound mapping](mod/src/mechanism.h) · [Report an issue][issues] · [Release notes][history]

## License and credits

Original Plus contributions are available under the [MIT + No Claude license (MITNC-1.0)](LICENSE). This source-available license excludes Anthropic and the other parties defined in Section 2. Independent users can choose their own development tools subject to that section.

The upstream mod retains its [original MIT license](LICENSES/MIT.txt). Third-party components keep their respective licenses. Copies previously distributed under MIT retain those terms. See [license scope and third-party notices](NOTICE.md).

Thanks to OldKrab, TochaRude and vStar925, the creator of the optional PS5 icon pack.

[download]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/latest
[history]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases
[issues]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/issues
[audio]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/download/v1.8.0/Action-1.8.mp3
[original]: https://github.com/OldKrab/rdr2-dualsense
[upstream]: https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4
