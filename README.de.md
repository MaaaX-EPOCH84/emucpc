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

[English](README.md) · [Français](README.fr.md) · [Español](README.es.md) ·
**Deutsch** · [Italiano](README.it.md)

Ein Emulator der Amstrad-CPC-Reihe in beiden Generationen: CPC 464, 664 und
6128, danach CPC 464 Plus, 6128 Plus und GX4000.

Er zielt auf das Verhalten der echten Hardware bis hinunter zum Haupttakt
(ein Schritt alle 1/16 µs) und hat zwei Verwendungen:

- ein gewöhnlicher Emulator mit Fenster, Bild, Ton und Tastatur;
- ein Messinstrument für Entwickler und Skripte: ohne Fenster, gesteuert
  über ein Skript oder einen lokalen Socket, deterministisch, mit
  zeitgestempelten Aufzeichnungen dessen, was die Maschine tut.

**Stand: frühe Entwicklung.** Noch ist nichts benutzbar.

## Warum EmuCPC?

EmuCPC begann als eine Handvoll Patches für CPCEC, um daraus ein
Messinstrument zu machen. Dann hat Roudoudou (Autor von RASM und der
ACE-DL-Portierung) einen Blick darauf geworfen, mir gesagt, was er von der
Idee hielt, und mich auf besser strukturierte Emulatoren hingewiesen. Ein
paar Tage später hatte ich alles weggeworfen und von vorn angefangen, bis
hinunter zur 1/16 µs.

Wenn EmuCPC mich also Jahre meines Lebens kostet, ist es ganz allein seine
Schuld ^^
Zum Glück arbeite ich von Anfang an mit mehreren KIs, was mir einige
dieser Jahre ersparen dürfte.

## Dokumentation

- [`docs/architecture.md`](docs/architecture.md): die Architektur, die
  Entscheidungen dahinter und die Teststrategie (für Entwickler, auf
  Englisch).
- [`docs/emulator_sources.md`](docs/emulator_sources.md): die Emulatoren,
  Dokumente und Testsuiten, an denen EmuCPC gemessen wird (auf Englisch).

## Bauen

Benötigt CMake 3.28 oder neuer und einen C++20-Compiler (verwendet wird
GCC 13).

```sh
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

Windows-Programme werden unter Linux mit MinGW-w64 gebaut und unter Wine
getestet:

```sh
ci/deps.sh                      # fetches SDL3 for MinGW, once
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
```

Weitere Presets: `linux-debug`, `linux-san` (AddressSanitizer und
UndefinedBehaviorSanitizer), `macos`.

Lokale kontinuierliche Integration, in eigenen Bäumen unter `build-ci/`:
Bauen und Testen unter Linux, Bauen und Testen mit clang, clang-tidy,
Bauen mit Sanitizern, Windows-Build unter Wine getestet, gleiche Bytes
unter Linux und Windows, Prüfungen des Kerns und der Kopien von
Drittprojekten.
`ci/install-hook.sh` macht daraus einen Git-`pre-commit`-Hook.

```sh
ci/run.sh
```

Die Tests tragen die Labels `fast` (bei jedem Commit), `full` (auf
Anforderung), `local` (sie brauchen Daten, die nicht in diesem Repository
liegen) und `slow` (unter den Sanitizern ausgelassen). Der Z80 wird gegen
[SingleStepTests](https://github.com/SingleStepTests/z80) geprüft, dessen
Ordner `v1/` in `EMUCPC_SSTS_DIR` gesucht wird (CMake-Cache-Variable, aus
der Umgebung vorbelegt); fehlt er, werden diese Tests übersprungen. Er wird
außerdem gegen [z80test](https://github.com/raxoft/z80test) 1.2a von Patrik
Rak geprüft, dessen Programme in `third_party/z80test/` liegen und von
`emucpc-z80test` auf einem nachgebildeten Spectrum 48K ausgeführt werden,
für die Varianten Zilog, NEC und ST. Das Referenzmodell des Gate Arrays
40010 wird Tick für Tick mit dem HDL des Amstrad-Kerns von
[MiSTer](https://github.com/MiSTer-devel/Amstrad_MiSTer) (`rtl/GA40010`) verglichen, simuliert
von [Icarus Verilog](https://github.com/steveicarus/iverilog); dieses HDL liegt nicht in diesem
Repository und wird in `EMUCPC_GA_HDL_DIR` gesucht (CMake-Cache-Variable);
fehlt es oder fehlt `iverilog`, werden diese Tests übersprungen.

```sh
ctest --preset linux-release -L fast    # 10 first SingleStepTests cases of each file, z80full, z80ccfscr,
                                        # 100 000 ticks of the gate array against its HDL
ctest --preset linux-release -L full    # all 1 604 000 cases, bus activity included; every z80test program;
                                        # 4 x 2 000 000 ticks of the gate array against its HDL
```

Dieses Repository enthält kein ROM.

## Lizenz

GPL-3.0-or-later (`LICENSE`). Danksagungen und Lizenzen von Drittprojekten:
`CREDITS.md`, `third_party/VERSIONS.md`.
