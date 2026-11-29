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

[English](README.md) · [Français](README.fr.md) · **Español** ·
[Deutsch](README.de.md) · [Italiano](README.it.md)

Un emulador de la gama Amstrad CPC, en sus dos generaciones: CPC 464, 664 y
6128, y después CPC 464 Plus, 6128 Plus y GX4000.

Busca el comportamiento del hardware real hasta el reloj maestro (un paso
cada 1/16 µs) y tiene dos usos:

- un emulador corriente, con ventana, imagen, sonido y teclado;
- un instrumento de medida para desarrolladores y scripts: sin ventana,
  controlado por un script o por un socket local, determinista, con trazas
  fechadas de lo que hace la máquina.

**Estado: desarrollo temprano.** Todavía no hay nada utilizable.

## ¿Por qué EmuCPC?

EmuCPC empezó como un puñado de parches sobre CPCEC, para convertirlo en un
instrumento de medida. Luego Roudoudou (autor de RASM y del port ACE-DL) le
echó un vistazo, me dijo lo que pensaba de la idea y me orientó hacia
emuladores mejor estructurados. Unos días después lo había tirado todo y
empezaba de cero, hasta el 1/16 µs.

Así que si EmuCPC me lleva años de mi vida, es enteramente culpa suya ^^
Por suerte, trabajo desde el principio con varias IA, lo que debería
ahorrarme unos cuantos de esos años.

## Documentación

- [`docs/architecture.md`](docs/architecture.md): la arquitectura, las
  decisiones que la sustentan y la estrategia de pruebas (para
  desarrolladores, en inglés).
- [`docs/emulator_sources.md`](docs/emulator_sources.md): los emuladores,
  documentos y baterías de pruebas con los que se contrasta EmuCPC (en
  inglés).

## Compilación

Hace falta CMake 3.28 o posterior y un compilador C++20 (se usa GCC 13).

```sh
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

Los ejecutables de Windows se compilan en Linux con MinGW-w64 y se prueban
con Wine:

```sh
ci/deps.sh                      # fetches SDL3 for MinGW, once
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
```

Otros presets: `linux-debug`, `linux-san` (AddressSanitizer y
UndefinedBehaviorSanitizer), `macos`.

Integración continua local, en sus propios árboles bajo `build-ci/`:
compilación y pruebas en Linux, compilación y pruebas con clang,
clang-tidy, compilación con sanitizers, compilación de Windows probada con
Wine, mismos bytes en Linux y en Windows, comprobaciones del núcleo y de
las copias de terceros.
`ci/install-hook.sh` la convierte en un hook `pre-commit` de Git.

```sh
ci/run.sh
```

Las pruebas llevan las etiquetas `fast` (en cada commit), `full` (bajo
demanda), `local` (necesitan datos que no están en este repositorio) y
`slow` (excluidas con los sanitizers). El Z80 se comprueba contra
[SingleStepTests](https://github.com/SingleStepTests/z80), cuya carpeta
`v1/` se busca en `EMUCPC_SSTS_DIR` (variable de la caché de CMake,
inicializada desde el entorno); sin ella, esas pruebas se omiten. También
se comprueba contra [z80test](https://github.com/raxoft/z80test) 1.2a de
Patrik Rak, cuyos programas están en `third_party/z80test/`, ejecutados por
`emucpc-z80test` sobre una imitación de Spectrum 48K, para las variantes
Zilog, NEC y ST. El gate array 40010 de referencia se compara tick a tick
con el HDL del núcleo Amstrad de [MiSTer](https://github.com/MiSTer-devel/Amstrad_MiSTer)
(`rtl/GA40010`), simulado por [Icarus Verilog](https://github.com/steveicarus/iverilog); ese HDL no está
en este repositorio y se busca en `EMUCPC_GA_HDL_DIR` (variable de la
caché de CMake); sin él o sin `iverilog`, esas pruebas se omiten.

```sh
ctest --preset linux-release -L fast    # 10 first SingleStepTests cases of each file, z80full, z80ccfscr,
                                        # 100 000 ticks of the gate array against its HDL
ctest --preset linux-release -L full    # all 1 604 000 cases, bus activity included; every z80test program;
                                        # 4 x 2 000 000 ticks of the gate array against its HDL
```

Este repositorio no incluye ninguna ROM.

## Licencia

GPL-3.0-or-later (`LICENSE`). Créditos y licencias de terceros:
`CREDITS.md`, `third_party/VERSIONS.md`.
