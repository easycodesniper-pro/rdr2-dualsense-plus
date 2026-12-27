# Attribution and scope

DualSense Plus is an independent modification of [DualSense for RDR2 Community Edition v2.2.4](https://github.com/TochaRude/rdr2-dualsense/tree/95db7e60dda0f855d879f1509d8a3ba1dedc62b3). Original architecture and implementation by **OldKrab**. Community edition maintained by **TochaRude**. The [upstream MIT license](LICENSE) is retained in full.

This repository carries the Windows mod source, build and test dependencies, and five runtime data files. It omits the upstream game asset packages, loaders and developer lab. Changes from the pinned base include progressive triggers and their tests, bow and weapon tracking, additional controller speaker effects, whistle detection, touchpad and PS controls, a Simplified Chinese menu derived from the Traditional Chinese localization, configuration tools and build instructions. The additions are distributed under the same MIT license.

## Third-party notices

- [JSON for Modern C++](https://github.com/nlohmann/json/tree/v3.11.3) v3.11.3, copyright (c) 2013–2023 Niels Lohmann. MIT.
- [stb_vorbis](https://github.com/nothings/stb), copyright (c) 2017 Sean Barrett. Included under its MIT option. The original file also contains the public-domain alternative.
- The MIT permission and warranty text in LICENSE applies to the above components with their respective copyright notices. Original notices are retained in their source files.
- The two embedded leather and wood sounds in `gear_foley.h` are original sound effects generated with Sound and edited for the controller. Other game sounds are resolved from the player's local installation at runtime.

Game files, PlayStation icon textures, Script Hook RDR2 and Lenny's Mod Loader are not supplied or licensed by this project. Their owners retain their respective rights. This project is for single-player Story Mode only.

### Original upstream dependency notice

Third-party components:
- nlohmann/json (mod/third_party/json.hpp) - MIT License, Copyright (c) 2013-2022 Niels Lohmann
