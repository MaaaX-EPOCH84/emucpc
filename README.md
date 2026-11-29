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

**English** · [Français](README.fr.md) · [Español](README.es.md) ·
[Deutsch](README.de.md) · [Italiano](README.it.md)

An emulator of the Amstrad CPC range, both generations: CPC 464, 664 and
6128, then CPC 464 Plus, 6128 Plus and GX4000.

It aims at the behaviour of the real hardware, down to the master clock
(one step every 1/16 µs), and has two uses:

- an ordinary emulator, with a window, picture, sound and keyboard;
- a measuring instrument for developers and scripts: without a window,
  driven by a script or a local socket, deterministic, with timed traces of
  what the machine does.

**Status: early development.** Nothing is usable yet.

## Why EmuCPC?

EmuCPC began as a handful of patches on top of CPCEC, to turn it into a
measuring instrument. Then Roudoudou (author of RASM and of the ACE-DL port)
had a look, told me what he thought of the idea, and pointed me to
better-structured emulators. A few days later I had thrown everything away
and started again from scratch, down to the 1/16 µs.

So if EmuCPC takes years of my life, it is entirely his fault ^^
Fortunately, I have been working with several AIs all along, which should
spare me a good few of those years.

## Documentation

- [`docs/architecture.md`](docs/architecture.md): the architecture, the
  decisions behind it and the test strategy (for developers).
- [`docs/emulator_sources.md`](docs/emulator_sources.md): the emulators,
  documents and test suites EmuCPC is checked against.

## Building

Needs CMake 3.28 or later and a C++20 compiler (GCC 13 is used).

```sh
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

Windows executables are built on Linux with MinGW-w64 and tested under Wine:

```sh
ci/deps.sh                      # fetches SDL3 for MinGW, once
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
```

Other presets: `linux-debug`, `linux-san` (AddressSanitizer and
UndefinedBehaviorSanitizer), `macos`.

Local continuous integration, in its own trees under `build-ci/`: Linux
build and tests, clang build and tests, clang-tidy, sanitizer build,
Windows build under Wine, same bytes under Linux and Windows, checks of
the core and of the third-party copies. `ci/install-hook.sh` makes it a Git pre-commit hook.

```sh
ci/run.sh
```

Tests are labelled `fast` (every commit), `full` (on demand), `local`
(they need data that is not in this repository) and `slow` (left out
under the sanitizers). The Z80 is checked against
[SingleStepTests](https://github.com/SingleStepTests/z80), whose `v1/`
folder is looked for in `EMUCPC_SSTS_DIR` (CMake cache variable,
initialised from the environment); without it those tests are skipped.
It is also checked against [z80test](https://github.com/raxoft/z80test)
1.2a of Patrik Rak, whose programs are in `third_party/z80test/`, run by
`emucpc-z80test` on a stand-in for a 48K Spectrum, for the Zilog, NEC and
ST variants. The reference 40010 gate array is compared tick by tick
with the HDL of the Amstrad core of [MiSTer](https://github.com/MiSTer-devel/Amstrad_MiSTer) (`rtl/GA40010`), simulated
by [Icarus Verilog](https://github.com/steveicarus/iverilog); that HDL is not in this repository and is
looked for in `EMUCPC_GA_HDL_DIR` (CMake cache variable); without it or
without `iverilog`, those tests are skipped.

```sh
ctest --preset linux-release -L fast    # 10 first SingleStepTests cases of each file, z80full, z80ccfscr,
                                        # 100 000 ticks of the gate array against its HDL
ctest --preset linux-release -L full    # all 1 604 000 cases, bus activity included; every z80test program;
                                        # 4 x 2 000 000 ticks of the gate array against its HDL
```

No ROM is included in this repository.

## Licence

GPL-3.0-or-later (`LICENSE`). Credits and third-party licences:
`CREDITS.md`, `third_party/VERSIONS.md`.
