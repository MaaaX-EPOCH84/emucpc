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
[Deutsch](README.de.md) · **Italiano**

Un emulatore della gamma Amstrad CPC, in entrambe le generazioni: CPC 464,
664 e 6128, poi CPC 464 Plus, 6128 Plus e GX4000.

Mira al comportamento dell'hardware reale fino al clock principale (un passo
ogni 1/16 µs) e ha due usi:

- un normale emulatore, con finestra, immagine, suono e tastiera;
- uno strumento di misura per sviluppatori e script: senza finestra,
  pilotato da uno script o da un socket locale, deterministico, con tracce
  datate di ciò che fa la macchina.

**Stato: sviluppo iniziale.** Non c'è ancora nulla di utilizzabile.

## Perché EmuCPC?

EmuCPC è nato come una manciata di patch su CPCEC, per farne uno strumento
di misura. Poi Roudoudou (autore di RASM e del port ACE-DL) ci ha dato
un'occhiata, mi ha detto cosa pensava dell'idea e mi ha indirizzato verso
emulatori strutturati meglio. Pochi giorni dopo avevo buttato via tutto e
ricominciavo da zero, fino a 1/16 µs.

Quindi, se EmuCPC mi porterà via anni di vita, è tutta colpa sua ^^
Per fortuna lavoro fin dall'inizio con diverse IA, il che dovrebbe
risparmiarmi parecchi di quegli anni.

## Documentazione

- [`docs/architecture.md`](docs/architecture.md): l'architettura, le
  decisioni che la motivano e la strategia di test (per sviluppatori, in
  inglese).
- [`docs/emulator_sources.md`](docs/emulator_sources.md): gli emulatori, i
  documenti e le suite di test con cui EmuCPC viene confrontato (in
  inglese).

## Compilazione

Servono CMake 3.28 o successivo e un compilatore C++20 (si usa GCC 13).

```sh
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

Gli eseguibili Windows vengono compilati su Linux con MinGW-w64 e provati
con Wine:

```sh
ci/deps.sh                      # fetches SDL3 for MinGW, once
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
```

Altri preset: `linux-debug`, `linux-san` (AddressSanitizer e
UndefinedBehaviorSanitizer), `macos`.

Integrazione continua locale, in alberi propri sotto `build-ci/`:
compilazione e test su Linux, compilazione e test con clang, clang-tidy,
compilazione con i sanitizer, compilazione Windows provata con Wine, stessi
byte su Linux e su Windows, controlli del nucleo e delle copie di terze
parti. `ci/install-hook.sh` la trasforma in un hook Git `pre-commit`.

```sh
ci/run.sh
```

I test hanno le etichette `fast` (a ogni commit), `full` (su richiesta),
`local` (richiedono dati che non sono in questo repository) e `slow`
(esclusi con i sanitizer). Lo Z80 è verificato con
[SingleStepTests](https://github.com/SingleStepTests/z80), la cui cartella
`v1/` viene cercata in `EMUCPC_SSTS_DIR` (variabile della cache di CMake,
inizializzata dall'ambiente); in sua assenza questi test vengono saltati. È
verificato anche con [z80test](https://github.com/raxoft/z80test) 1.2a di
Patrik Rak, i cui programmi sono in `third_party/z80test/`, eseguiti da
`emucpc-z80test` su un'imitazione di Spectrum 48K, per le varianti Zilog,
NEC e ST. Il gate array 40010 di riferimento è confrontato tick per tick
con l'HDL del core Amstrad di [MiSTer](https://github.com/MiSTer-devel/Amstrad_MiSTer)
(`rtl/GA40010`), simulato da [Icarus Verilog](https://github.com/steveicarus/iverilog); questo HDL non è
in questo repository e viene cercato in `EMUCPC_GA_HDL_DIR` (variabile
della cache di CMake); senza di esso o senza `iverilog`, questi test
vengono saltati.

```sh
ctest --preset linux-release -L fast    # 10 first SingleStepTests cases of each file, z80full, z80ccfscr,
                                        # 100 000 ticks of the gate array against its HDL
ctest --preset linux-release -L full    # all 1 604 000 cases, bus activity included; every z80test program;
                                        # 4 x 2 000 000 ticks of the gate array against its HDL
```

Questo repository non contiene alcuna ROM.

## Licenza

GPL-3.0-or-later (`LICENSE`). Riconoscimenti e licenze di terze parti:
`CREDITS.md`, `third_party/VERSIONS.md`.
