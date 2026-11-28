<!--
================================================================
    ______                 __________  ______
   / ____/___ ___  __  __/ ____/ __ \/ ____/
  / __/ / __ `__ \/ / / / /   / /_/ / /
 / /___/ / / / / / /_/ / /___/ ____/ /___
/_____/_/ /_/ /_/\__,_/\____/_/    \____/

EmuCPC — Amstrad CPC, CPC Plus and GX4000, down to the 1/16 µs
================================================================
Author: Maxime MARCONATO (MaaaX^^, aka EPOCH84)
================================================================
License: GNU General Public License v3.0 or later — see LICENSE.
SPDX-License-Identifier: GPL-3.0-or-later
================================================================
-->

# Credits

## Documentation

Les comportements des CRTC et du gate array s'appuient sur *The Amstrad CPC
CRTC Compendium* par Longshot (Logon System), sous licence CC BY-NC-ND 4.0.

(The behaviour of the CRTCs and of the gate array relies on *The Amstrad CPC
CRTC Compendium* by Longshot (Logon System), licensed under CC BY-NC-ND 4.0.)

## Third-party code

| Project | Author | Licence | Where |
|---|---|---|---|
| [doctest](https://github.com/doctest/doctest) | Viktor Kirilov and contributors | MIT | `third_party/doctest/` |
| [nlohmann/json](https://github.com/nlohmann/json) | Niels Lohmann and contributors | MIT | `third_party/nlohmann_json/` |
| [SDL3](https://github.com/libsdl-org/SDL) | Sam Lantinga and contributors | zlib | fetched by `ci/deps.sh`, not in the repository |

Versions, commits and checksums: `third_party/VERSIONS.md`.
