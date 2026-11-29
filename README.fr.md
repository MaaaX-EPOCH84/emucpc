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

# EmuCPC

[English](README.md) · **Français** · [Español](README.es.md) ·
[Deutsch](README.de.md) · [Italiano](README.it.md)

Un émulateur de la gamme Amstrad CPC, dans ses deux générations : CPC 464,
664 et 6128, puis CPC 464 Plus, 6128 Plus et GX4000.

Il vise le comportement du vrai matériel jusqu'à l'horloge maîtresse (un pas
tous les 1/16 µs), et sert à deux choses :

- un émulateur ordinaire, avec fenêtre, image, son et clavier ;
- un instrument de mesure pour les développeurs et les scripts : sans
  fenêtre, piloté par un script ou par un socket local, déterministe, avec
  des traces datées de ce que fait la machine.

**État : début du développement.** Rien n'est encore utilisable.

## Pourquoi EmuCPC ?

EmuCPC a commencé comme une poignée de modifications de CPCEC, pour en
faire un instrument de mesure. Puis Roudoudou (auteur de RASM et du portage
ACE-DL) y a jeté un œil, m'a dit ce qu'il pensait de l'idée et m'a orienté
vers des émulateurs mieux construits. Quelques jours plus tard, j'avais tout
jeté et je repartais de zéro, jusqu'au 1/16 µs.

Donc si EmuCPC me prend des années, c'est entièrement sa faute ^^
Heureusement, je travaille depuis le début avec plusieurs IA, ce qui
devrait m'en épargner un bon nombre.

## Documentation

- [`docs/architecture.md`](docs/architecture.md) : l'architecture, les
  décisions qui la fondent et la stratégie de test (pour les développeurs,
  en anglais).
- [`docs/emulator_sources.md`](docs/emulator_sources.md) : les émulateurs,
  documents et suites de tests auxquels EmuCPC est confronté (en anglais).

## Construction

Il faut CMake 3.28 ou plus récent et un compilateur C++20 (GCC 13 est
employé).

```sh
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

Les exécutables Windows sont construits sous Linux avec MinGW-w64 et
essayés sous Wine :

```sh
ci/deps.sh                      # fetches SDL3 for MinGW, once
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
```

Autres préréglages : `linux-debug`, `linux-san` (AddressSanitizer et
UndefinedBehaviorSanitizer), `macos`.

Intégration continue locale, dans ses propres arbres sous `build-ci/` :
construction et tests sous Linux, construction et tests avec clang,
clang-tidy, construction avec sanitizers, construction Windows essayée sous
Wine, mêmes octets sous Linux et sous Windows, contrôles du cœur et des
copies tierces.
`ci/install-hook.sh` en fait un hook Git `pre-commit`.

```sh
ci/run.sh
```

Les tests portent les étiquettes `fast` (à chaque commit), `full` (à la
demande), `local` (ils ont besoin de données absentes de ce dépôt) et
`slow` (écartés sous les sanitizers). Le Z80 est vérifié contre
[SingleStepTests](https://github.com/SingleStepTests/z80), dont le dossier
`v1/` est cherché dans `EMUCPC_SSTS_DIR` (variable du cache de CMake,
initialisée depuis l'environnement) ; sans lui, ces tests sont sautés. Il
est aussi vérifié contre [z80test](https://github.com/raxoft/z80test) 1.2a
de Patrik Rak, dont les programmes sont dans `third_party/z80test/`,
exécutés par `emucpc-z80test` sur une imitation de Spectrum 48K, pour les
variantes Zilog, NEC et ST. Le gate array 40010 de référence est comparé
tick par tick au HDL du cœur Amstrad de [MiSTer](https://github.com/MiSTer-devel/Amstrad_MiSTer)
(`rtl/GA40010`), simulé par [Icarus Verilog](https://github.com/steveicarus/iverilog) ; ce HDL n'est pas
dans ce dépôt et il est cherché dans `EMUCPC_GA_HDL_DIR` (variable du
cache de CMake) ; sans lui ou sans `iverilog`, ces tests sont sautés.

```sh
ctest --preset linux-release -L fast    # 10 first SingleStepTests cases of each file, z80full, z80ccfscr,
                                        # 100 000 ticks of the gate array against its HDL
ctest --preset linux-release -L full    # all 1 604 000 cases, bus activity included; every z80test program;
                                        # 4 x 2 000 000 ticks of the gate array against its HDL
```

Aucune ROM n'est incluse dans ce dépôt.

## Licence

GPL-3.0-or-later (`LICENSE`). Crédits et licences tierces : `CREDITS.md`,
`third_party/VERSIONS.md`.
