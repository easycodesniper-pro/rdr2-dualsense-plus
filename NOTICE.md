# Attribution and scope

DualSense Plus is an independent modification of [DualSense for RDR2 Community Edition v2.2.4](https://github.com/TochaRude/rdr2-dualsense/tree/95db7e60dda0f855d879f1509d8a3ba1dedc62b3). Original architecture and implementation by **OldKrab**. Community edition maintained by **TochaRude**.

## License scope

- **Original Plus contributions.** Copyright (c) 2026 easycodesniper-pro. The [root license](LICENSE) applies to the original Plus code, modifications, documentation, configuration tools and other material controlled by the project author. It uses The Shop’s [MIT + No Claude 1.0 template](https://github.com/the-shop/mitnc/blob/5230ebdd3ca877695d18482a0c079fd1074df595/LICENSE) (`LicenseRef-MITNC-1.0`).
- **Upstream material.** The community edition's original code and data remain under their [MIT license](LICENSES/MIT.txt), including the complete OldKrab copyright and permission notice. In files combining upstream material and Plus changes, MITNC-1.0 covers only the original Plus contributions. The third-party components below retain their own terms.
- **Earlier copies.** This change leaves prior MIT grants intact, including copies of [v1.7.0](https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/tag/v1.7.0) and [v1.8.0](https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/tag/v1.8.0) distributed under MIT.

When packaging the combined mod, include `LICENSE`, `LICENSES/MIT.txt` and `NOTICE.md` and preserve the applicable third-party notices.

## Third-party notices

- [JSON for Modern C++](https://github.com/nlohmann/json/tree/v3.11.3) v3.11.3, copyright (c) 2013–2023 Niels Lohmann. MIT.
- [stb_vorbis](https://github.com/nothings/stb), copyright (c) 2017 Sean Barrett. Included under its MIT option. The original file also contains the public-domain alternative.
- The [MIT permission and warranty text](LICENSES/MIT.txt) applies to the above components with their respective copyright notices. Original notices are retained in their source files.
- The leather and wood cues in `gear_foley.h` and the seven mechanical samples in `mechanism_foley.h` are original effects generated with Sound and edited for the controller. The optional audio preview uses only these mechanical samples. Game recordings are resolved from the player's local installation at runtime.
- The optional Create prompt tool draws a new glyph from geometric primitives. Its texture layout follows [the upstream YTD reader](https://github.com/TochaRude/rdr2-dualsense/blob/95db7e60dda0f855d879f1509d8a3ba1dedc62b3/tools/rpf8/ytd.py). It requires the player's own copy of the PS5 variant of [vStar925's PlayStation Icons Replacement 2.0](https://www.rdr2mods.com/downloads/rdr2/other/155-playstation-icons-replacement/). Both the original and patched texture dictionaries stay on the player's PC.

Game files, PlayStation icon textures, Script Hook RDR2 and Lenny's Mod Loader are not supplied or licensed by this project. Their owners retain their respective rights. This project is for single-player Story Mode only.

### Original upstream dependency notice

Third-party components:
- nlohmann/json (mod/third_party/json.hpp) - MIT License, Copyright (c) 2013-2022 Niels Lohmann
