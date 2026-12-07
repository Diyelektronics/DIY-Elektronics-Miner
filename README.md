# DIY Elektronics Miner


<img width="1280" height="720" alt="2026-12-07_09-19-23" src="https://github.com/user-attachments/assets/8274c09e-be89-44bf-af71-dc03cf1e56dd" />

<img width="1280" height="720" alt="2026-12-07_09-19-09" src="https://github.com/user-attachments/assets/aab7c63a-ad56-40d7-a0b9-8db62740dc97" />



**Version 1.0.0 — Initial Release**

A customized, lightweight SHA-256 cryptocurrency mining firmware for ESP32 devices, developed by DIY Elektronics and based on NerdMiner-Modded.

DIY Elektronics Miner focuses on a simplified user interface, useful mining statistics and an improved user experience without unnecessary Bitcoin market information.

## Features

- Custom DIY Elektronics startup screen
- Redesigned mining statistics display
- Live mining hashrate
- Mining share statistics
- ESP32 internal temperature monitoring
- Web-based monitoring dashboard
- Web-based configuration
- Configurable mining wallet address
- Configurable Stratum mining pool
- Wi-Fi configuration
- MQTT and Home Assistant integration
- Simplified interface without Bitcoin price monitoring
- Reduced unnecessary external API requests

## Supported Hardware

The initial release has been developed and tested on:

- ESP32-2432S028R
- 2.8-inch TFT display
- Commonly known as the Cheap Yellow Display (CYD)

Other hardware configurations inherited from the original project have not been validated with this release.

## Mining Pool Compatibility

DIY Elektronics Miner is designed for compatible SHA-256 Stratum mining pools.

Pool operators must support low-hashrate mining devices. Not all mining pools accept ESP32-based miners.

Users are responsible for selecting a compatible mining pool and providing a valid wallet address.

## Firmware Installation

Precompiled firmware and installation instructions will be provided with the release.

Advanced users can compile the source code using Visual Studio Code and PlatformIO.

The PlatformIO environment for the tested hardware is:

`ESP32-2432S028R`

## Development Goals

- Keep the miner simple and user-friendly.
- Display useful mining information.
- Reduce unnecessary background activity.
- Support compatible SHA-256 mining pools.
- Provide an educational platform for ESP32 cryptocurrency mining.

## Original Developers and Credits

DIY Elektronics Miner is a modified derivative of existing open-source mining projects.

Special thanks to:

- **Bitmaker** — Original NerdMiner V2 project.
- **HenrysCat** — NerdMiner-Modded firmware and improvements.
- **Valerio Vaccaro** — Original HAN Miner project.
- All contributing developers and third-party library authors.

Original projects:

- NerdMiner V2: https://github.com/BitMaker-hub/NerdMiner_v2
- NerdMiner-Modded: https://github.com/HenrysCat/NerdMiner-Modded
- HAN Miner: https://github.com/valerio-vaccaro/HAN

DIY Elektronics claims ownership only of its own contributions and modifications, not the original mining engine or third-party libraries.

## License

The main firmware is distributed under the MIT License.

Original copyright notices have been preserved. Third-party libraries, fonts and other components remain subject to their respective licenses.

See the LICENSE file for additional information.

## Disclaimer

This firmware is intended primarily for educational, experimental and recreational cryptocurrency mining.

Mining rewards are not guaranteed. ESP32 devices have extremely limited mining power compared with dedicated ASIC mining hardware.

The software is provided without warranty.

## Support DIY Elektronics

If you enjoy this project, consider supporting future development by buying me a coffee!

https://ko-fi.com/diyelektronics

Visit DIY Elektronics on YouTube for firmware demonstrations, ESP32 projects, Arduino tutorials and cryptocurrency mining experiments.

## Third-Party Software Attribution

DIY Elektronics Miner uses OpenFontRender by takkaO.

https://github.com/takkaO/OpenFontRender

This software is based in part on the work of the FreeType Team.

Portions of this software are copyright © The FreeType Project
(www.freetype.org). All rights reserved.

Third-party license documents are provided in the licenses directory.

---

**DIY Elektronics Miner — Version 1.0.0**

Copyright (c) 2026 DIY Elektronics (modifications)

