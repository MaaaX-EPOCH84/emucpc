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

# EmuCPC architecture

Architecture of EmuCPC, an Amstrad CPC and Plus emulator written from
scratch. It rests on my reading of the sources of other emulators, of the
test suites and of the protocols, on Amstrad's documents, and on
measurements made on my 6128 Plus. It was written before any code. § 10
lists the decisions, all of them mine. Each recommendation says what it
rests on.

Markers used for claims: **[read]** in the cited source; **[measured]** on
a real machine, which machine and when being given; **[deduced]**
reasoning from the sources, not tested; **[reported]** given by a third
party, not rechecked; **[observed]** on my workstation, on the date given.

Abbreviated references, cited in square brackets with their section:

| Sigil | Source |
|---|---|
| [Compendium] | *The Amstrad CPC CRTC Compendium* v1.11, Longshot (Logon System), CC BY-NC-ND 4.0: http://logon.system.free.fr/down/ACCC1.11-FR.pdf (French), `…/ACCC1.11-EN.pdf` (English). "p." is a page of the **French edition**; the English edition is at most one page away |
| [AV4] | "Arnold V" specification of the Plus ASIC, Amstrad, issue 1.4, March 1990, HTML by Kevin Thacker (transcription by Rob Scott and Paul Fairman): https://web.archive.org/web/20231129175111/http://cpctech.cpcwiki.de/docs/arn5new.html; "§" is a section of the document |
| [AV5] | Same, issue 1.5, 10 April 1990: https://web.archive.org/web/20221206073427/http://cpctech.cpcwiki.de/docs/arnold5a.html |
| [XHW] | "Extra CPC Plus Hardware Information" (cpctech), behaviours found by running tests on a real 6128 Plus; cited by paragraph title: https://web.archive.org/web/20260519065604/http://cpctech.cpcwiki.de/docs/cpcplus.html |
| [DIF] | "CPC+ Differences" (cpctech): https://web.archive.org/web/20260519072336/http://cpctech.cpcwiki.de/docs/cpcpdiff.html |
| [SMP] | Service manual 464 Plus, 6128 Plus, GX4000, MM12, CM14 (Amstrad), scanned: https://oldwiki.cpcwiki.eu/manuals/Service%20Manual%20Amstrad%20Plus.zip; "p." is a page of the PDF |
| [SM6] | Service manual CPC 6128, CTM644, GT65 (Amstrad), scanned: https://oldwiki.cpcwiki.eu/manuals/service.manual.cpc6128.ctm644.gt65.zip; "p." is a page of the PDF |
| [ACID] | Amstrad Cartridge Identification Device, reverse-engineered by nocash (Martin Korth), 2010, Verilog by Octoate and Nilquader: https://oldwiki.cpcwiki.eu/index.php/Amstrad_Cartridge_Identification_Device, https://oldwiki.cpcwiki.eu/index.php/Verilog_implementation_of_the_ACID_chip; "noacid": https://oldwiki.cpcwiki.eu/imgs/f/f9/NoAcid_sch.png |
| [PIN] | Pinouts on CPCWiki: https://oldwiki.cpcwiki.eu/index.php/Connector:Cartridge_Slot_(CPC_Plus_only), https://oldwiki.cpcwiki.eu/index.php/Connector:Expansion_port |
| [DEC] | Public state of decapping, from my web search of 2026-11-20 [reported]; AY-3-8910 reverse-engineered by lvd: https://github.com/lvd2/ay-3-8910_reverse_engineered (GPL-3.0) |
| [CSL] | CSL (*CPC Script Language*) v1.5, Longshot, September 2026: https://shaker.logonsystem.eu/ssmcsl (v1.6 of November 2026, served there since, adds a `joystick` command) |
| [SSM] | SSM (*ScreenShot Management*) v1.2, Longshot, September 2026: https://shaker.logonsystem.eu/Shaker_CSL/SSM-STANDARD-EN.pdf |
| [Shaker] | SHAKER 2.7, Longshot, CRTC test suite and its photos of real machines: https://shaker.logonsystem.eu/ |
| [SSTS] | SingleStepTests z80, commit `ebe1875`: https://github.com/SingleStepTests/z80 |
| [z80test] | z80test 1.2a, Patrik Rak: https://github.com/raxoft/z80test |
| [ACE-DL API] | Remote-control API documentation of ACE-DL (`WEBAPI.md`), Roudoudou, received 2026-11-18; not published online at the time of writing |
| [CPCCore] | https://github.com/Tom1975/CPCCore, commit `44972bf733` |
| [Sugarbox] | https://github.com/Tom1975/SugarboxV2, commit `4fdb5b7100` |
| [CLK] | Clock Signal, Thomas Harte: https://github.com/TomHarte/CLK, commit `85283342eb` |
| [chips] | Andre Weissflog: https://github.com/floooh/chips, commit `7ef8776f63` |
| [Caprice32] | https://github.com/ColinPitrat/caprice32, commit `a0d78f0f7c` |
| [Arnold] | Arnold, Kevin Thacker, unofficial mirror: https://github.com/burzumishi/arnold, commit `b1b917c0bc` |
| [Xcpc] | https://github.com/ponceto/xcpc-emulator, commit `ded006a69a` |
| [MAME] | https://github.com/mamedev/mame, commit `cfe5c78bcb` |
| [MiSTer] | Amstrad core for MiSTer: https://github.com/MiSTer-devel/Amstrad_MiSTer, commit `6c2c39b660` |
| [AGA] | AMSGateArray: https://github.com/codedchip/AMSGateArray, commit `4fb8c86164` |
| [CPCEC] | CPCEC 20261030, César Nicolás-González: http://cngsoft.no-ip.org/cpcec.htm |
| [SRC] | [`docs/emulator_sources.md`](emulator_sources.md): every source above, with its licence |
| [WEB] | GitHub repositories (SPDX licence, latest release, last push, read through the GitHub API), PyPI, the SDL3 wiki, the Dear ImGui wiki, the CMake documentation, the MCP specification; consulted on 2026-11-20; addresses given in § 0.1, § 6.1, § 6.5 and § 9.2 |

None of the cited documents is copied into the repository (§ 9.3).

Cross-references: "§ 3.7" (with a space) is a section of this document;
"[AV5 §2.6]" (sigil, no space) is a section of the cited document;
"[Compendium p. 46]" is a page of the Compendium; "[CLK
`Machines/AmstradCPC/AmstradCPC.cpp`]" is a file in an emulator's source
tree. The identifiers F, E, D, P, O (§ 1) and Q (§ 7) belong to this
document; R1-R32 and S1-S13 are defined in Appendix A. Points and stages of
my earlier CPCEC-based EmuCPC (archived, not published) are always written
"point P4 of my earlier CPCEC-based EmuCPC". "M4 Board" is the expansion
board; "M4" alone or "milestone M4" is the milestone of § 8.

---

## 0. Fixed decisions and what they entail

| Decision | Consequences for the architecture |
|---|---|
| **Written from scratch**, no code from CPCEC *(decision, MaaaX, 2026-11-20)* | The functions of the batch mode of my earlier CPCEC-based EmuCPC (archived, not published; points P7 to P34) are rewritten. The functions its batch-mode documentation lists and **our own test cartridges** (`banks`, `dump`, `border_out`, `playcity_read`, `.asm` sources and `.cpr` images, plus those still to be written) are the parity reference; only our own cartridges go into the **public** repository. Test cartridges from another project of mine are used for **local tests only, never published**: they belong to a different project *(decision, MaaaX, 2026-11-20)*; § 5.5, § 9.4. No fingerprint and no per-title setting, unlike [CPCEC `cpcec.c`] (for example the "kludge fingerprint" comment, or the detection of R0 = 7 or 39 to change the timing): the titles it names are test cases. No "power-up boost" (in [CPCEC `cpcec.c`], `POWER_BOOST1`, on by default, the RAM-clearing `LDIR` at power-up is shortcut): start-up lasts as long as it lasts on the machine. My earlier CPCEC-based EmuCPC (local tag `archive/cpcec-2026-11-20`) is a **differential witness**, not a truth (§ 5.6). |
| **C++20** *(decision, MaaaX, 2026-11-20)* | Why, and how it is used without memory safety at compile time: § 0.1. |
| **CMake** and the local toolchain of my earlier CPCEC-based EmuCPC *(decision, MaaaX, 2026-11-20)* | gcc under Linux; Windows through MinGW-w64, tested under Wine (point P16 of my earlier CPCEC-based EmuCPC); `ci/run.sh` and a `pre-commit` hook that accepts a commit only on a green CI (point P17 of the same); macOS through GitHub Actions (`macos-15-intel` and `macos-15` on ARM), since the public repository exists (§ 2.1, § 8 milestone M0). |
| **Time step of 1/16 µs** (62.5 ns) *(decision, MaaaX, 2026-11-20)* | The 73 behaviours below the microsecond that the Compendium describes (my count) are requirements. The 40010 sequencer described by the HDL of MiSTer and AMSGateArray ([MiSTer `rtl/GA40010/ga40010.sv`], [AGA `Verilog/Sequencer.v`]) is the reference, rewritten from an understanding of it and not transcribed (§ 9). The Z80 wait states arise from the phases, not from rounding constants. On the Plus the master clock is 40 MHz, but every observable output falls on the 62.5 ns grid (§ 3.1): the step holds for it too. **Speed** is the main risk (×50 = 800 M ticks per second): two models of the video domain (a reference model at the tick, a fast model by batches), kept equivalent by tests, and a measurement milestone from the start (§ 3.11, § 8). |
| **Socket protocol** modelled on ACE-DL's *(decision, MaaaX, 2026-11-20)* | Requirements S1 to S13 (Appendix A), modelled on [ACE-DL API]; a server that is only a front for the command core (§ 6.3), also opened by the graphical instance for the mixed mode (§ 6.5). |
| **Three ways to drive it**: our language, CSL v1.5, SSM v1.2 *(decision, MaaaX, 2026-11-18)* | One command core, three readers; SSM detection in the Z80 decoder (R1, [SSM]). |
| **Integrated tools**, modular *(decision, MaaaX, 2026-11-20)* | A tool interface (abstract class `Tool`) and a compile-time registry; tools go through the command core, never through the machine's fields (§ 6.4). |
| **Interface: Dear ImGui (docking branch) on SDL3** *(decision, MaaaX, 2026-11-20)* | SDL3 provides window, sound, keyboard, gamepads, file dialogs; Dear ImGui the dockable and detachable windows; rendering through OpenGL 3.3 (§ 6.1, § 10 point 14); ready-made widgets for the hex editor, the code editor and the graphs (§ 6.4); everything compiles with the same C++ toolchain, MinGW and Wine included. |
| **Interface: three independent settings**: mode (user or developer), look (enhanced or simple, with a light, dark or colour theme), CPC screen (tube or sharp) *(decision, MaaaX, 2026-11-28, replacing the "two faces" of 2026-11-20)* | One interface shell on one `Session`, each setting switched on the fly; the tube screen goes through a shader chain (GLSL on OpenGL 3.3) that touches neither `png` nor `raw`; a separate visual-design milestone (§ 6.2, milestone MV). |
| **Human + agent mixed mode** *(decision, MaaaX, 2026-11-20)* | The graphical instance opens the socket locally; human and agent go through the same queue of the core; control levels and a replayable log (§ 6.5). |
| **OpenGL 3.3 rendering**, **doctest tests**, **nlohmann/json for JSON**, **MCP adapter in Python** on the official `mcp` SDK (§ 10 points 14 to 16) *(decision, MaaaX, 2026-11-20)* | SDL_GPU as a fallback behind the `Presenter` interface (§ 6.1); doctest for unit tests, benches as programs declared to ctest (§ 5); nlohmann/json outside the core (§ 5); `emucpc-mcp` outside the CMake build (§ 6.5). Settled at milestone M0: the `-posix` variant of MinGW, `libwinpthread` linked statically (§ 0.1); still to check: OpenGL under Wine (§ 6.1). |
| **Real machines: judges only**, where the sources disagree or are silent *(decision, MaaaX, 2026-11-19)* | Every disagreement is a named setting (`Quirks`, § 2.4), with a written default, the source that prevails and a planned test on the machine (§ 3.7, § 7); order of authority per chip (§ 3.12). My machines: 6128 Plus (CRTC 3, ASIC 40489), 6128 (CRTC 0 UMC UM6845, gate array 40010 36AA), 464 (CRTC 1 UMC UM6845R, gate array 40008); the 1/16 µs difference between the 40008 and the 40010 can be measured on them. No CRTC 2 and no type 4 (40226) is confirmed on my bench: until one is, these types are judged only by the Compendium and Shaker. Bench: M4 Board, Rigol DHO804 oscilloscope, Hantek 6022BL (oscilloscope and logic analyser), flash cartridge (§ 5.7). |
| **Public project**, licence **GPL-3.0-or-later** *(decision, MaaaX, 2026-11-20)* | Dependencies under compatible licences, checked in CI (§ 9.2); nothing derived textually from a source that forbids it: the Compendium is cited but not paraphrased in the repository, GPL code is read and rewritten, Amstrad's documents are cited without being copied (§ 9.3); no ROM and no test binary of doubtful origin in the repository (§ 9.4). |
| **Public repository `MaaaX-EPOCH84/emucpc` with a fresh history**, commits under the identity `MaaaX-EPOCH84`; the work on CPCEC stays local (tag `archive/cpcec-2026-11-20`, branch `archive/cpcec`, a full backup bundle) *(decision, MaaaX, 2026-11-20)* | The differential against my earlier CPCEC-based EmuCPC (§ 5.6) runs only locally, never on the public CI; nothing of its history enters the public repository (§ 9.5). |

### 0.1 C++20: why, and what we do with it

**Why C++20.** It is the language I practise; Rust, the other candidate I
examined, I would have had to learn *(decision, MaaaX, 2026-11-20)*. Dear
ImGui and SDL3, written in C++ and C, are used directly, with no binding
from one language to another. The build chain of my earlier CPCEC-based
EmuCPC (points P14 to P17: CMake, MinGW, Wine, local CI, hook) is reused as
is. The price: no memory safety at compile time, compensated by what
follows.

**Toolchain** [observed on my workstation, 2026-11-20]: gcc 13.3 under
Linux (Linux Mint 22.3, based on Ubuntu 24.04), MinGW-w64 GCC 13, CMake
3.28, clang 18 and clang-tidy 18. The MinGW of my workstation exists in a
`-win32` (default) and a `-posix` threading variant: the `-posix` variant is chosen
so that `std::thread` and `std::mutex` behave as under Linux [deduced],
with `libwinpthread` and the C++ library linked statically, so that the
executable imports only `KERNEL32.dll` and `msvcrt.dll` [observed,
2026-11-21]. macOS: Apple clang and libc++, through GitHub Actions.

**Compensations, all checked by the CI:**

- Warnings as errors on our code: `-Wall -Wextra -Wpedantic
  -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Werror`; the
  copies in `third_party/` are included as system headers, so their
  warnings do not block ours.
- An ASan + UBSan build (`-fsanitize=address,undefined
  -fno-sanitize-recover=all`: any UB fails the test) on the fast tests,
  like the `EMUCPC_SANITIZE` option of my earlier CPCEC-based EmuCPC
  (point P6).
- `-D_GLIBCXX_ASSERTIONS` in Debug and under sanitizers: bounds checked by
  `operator[]` of `std::vector`, `std::array` and `std::span`; our memory
  accessors (arena, pages) check their indices with `assert` in the same
  builds. None of this in the release build (P1).
- A second Linux build with clang 18 and libstdc++, on the fast tests and
  the core checks: clang generates different code (for instance the
  terminate handler of a `noexcept` function that calls something that may
  throw references `__cxa_begin_catch`, which the core check forbids, where
  gcc references nothing) [observed, 2026-11-25 and 2026-11-28]. clang-tidy
  reads the compile commands of this build.
- clang-tidy on the core and the session: `bugprone-*`, `performance-*`,
  `cppcoreguidelines-owning-memory`, `cppcoreguidelines-no-malloc`,
  `cppcoreguidelines-avoid-non-const-global-variables` (no mutable global
  state: all the state is in the machine, a condition of determinism).
- No owning raw pointer: `std::unique_ptr` at the edges only (window,
  server, tools); values and indices in the core.
- Unsigned arithmetic of explicit width in the core (`std::uint8_t`,
  `std::uint16_t`, `std::uint64_t`); the promotions to `int` that C++
  performs are flagged by `-Wconversion` and written explicitly (a signed
  overflow or an over-wide shift is UB, caught by UBSan).

**State as values.** `Machine` is a value type, copyable and comparable
(defaulted `operator==`), with no internal pointer: a copy is a snapshot,
a comparison is a test (§ 4).

**What we use from C++20**: concepts (`Bus`, `Probe`, § 2.2 and § 4.4),
`std::span`, designated initialisers (test configurations), `constexpr`
tables (tables of the fast model, volume scale, command table), `<bit>`
(`std::bit_cast`, `std::popcount`, `std::endian`), defaulted
`operator<=>` and `operator==`.

**What we avoid**: modules (CMake 3.28 supports them only from GCC 14
[read, `cmake-cxxmodules(7)` of CMake 3.28,
https://cmake.org/cmake/help/v3.28/manual/cmake-cxxmodules.7.html,
consulted on 2026-11-20]); coroutines (no use for them); `std::format` in
the core; `std::jthread` (absent from Apple's libc++ on GitHub's macOS
images [observed, 2026-11-25]; `std::thread` and a stop flag are enough); `<random>` (its
distributions have no mandated algorithm, § 4.3).

**Exceptions.** The core neither throws nor catches any; its errors are
values (`std::optional`, a small home-made `Result<T, E>`, since
`std::expected` is C++23); its step functions are `noexcept`. The rule is
checked through the symbols (neither `__cxa_throw` nor `__cxa_begin_catch`
in its libraries, § 2.1) rather than by `-fno-exceptions`, so as not to
compile the same standard-library templates under two regimes. At the
edges (files, socket, interface) an exception is allowed and converted to
a `CommandError` at the door of the session.

**RTTI**: not used (neither `dynamic_cast` nor `typeid`), left enabled.

**Headers or libraries**: one static library per target (§ 2.1); public
headers hold only value types and declarations; the hot templates
(`Cpu::step<B>`, `Machine::run<P>`) are defined in implementation headers
(`*_impl.hpp`) included only where they are instantiated, explicitly, for
the known buses and probes (§ 2.2, § 4.4), which bounds compile time; LTO
in the release build.

---

## 1. Requirements

Each requirement carries an identifier used in the tests and the plan.

### 1.1 Functions

| Id | Requirement | Source |
|---|---|---|
| F1 | Models 464, 664, 6128, 464 Plus, 6128 Plus, GX4000; RAM from 64 to 2,112 KB and the boards named by the CSL (128 K C4-C7, 256 K, Silicon Disc, 4 MB, dk'tronics 512 K); lower ROM, upper ROMs 0-255, cartridge, Multiface 2; profiles (the 464 with a Zaxon DDI-4 and ParaDOS, booted in my earlier CPCEC-based EmuCPC on 2026-11-16) | Project scope: both generations of CPC *(decision, MaaaX, 2026-11-14)*; my hardware; R19-R20, [CSL]; `ram` command of the batch mode of my earlier CPCEC-based EmuCPC |
| F2 | CRTC 0, 1A, 1B, 2, 3, 4, switchable **on the fly** (Shaker B-1); gate arrays 40007, 40008, 40010 named and emulated | R6-R7, [Shaker], [Compendium p. 46] |
| F3 | Direct use: window, image, sound, keyboard, gamepad, under both faces of F16 | Project scope: two users, a human and an agent *(decision, MaaaX, 2026-11-14)* |
| F4 | Batch mode: `--script`, `--out`, two lines on standard output, JSON manifest, codes 0 to 4 and 10 to 255, plus 5 (timeout) and 6 (assertion) | Batch mode of my earlier CPCEC-based EmuCPC and its planned stage 6 |
| F5 | Our language: all the commands of my earlier batch mode, plus those planned (`run until … within`, `on … do`, `assert`, `run <n> us\|lines`), `at <tick>` (to replay a log, § 6.5), `reset`, keys, snapshots, WAV | Batch mode of my earlier CPCEC-based EmuCPC and its plan; R25 |
| F6 | Complete CSL v1.5 and SSM v1.2, enough to run Shaker's 25 scripts | [CSL], [SSM], [Shaker], R1, R23-R24 |
| F7 | Socket: S1 to S13 (ACE compatibility, JSON framing one object per line, events, timestamps, replayable log), in batch (`--serve`) as in the graphical instance | S1-S13, [ACE-DL API] |
| F8 | Captures `bmp`, `png` (levels × 17), 12-bit `raw`, geometry, full frame (a run-time option, without a second binary), contact sheet, `stats`, capture at any instant | Batch mode of my earlier CPCEC-based EmuCPC; R9, [SSM] |
| F9 | Traces of writes, ports, events (INT, PRI, CRTC, and in addition DMA and AY), counts per block, beam position and real target on each line | Batch mode of my earlier CPCEC-based EmuCPC |
| F10 | `dump` by view, `state` in JSON, enriched with the fields of ACE's `getStatus` we lack (WZ, cycle counter, gate array version, black, lines of the previous frame…) | Batch mode of my earlier CPCEC-based EmuCPC; [ACE-DL API] (`getStatus`) |
| F11 | Media: DSK and EDSK read and write, CDT/TZX, CSW, WAV, CPR, SNA v1 to v3; HFE to be decided (§ 7) | R18, R22; media manager *(decision, MaaaX, 2026-11-20)* |
| F12 | Timed inputs: keys by their CPC name, text according to the firmware's layout, simultaneous keys, raw matrix | R14-R16, [CSL] |
| F13 | Tools: code editor, hex editor, assembler and disassembler, graphics viewers and editor (sprites and palette of the Plus), music viewers and tracker, debugger and inspector, profiler, media manager, bridge to the real machine, agent panel (§ 6.5) | *(decision, MaaaX, 2026-11-20)*; graphics and music viewers *(decision, MaaaX, 2026-11-28)* |
| F14 | Bridge to the real machine: M4 Board through `xfer`/`pyxfer` (upload, run BASIC/BIN/SNA, `.CPR` cartridge on the Plus, reset, fetching back the result files); RGB capture of a whole frame with the Rigol DHO804, rebuilt in `raw` format; 8-channel captures of the Hantek 6022BL realigned and merged | My bench: M4 Board and its `cpcxfer` tools (https://github.com/M4Duke/cpcxfer), Rigol DHO804, Hantek 6022BL |
| F15 | Linux, Windows, macOS; same bytes in batch on all three | *(decision, MaaaX, 2026-11-15)*; point P16 of my earlier CPCEC-based EmuCPC |
| F16 | Three independent settings, each switched on the fly without touching the emulation: **mode**, user (everyday use, windowed or full screen) or developer (adds the dockable windows, the tools and the agent panel); **look**, enhanced (custom-drawn menus) or simple (standard widgets), each with a light, dark or colour theme; **CPC screen**, tube (shader chain: curvature and reflections, phosphor persistence, scan lines; visual reference: Retro Virtual Machine) or sharp (integer scaling without smoothing) | *(decision, MaaaX, 2026-11-28)*, replacing the "two faces" (player mode, developer mode) *(decision, MaaaX, 2026-11-20)* |
| F17 | Mixed mode: the graphical instance in developer mode exposes the socket locally; an agent's commands act on the live machine and show at once in every window; the agent can also drive the interface (open a tool, place a view, highlight, annotate, show a message); agent panel with a log, the origin of each command, levels read-only / ask / full control; session recorded and replayable without a window, identically | My idea *(decision, MaaaX, 2026-11-20)* |
| F18 | MCP adapter: EmuCPC's operations offered as native tools to an agent (Claude Code for example), on top of the same command core | Proposed with the mixed mode; § 10 point 16 *(decision, MaaaX, 2026-11-20)* |
| F19 | Languages: the interface in English, French, Spanish, German and Italian (the countries where the Amstrads were sold, plus Italian); the user documentation in English, translated into the same four languages; code, comments and developer documentation in English only. Each tool ships with its page of the user manual and its translations, written with the tool itself; the manual may link to my site's pages on programming the CPC and the ZX Spectrum. The translation mechanism of the interface is chosen with the interface milestone (M10) | *(decision, MaaaX, 2026-11-28)* |

### 1.2 Accuracy

| Id | Requirement | Source |
|---|---|---|
| E1 | Core at the 1/16 µs tick; 40010 as described by the HDL (16-phase sequencer, contention per machine cycle, R52 counter, synchronisation signals and forced black) | *(decision, MaaaX, 2026-11-20)*; [MiSTer `rtl/GA40010/ga40010.sv`], [AGA `Verilog/AMS40010.v`] |
| E2 | The **73 behaviours below the µs** that the Compendium describes (my count) are requirements, listed one by one with their status; the 59 points it leaves uncertain (my count) carry their uncertainty | [Compendium] |
| E3 | Exact Z80: results (Zilog CRCs of z80test), WZ, Q, P, IFF, IM, HALT, `SCF`/`CCF` variant | [z80test], R3-R4 |
| E4 | Duration and position of each access within the instruction: those of the Compendium (ch. 26, 4.4, 8), **produced** by the phase model, checked against the tables | [Compendium p. 26-31, 44-45, 281-282], [MiSTer `rtl/Amstrad_motherboard.v`, `rtl/GA40010/ga40010.sv`] |
| E5 | CRTC 0 to 4 as described type by type in chapters 10 to 22 of the Compendium | [Compendium p. 74-250] |
| E6 | Interrupts: R52, arming, acknowledge, IM 1 in 5 µs, IM 2 in 7 µs, INT sampled at the last T; IM 2 vectors of the Plus and bus value (§ 3.6) | [Compendium p. 273, 283-291], [MiSTer `rtl/GA40010/syncgen.v`, `rtl/GA40010/syncgen_sync.v`], [AV4 §2.7], [XHW Interrupts] |
| E7 | Complete Plus according to the Arnold V specification and its measured deviations (§ 3.7): unlocking, RMR2 and cartridge pages, 12-bit palette, PRI, split screen, soft scroll, sprites (including their blanking during an access to their data), DMA (cycles of the specification, 8 µs offset [measured] on my 6128 Plus, 2026-11-17, Z80 wait on the PPI), IVR, analogue ports, integrated PPI, `IN` on the GA and CRTC ports; GX4000 | [AV5 §2], [AV4 §2.7], [XHW], my 6128 Plus, [Compendium p. 33, 103, 294] |
| E8 | Sound: AY after lvd's reverse-engineered schematic [DEC] and the volume scale [measured] on my 6128 Plus (2026-11-17 to 2026-11-19); DMA and AY timed at the tick | My 6128 Plus, [DEC], § 3.8 |
| E9 | No fingerprint, no per-title setting | [CPCEC `cpcec.c`] (the fingerprints and per-title settings to avoid) |
| E10 | Exactly 19,968 µs per standard frame, without drift | [Compendium p. 269-280] |
| E11 | Where the sources disagree: a named setting, a written default with the source that prevails (§ 3.12), a test on the real machine | [CPCEC `cpcec.c`] against [Arnold `src/cpc/asic.c`]; [MiSTer `rtl/GA40010/syncgen_sync.v`] against [MAME `src/mame/amstrad/amstrad_m.cpp`] |
| E12 | Clocks of the Plus: 40 MHz master, `CLK16` of the video DAC, `CLK4` of the Z80, brought onto the 62.5 ns grid; their relative phase measured and recorded | [SMP p. 18, 20, 22], [AV5 §2.10] |
| E13 | Analogue sound output, adjustable stage by stage: mix [measured] on my 6128 Plus, 2026-11-17 to 2026-11-19 (left A + 0.49 B, right C + 0.48 B), **crosstalk: a value of 4 % and a separate switch, off by default** *(decision, MaaaX, 2026-11-17)*, AC coupling, compression with two loud channels, load (open circuit, headphones); a raw output per channel alongside | My 6128 Plus, [SMP p. 20], [SM6 p. 17] |

### 1.3 Determinism

| Id | Requirement | Source |
|---|---|---|
| D1 | Same script, same bytes, on the three systems | Points P10 and P16 of my earlier CPCEC-based EmuCPC |
| D2 | No host clock, no unseeded randomness, no host input in the core; CLK's random RAM is to be avoided | Point P10 of my earlier CPCEC-based EmuCPC; [CLK `Machines/AmstradCPC/AmstradCPC.cpp`, `Memory::Fuzz`] |
| D3 | Every session (socket, window, mixed mode) is logged as a replayable batch script, each command with its origin and the tick at which it applies | S8, R17, F17 |
| D4 | Snapshot then resume: same bytes, checked by one fingerprint per component | [CPCCore `UnitTests/TestStateDeterminism.cpp`] |

### 1.4 Performance

| Id | Requirement | Source |
|---|---|---|
| P1 | Batch **≥ ×50** real time, i.e. ≥ 800 M ticks of 1/16 µs per second, frames not drawn except those captured; ≥ ×30 drawing every frame (`stats`, `sheet`) | My requirement; my earlier CPCEC-based EmuCPC reached ×38 and ×47 (point P10) |
| P2 | Probes switched off: no measurable cost (≤ 2 %) | In the batch mode of my earlier CPCEC-based EmuCPC, a trace that writes nothing cost nothing measurable |
| P3 | One trace line ≤ 0.5 µs and ≈ 45 bytes, as in my earlier CPCEC-based EmuCPC | Its batch mode: ≈ 45 bytes and ≈ 0.5 µs per write line |
| P4 | Window: real time with gapless sound, input latency ≤ 3 frames (proposal) | — |
| P5 | All of Shaker (9,963 emulated seconds) in ≤ 4 min | [Shaker] (sum of the waits of its 25 CSL scripts) |
| P6 | Tube screen: shader chain ≤ 2 ms per frame on my workstation (proposal); mixed mode: an agent's read command does not delay the displayed frame by more than one frame | — |

### 1.5 Tooling and method

| Id | Requirement | Source |
|---|---|---|
| O1 | Separable Z80 core (SingleStepTests, z80test) | R2, R31, [SSTS], [z80test] |
| O2 | Inventory "§ of the Compendium → test → status", on the model of CPCCore's `COMPENDIUM_TESTS.md`; an inventory of the same form for Arnold V and [XHW] | [CPCCore `UnitTests/COMPENDIUM_TESTS.md`] |
| O3 | Benches: SingleStepTests, z80test, Shaker, OK/KO binaries, acquired measurements, differential against my earlier CPCEC-based EmuCPC (local), ACE-DL, real machine | R29-R31, [SSTS], [z80test], [Shaker], [CPCCore `UnitTests/TestZ80.cpp`, `UnitTests/PLUS.cpp`, `UnitTests/ASIC.cpp`] |
| O4 | Sources of each behaviour recorded; Compendium cited; no textual derivation from a source whose licence forbids it (§ 9) | R32, [Compendium p. 13] |
| O5 | Hardware identification program, validated in EmuCPC on every CRTC type, then run on the real machines (§ 5.8) | [Compendium p. 292-295], [z80test], [XHW] |
| O6 | Automatic loop with the real machine: assemble, run in EmuCPC, upload and run through the M4 Board, fetch back, compare (§ 5.7) | My bench: M4 Board and its `cpcxfer` tools |

---

## 2. CMake targets (C++20)

### 2.1 Libraries and direction of dependencies

Each folder of `libs/` gives a static library `emucpc_<folder>` (alias
`emucpc::<folder>`) and a namespace `emucpc::<folder>`, except `asm`, whose
namespace is `emucpc::assembler` (`asm` is a reserved word in C++). Public
headers live in `libs/<folder>/include/emucpc/<folder>/`, sources in
`libs/<folder>/src/`.

```
CMakeLists.txt     C++20 required, options EMUCPC_SANITIZE, EMUCPC_TEST_WINDOW (as in my earlier CPCEC-based EmuCPC)
CMakePresets.json  linux-release, linux-debug, linux-san, windows-mingw, macos
cmake/             MinGW-w64 toolchain, version from git describe, warnings, emucpc_core_library()
third_party/       recorded copies: Dear ImGui (docking), imgui_memory_editor, ImGuiColorTextEdit,
                   ImPlot, nlohmann/json, doctest; VERSIONS.md: origin, commit, SHA-256, licence
libs/
  z80        CPU only, parameterised by the Bus concept; no dependency
  media      formats: bytes → structures → bytes; no I/O
  chips      gate array, ASIC, CRTC, PPI, AY, FDC, tape, keyboard, monitor, rendering
  machine    assembly per model, memory, decoding, time, probes, state
  expr       expressions (assembler, conditions, assertions)
  asm        assembler, disassembler, symbols
  session    command core, single queue, origins, languages, outputs, traces, breakpoints, log
  wire       socket framing (JSON lines), client; no dependency on the core
  server     socket: native JSON lines and ACE façade, token, levels of the mixed mode;
             system sockets (POSIX, MinGW's Winsock 2), no network library
  bridge     M4 Board (xfer), DHO804 (SCPI over TCP), Hantek (sigrok-cli), merging of captures
  ui         interface shell (modes, looks, screens): SDL3, Dear ImGui, OpenGL presentation and shaders,
             sound, inputs, agent panel
  tools      the tools (models without Dear ImGui, views with it)
  testkit    harness for the test benches
apps/
  emucpc       one binary: window, --script (batch), --serve (socket, with or without a window)
  emucpc-asm   standalone assembler
  emucpc-dasm  standalone disassembler
  emucpc-mcp   MCP ↔ socket adapter: separate Python program, outside the CMake build (§ 6.5)
devtools/          emucpc-bench (speed, § 3.11), emucpc-ssts (SingleStepTests, § 5.1), emucpc-z80test
                   (§ 5.1), emucpc-ga-hdl (reference 40010 against its HDL, § 3.2), solver of the
                   audio resistor network (§ 3.8), DHO804 → raw, Hantek merging (§ 5.7)
tests/             doctest per library; benches declared to ctest, labels fast, full, local, hw
ci/                run.sh, install-hook.sh, deps.sh, check_core.sh, check_third_party.sh,
                   fetch-roms.sh, hw.sh
```

```
z80 ──┐
media ┼─> chips ─> machine ─┐
      └────────────────────>│
expr ─> asm ────────────────┼─> session ─┬─> server ─┐
                            │            ├─> ui <─ tools
bridge ─────────────────────┘            │           │
wire ─> server, testkit                  └──> apps <─┘
testkit <─ machine, session
emucpc-mcp (Python) ── socket ──> server     (no build link)
```

Rules, checked by the CI:

- **The core** (`z80`, `media`, `chips`, `machine`, `expr`) does no I/O,
  reads no clock, starts no thread, and neither throws nor catches any
  exception. The language offers no declarative ban of this kind;
  `ci/check_core.sh`, run by `ci/run.sh` and declared to ctest, makes three
  checks:
  1. **Links**: the core targets are created by a CMake function
     `emucpc_core_library()` which refuses, at configuration time, any link
     to a target outside the core (SDL3, Dear ImGui, nlohmann/json,
     `Threads::Threads`…).
  2. **Includes**: every `#include <…>` of the core belongs to an allow list
     of standard headers (`<cstdint>`, `<array>`, `<vector>`, `<span>`,
     `<optional>`, `<variant>`, `<string>`, `<string_view>`, `<algorithm>`,
     `<bit>`, `<concepts>`, `<memory>`, `<map>`, `<cassert>`…); refused in
     particular are `<thread>`, `<mutex>`, `<atomic>`, `<chrono>`,
     `<ctime>`, `<random>`, `<cstdio>`, `<iostream>`, `<fstream>`,
     `<filesystem>`, `<cmath>`; an `#include "…"` may only target the core.
  3. **Symbols**: `nm --undefined-only` on the static libraries of the core
     must show no system call and no forbidden function (`fopen`, `open`,
     `read`, `write`, `socket`, `pthread_create`, `clock_gettime`,
     `gettimeofday`, `time`, `rand`, `getenv`, `sin`, `exp`, `pow`,
     `__cxa_throw`, `__cxa_begin_catch`): this check catches what an
     indirect include would have brought in. The list is written for gcc and
     glibc; its MinGW equivalents (`_wfopen`…) are to be settled at M0
     [deduced].
- A chip never includes another chip: only `machine` connects them, through
  exchanged values (§ 2.3), never through cross pointers as in CPCCore
  [CPCCore `CPCCoreEmu/Motherboard.cpp` (`Motherboard::InitMotherbard`),
  `CPCCoreEmu/Sig.h`] or through shared globals as in CPCEC, where gate
  array, CRTC, ASIC and monitor are mixed in one function [CPCEC `cpcec.c`
  (`video_main`)].
- `session` is the only door to the machine for `server`, `ui`, `tools` and
  `apps` (§ 6.3); `emucpc-mcp` shares no code with the build and sees the
  machine only through the socket (§ 6.5).
- **Third-party dependencies**: the small ones (Dear ImGui and its widgets,
  nlohmann/json, doctest) are copied into `third_party/` at a recorded
  commit with its checksum, the method I applied to CPCEC and chose for
  RASM *(decision, MaaaX, 2026-11-18)*, and compiled as system headers
  (their warnings do not block ours). SDL3, too big to be copied, is built
  from the archive of the pinned version, checked by its checksum, and
  stored outside the repository in the per-user cache of `ci/deps.sh`
  (`$EMUCPC_DEPS`), as `ci/deps.sh` of my earlier CPCEC-based EmuCPC did for
  SDL2 (its points P16 and P17). SDL3 is not packaged on my workstation
  (Linux Mint 22.3, based on Ubuntu 24.04: `apt-cache policy libsdl3-dev`
  returns nothing [observed, 2026-11-20]); building it under Linux needs the
  X11, Wayland, ALSA and PulseAudio development packages (list in
  `ci/deps.sh`, installed once). For Windows, the archive
  `SDL3-devel-3.4.20-mingw.tar.gz` is published with version 3.4.20 [WEB:
  github.com/libsdl-org/SDL/releases]; `SDL3.dll` sits next to
  `emucpc.exe`, as `SDL2.dll` did in my earlier CPCEC-based EmuCPC (its
  point P16).

### 2.2 Role of the libraries and key types

**`z80`.** `emucpc::z80::Cpu` (registers, WZ, Q, P, IFF1/2, IM, HALT,
`ei_just`, `SCF`/`CCF` variant, SSM code detector, R1 [SSM]); execution by
instruction, broken down into machine cycles whose every edge is dated to
the tick; no knowledge of the CPC. The bus is a concept, and it carries
time; `Tick` is a strong type (a µs cannot pass for a tick):

```cpp
namespace emucpc::z80 {
struct Tick { std::uint64_t value; /* <=>, + */ };    // 1/16 µs
enum class CycleKind : std::uint8_t { opcode, read, write, io_read, io_write, int_ack };
struct Cycle {                     // one machine cycle that drives the bus
    CycleKind kind;
    std::uint16_t address, refresh; // refresh: I·R in T3-T4 of M1 and acknowledge
    Tick t1, mreq, iorq, rd, wr;    // start of T1, falling edges (`never` if inactive)
    Tick end;                       // end of the last T state
};

template <class B>
concept Bus = requires(B& b, const Cycle& c, Tick t, std::uint16_t a, std::uint8_t v) {
    { b.ready(t) }      -> std::same_as<bool>;          // READY at the WAIT sampling edge
    { b.fetch(c, a) }   -> std::same_as<std::uint8_t>;  // M1
    { b.read(c, a) }    -> std::same_as<std::uint8_t>;
    { b.write(c, a, v) };
    { b.io_read(c, a) } -> std::same_as<std::uint8_t>;
    { b.io_write(c, a, v) };
    { b.int_ack(c) }    -> std::same_as<std::uint8_t>;  // bus value (IM 2)
    { b.int_line(t) }   -> std::same_as<bool>;          // INT at the sampling edge
    { b.nmi_edge(t) }   -> std::same_as<bool>;
};

template <class B>                 // optional: a bus that has it receives the SSM codes
concept SsmListener = requires(B& b, std::uint16_t code, Tick t) { b.ssm(code, t); };

class Cpu {
public:
    template <Bus B> void step(B& bus) noexcept;        // one instruction, every edge dated
    bool operator==(const Cpu&) const = default;
    // registers, WZ, Q, P, IFF1/2, IM, HALT…: plain values, no pointer
};
}
```

The Z80 queries `ready` at every WAIT sampling edge and inserts Tw states
as long as the answer is false: the wait rule belongs to the machine, and
the Z80 stays generic (SingleStepTests: `ready` always true). The concept
has the bus interface checked at compile time, without virtual functions:
`step` is instantiated for the machine's `Board` and for the flat bus of
the tests, and every call to the bus can be inlined. `Cycle` describes the
machine cycle (kind, address, I·R for the refresh, tick of T1, edges of
MREQ, IORQ, RD, WR, end); the level of every pin at any tick follows from it
(`<emucpc/z80/pins.hpp>`). It is the bus
record that chips passes at every tick [chips `chips/chips_common.h`
(`chips_debug_t`), `systems/cpc.h`] and that CLK passes at every partial
cycle [CLK `Processors/Z80/Z80.hpp` (`PartialMachineCycle`),
`Machines/AmstradCPC/AmstradCPC.cpp` (`perform_machine_cycle`)], here one
per machine cycle.

**`media`.** `Dsk` (EDSK, weak sectors, real sizes), `Tape` (CDT/TZX blocks,
CSW, WAV reduced to a sequence of dated pulses), `Cartridge` (RIFF "AMS!",
`cbNN` chunks), `Sna` (v1 to v3, `MEMx` and `CPC+` chunks, unknown chunks
kept, plus our own `EMUC` chunk, § 4.2), `AmsdosHeader`, AMSDOS catalogue,
identification of ROMs by SHA-256.

**`chips`.** One namespace per chip (`emucpc::chips::ga`, `…::crtc`…), each
a value type with no pointer, copyable, comparable (defaulted `operator==`)
and serialisable by the chunk writer (§ 4.2):

- `ga`: **reference** 40010 (16-state sequencer, decoded signals,
  `syncgen`, shift register, rewritten from the HDL I read, not transcribed
  [MiSTer `rtl/GA40010/ga40010.sv`, `rtl/GA40010/syncgen_sync.v`,
  `rtl/GA40010/video.sv`], [AGA `Verilog/Sequencer.v`,
  `Verilog/SequenceDecoder.v`, `Verilog/VideoShift.v`], § 9) and **fast**
  40010 (§ 3.3); 40007 and 40008 variants by parameters (one tick ahead in
  the processing of the bits, consumed bits read as 1, HSYNC one pixel
  longer [Compendium p. 46, 58, 140]).
- `asic`: the 40489 as differences from the 40010 (HSYNC delayed by 1 µs,
  no mode 2 shift, colour change 3 pixels earlier [Compendium p. 48, 51,
  52]) plus the functions of the Plus according to the Arnold V
  specification and its measured deviations (§ 3.7): register page,
  sprites, palette, PRI, split screen, soft scroll, DMA at the cycles of the
  specification, IVR, ADC, integrated PPI; an inventory "section of Arnold
  V → test" like the one for the Compendium (O2). The 40226 as another set
  of differences [Compendium p. 49, 54, 69, 144]. The ACID is not emulated
  (§ 3.7).
- `crtc`: one implementation, five behaviours (`CrtcType`: `T0`, `T1A`,
  `T1B`, `T2`, `T3`, `T4`), traits per type in a table (VSYNC width, R3 = 0,
  HSYNC delay, C4/C5 counting, last line, reading of &BF00…) [Compendium
  p. 76, 81, 104, 132–133, 245–246], and dedicated code paths where the
  logic differs (DL/GDL/DLP states of type 2, sampled comparisons of type
  0). Changing the type on the fly: one field, registers and counters kept.
- `ppi` (8255, and the integrated PPI of the Plus, which does not reset
  port C to 0 [Compendium p. 294], [XHW PPI] and fixes the direction of
  ports B and C [XHW PPI]), `ay` (AY-3-8912 after lvd, § 3.8), `audio_out`
  (analogue output stages, § 3.8), `fdc` (µPD765 and drives), `tape`, `kbd`
  (10 × 8 matrix, layouts), `monitor` (capture of the syncs, beam position),
  `render` (12-bit frame buffer, pixel tables).

**`machine`.** `struct Machine { z80::Cpu cpu; Board board; };`: the CPU
stays apart so as to stay generic, `cpu.step(board)` instantiating the
`Bus` concept on `Board`. `Board` owns everything else **by value** (like
`cpc_t` in chips [chips `systems/cpc.h` (`cpc_t`)]): memory (one arena
`std::vector<std::uint8_t>` for RAM, ROM and cartridge; four read pages and
four write pages as **indices**, never as offset pointers, which CPCEC and
CLK use at the cost of undefined behaviour [CPCEC `cpcec.c`
(`mmu_update`)], [CLK `Machines/AmstradCPC/AmstradCPC.cpp`]; in C++ the
rule counts twice: once copied, a structure that kept pointers into its own
arena would point into the original, and the snapshot would be wrong with
nothing to signal it), video domain (`ga`, `asic`, `crtc`, `monitor`,
`render`), `ppi`, `ay`, `fdc`, `tape`, `kbd`, peripherals
(`std::array<std::variant<std::monostate, MultifaceII, PlayCity, Ddi1, …>,
N>`: fixed size, neither heap nor virtual function, default copy and
comparison), queue of dated inputs, seeded pseudo-random generator (PCG32
written by us, part of the state, § 4.3). Port decoding bit by bit, several
chips per write [Compendium p. 32], [chips `systems/cpc.h` (`_cpc_tick`)].
Compile-time guards: `static_assert(std::is_copy_constructible_v<Machine>)`,
and a defaulted `operator==` on `Machine`, which serves directly for the
snapshot round-trip test (D4).

**`session`, `server`, `ui`, `tools`**: § 6.

**`asm`** (namespace `emucpc::assembler`). A library (one-pass assembler
plus fix-ups, disassembler, symbol table shared with the debugger) and two
standalone binaries. Syntax: the subset of RASM that our sources need,
widened on demand; validated differentially against `rasm` (same bytes on
`tests/data/*.asm`, on the z80test sources and on generated files);
**symmetric** disassembler: everything it produces reassembles to the same
bytes with our assembler and with `rasm`, otherwise a warning
*(decision, MaaaX, 2026-11-18)*.

### 2.3 Exchanges between chips in `machine`

No general pin bus (chips pays for it with one call per tick for
everything [chips `systems/cpc.h` (`_cpc_tick`)]), but **dated values**:

- The CRTC produces, at every CCLK edge, an output `CrtcOut { ma, ra,
  hsync, vsync, disp }`; the finer internal edges the Compendium needs (end
  of HSYNC at the quarter µs for R3.JIT [Compendium p. 54, 140], when an
  I/O is taken depending on its position [Compendium p. 26]) are
  **instants** within this output, not extra steps.
- The gate array consumes `CrtcOut`, the bytes read from RAM, and a queue
  of **dated requests** coming from the Z80 (write to a GA register at the
  tick of the k8 latch, write to the ASIC page, ROM selection); it produces
  the pixels, `HSYNC_O`, `VSYNC_O`, INT (at the tick), READY.
- The Z80's accesses reach the `Board` through the `Bus` concept with their
  `Cycle`; the `Board` first catches the video domain up to that tick
  (§ 3.4), then applies the access.

### 2.4 Configuring a machine

```cpp
struct MachineConfig {
    Model model;              // Cpc464 | Cpc664 | Cpc6128 | Cpc464Plus | Cpc6128Plus | Gx4000
    CrtcType crtc;            // T0 | T1A | T1B | T2 | T3 | T4
    GaModel gate_array;       // G40007 | G40008 | G40010 | G40226 | G40489
    RamExpansion ram;         // Base | Std128 | Kilobytes{n} | Dk512 | SiliconDisc | Mb4 … (std::variant)
    RomSet roms;              // lower, upper[0..255], cartridge, Multiface 2
    DriveSet drives;
    bool tape = true;
    std::vector<PeripheralConfig> peripherals;
    z80::Variant z80 = z80::Variant::zilog;   // zilog | nec | st
    PowerOn power_on;         // RAM pattern and seed, ASIC revision (Plus)
    AudioOut audio_out;       // analogue output stages (§ 3.8)
    Quirks quirks;            // behaviours where sources disagree (§ 3.7, § 7)
    bool operator==(const MachineConfig&) const = default;
};

// Tests build configurations with designated initializers (C++20, declaration order):
const MachineConfig plus{.model = Model::Cpc6128Plus, .crtc = CrtcType::T3,
                         .gate_array = GaModel::G40489, .ram = Std128{}};
```

- `validate()` (which returns the list of errors, without exceptions)
  refuses machines that do not exist: a Plus has CRTC 3 and the 40489, a
  GX4000 has neither keyboard nor drive; CPCCore's default, a Plus with a
  type 4 or a type 1 CRTC depending on the file, is the example not to
  follow [CPCCore `CPCCoreEmu/MachineSettings.cpp`,
  `UnitTests/CONF/CPC6128PLUSEN.cfg`, `UnitTests/CONF/CPC6128PLUSFR.cfg`].
  `crtc 4` designates a "cost-down" 6128 (40226); `crtc_select 3` in a CSL
  script without `cpc_model` selects the 6128 Plus (§ 7, Q5).
- Gate array according to the Compendium [Compendium p. 46]: 464, all
  models; 6128, mostly 40010 (version 36AA), 40008 possible, 40007 on a few
  MC0057A boards from mid-1988; 664, 40010 in the table but mostly 40008
  and 40010 according to the text (the Compendium contradicts itself; both are
  accepted). A combination outside the table is accepted with a warning in
  the manifest, not refused.
- `Quirks` gathers the behaviours that the sources do not settle, or that
  vary from one unit to another (width of the PRI comparison and instant of
  its interrupt, final byte of the unlock sequence, DMA stopping when SAR is
  rewritten, Z80 wait on the PPI, bus value in IM 2, defaults of the PRI
  vector, mirroring of the sprite magnification bytes, R4 comparison on
  CRTC 3…): each field has a documented default with the source that
  prevails (table in § 3.7), and the manifest writes out the whole
  configuration. What is specific to a model (integrated PPI of the Plus,
  `IN` on the GA port at 79h or 78h) is not a setting: it follows `model`.
- Profiles (like the 36 `.cfg` files of CPCCore [CPCCore
  `UnitTests/CONF/`]): 464 DDI-4 ParaDOS, 6128 512 K, Plus, GX4000…; those
  of my own machines are fixed by the identification program (§ 5.8). Form:
  scripts in our language reduced to the configuration commands
  (`profiles/*.emucpc`: `model`, `crtc`, `ram`, `rom`, `quirk`…), read by
  the same reader as batch mode; why not TOML: one more format and one more
  library to say the same thing.
- ROMs stay out of Git, designated by path and checked by SHA-256; the
  manifest gives their checksums, as the manifest of the batch mode of my
  earlier CPCEC-based EmuCPC (archived, not published) already did, with
  the path and SHA-256 of the firmware and of the AMSDOS ROM.

### 2.5 Ownership and threads

The core has neither thread nor lock. In batch mode, everything runs on a
single thread. With a window and with the socket, **one emulation thread
(`std::thread`) owns the `Session`**; the others talk to it through queues
(a single command queue for all origins, protected by `std::mutex` and
`std::condition_variable`; one queue of replies and events per client), and
receive the frames through a triple buffer (indices swapped by
`std::atomic`) and the sound through an `SDL_AudioStream` (§ 6.2). No
object is shared without an owner: the `Session` belongs to the emulation
thread alone, and the others only hold copies (`MachineView`). This is the
opposite of Sugarbox, whose debug server reads the state without taking the
lock while the emulation thread runs [Sugarbox `Sugarbox/Emulation.cpp`
(`Emulation::EmulationLoop`, `Emulation::Lock`),
`Sugarbox/debugers/DebugServer.cpp`]; it is also what makes the mixed mode
free of races between the interface and the agent (§ 6.5).

---

## 3. Time model and scheduling

### 3.1 Unit and clocks

- **The tick**: 1/16 µs, 62.5 ns, one mode 2 pixel
  *(decision, MaaaX, 2026-11-20)*. Emulated time is a `Tick` (a `std::uint64_t` wrapped in a
  strong type, § 2.2) counted from power-on (2⁶⁴ ticks last 36,000 years):
  `us = tick >> 4`, phase `k = tick & 15`.
- **Classic CPC**: the tick is the period of the 16 MHz master clock. Phase
  reference: the states k0 to k15 of the 40010 sequencer (Johnson counter
  `S[7:0]`, k0 = `S == 00`) [MiSTer `rtl/GA40010/ga40010.sv`], [AGA
  `Verilog/Sequencer.v`].
- **Plus**: the master clock is **40 MHz** [read] (Arnold V: "The main
  oscillator for the ASIC is 40MHz" [AV5 §2.10]; parts list: "X102 Crystal
  CXO-824C 40MHz" [SMP p. 14, 22]; schematic: 40 MHz oscillator on the
  40489 ASIC [SMP p. 18]). The video DAC `AMS40464` ("triple 4 bit DAC")
  receives on its clock input (pin 1) the signal `CLK16`, which leaves the
  ASIC on pin 117 [read, SMP p. 18, 20]; the ASIC also outputs `CLK4`
  [read, SMP p. 18], present on the cartridge connector (B17 [PIN]) and on
  pin 50 of the expansion port [AV5 Appendix II], which carries the Z80
  clock ("phi" [PIN]): the Z80 is clocked by `CLK4` [deduced]. **The
  62.5 ns grain therefore holds on the Plus** [deduced]: everything the
  ASIC sends to the screen goes through the DAC at the rate of `CLK16`, and
  the Z80 edges fall on the same grid. What the 40 MHz may hide: irregular
  `CLK16` edges (40 MHz ÷ 2.5 forces an alternation of 50 and 75 ns, if
  that is how it is produced [deduced]), and internal ASIC events on a
  25 ns step. Neither changes the **order** of the events seen by the Z80
  or by the DAC: the model places them in the 62.5 ns slot where they are
  observed. To be measured with my Rigol DHO804 oscilloscope (Q24):
  frequency and regularity of `CLK16` (pin 1 of IC115) and of `CLK4`, and
  their relative phase. There is no k0-k15 reference phase for the ASIC:
  its timings come from the Compendium and from measurements (§ 3.12).
- **Z80**: one T is 4 ticks; rising edges of the Z80 clock at the end of
  k0, k4, k8, k12, falling edges at the end of k2, k6, k10, k14 [MiSTer
  `rtl/GA40010/ga40010.sv`].
- **CRTC**: clocked by CCLK (1 MHz), high from k14 to k2, falling edge at
  the start of k3 [MiSTer `rtl/GA40010/ga40010.sv`]; high for 5/16 µs, low
  for 11/16 µs [Compendium p. 166]. On the Plus, the CRTC is inside the
  ASIC, with a phase shift of its own, which the Compendium assumes without
  proving it [Compendium p. 29, 31].
- **AY**: 1 MHz from the gate array or from the ASIC (on the Plus, `CLK1`,
  pin 16 of the ASIC [read, SMP p. 18, 20]); its phase relative to the CRTC
  is not quantified [Compendium p. 28]. It is chosen and documented, and
  can be measured with my Hantek 6022BL logic analyser on the `BC1`/`BDIR`
  pins of the AY.
- **FDC, tape, Plus ADC**: their own clocks, converted to ticks (ADC:
  "updated approximately 200 times per second" [AV5 §2.9]).

### 3.2 The reference model: the 40010 at the tick

A synchronous 16-state model, written from an understanding of the
schematic and of the HDL (the `*_sync.v` version in MiSTer [MiSTer
`rtl/GA40010/syncgen_sync.v`, `rtl/GA40010/casgen_sync.v`]), with our own
names and our own split: the HDL, under the GPL, is read and cited, never
transcribed line by line (§ 9). What it must reproduce:

| Phase | What happens (HDL) | Source |
|---|---|---|
| k2-k7 | `CPU_N` low: the Z80 address goes to the RAM | [MiSTer `rtl/GA40010/ga40010.sv`] |
| end of k2, start of k3 | falling edge of CCLK: the CRTC advances; 2nd video byte latched | [MiSTer `rtl/GA40010/ga40010.sv`, `rtl/Amstrad_motherboard.v`] |
| k4-k8 | `READY` high: the only window in which a Z80 MREQ or IORQ cycle can end (WAIT sampled at the end of k6) | [MiSTer `rtl/GA40010/ga40010.sv`, `rtl/Amstrad_motherboard.v`] |
| k6-k8 | Z80 CAS: the memory write reaches the RAM | [MiSTer `rtl/GA40010/casgen_sync.v`] |
| k7, k15 | shift register load | [MiSTer `rtl/GA40010/video.sv`] |
| k8 | latch of the GA registers (pen, colour, requested mode, ROM, R52 reset) | [MiSTer `rtl/GA40010/ga40010.sv`] |
| end of k13 | 1st video byte latched | [MiSTer `rtl/GA40010/ga40010.sv`] |
| every tick | reload of `INK` (mode 2), one tick in two (mode 1), one in four (modes 0 and 3); registered RGB output | [MiSTer `rtl/GA40010/video.sv`] |
| CRTC HSYNC edges | `hdelay` (`HSYNC_O` from 2 to min(w, 6) µs), `hcnt` (`VSYNC_O`, 26 lines of black), `intcnt` (R52, INT on the fall of bit 5) | [MiSTer `rtl/GA40010/syncgen.v`, `rtl/GA40010/syncgen_sync.v`] |

This model produces, with no hand-written constant: the Z80 waits (each
MREQ or IORQ cycle is held until its sampling falls inside READY), hence
the durations of chapter 26 of the Compendium and the µs of each access
[MiSTer `rtl/GA40010/ga40010.sv`, `rtl/Amstrad_motherboard.v`]; the mode
taken at the end of `HSYNC_O` [MiSTer `rtl/GA40010/video.sv`,
`rtl/GA40010/syncgen_sync.v`]; the pixel at which a colour switches
[MiSTer `rtl/GA40010/video.sv`]; R52 and INT [MiSTer
`rtl/GA40010/syncgen.v`, `rtl/GA40010/syncgen_sync.v`]. The 40007 and
40008 variants are parameters of the same model (one tick ahead in bit
processing, consumed bits read as 1, HSYNC one pixel longer) [Compendium
p. 46, 58-60, 140].

Two reservations, which set the calibration rule:

- Gerald's schematic bears the note "Not verified against real 40010"
  [AGA `Docs/40010-simplified_V03.pdf`]; MiSTer and AMSGateArray differ by
  one tick on register writes and by half a cycle on READY [MiSTer
  `rtl/GA40010/ga40010.sv`], [AGA `Verilog/Registers.v`,
  `Verilog/SequenceDecoder.v`]. Example: the HDL places the new colour at
  about 9/16 of the character [deduced from MiSTer
  `rtl/GA40010/video.sv`], the Compendium, from measurements, at pixel 8
  [Compendium p. 50].
- **Rule** (a special case of the order of authority of § 3.12): the HDL,
  derived from the decapping, gives the structure; the Compendium
  (measured on real machines) settles the one-tick differences; the real
  machine settles what the Compendium does not say. Each calibration is a
  named test, with its page.

**The reference as written** (`emucpc::chips::ga::Reference`, `libs/chips`):
one call per tick, the pins as levels, the asynchronous flip-flops of the
HDL (ripple counters, latches clocked by another signal) rippling inside
the tick. `devtools/emucpc-ga-hdl` compares it tick by tick with the
asynchronous variant of that HDL (`syncgen.v`, `casgen.v`, close to the
schematic) simulated by Icarus Verilog 12, on the pins, the three counters
of the sync generator and the state of the video block: the same levels on
8 seeds of 2,000,000 ticks [observed, 2026-11-29]. The 32 hardware colours
give the gun levels of the measured RGB values of chips [chips
`chips/am40010.h` (`_am40010_cpc_colors`)]. What the comparison taught:

- Under `VERILATOR`, MiSTer's asynchronous video block takes the blanking
  and the end of `HSYNC_O` from the resynchronised sync generator, which
  lags the asynchronous one by a tick at times; the test bench feeds it
  from the asynchronous one, as the schematic has a single generator
  [MiSTer `rtl/GA40010/ga40010.sv`].
- Two asynchronous inputs that change in the same tick have no defined
  order (RESET and HSYNC on the line counter; M1 and IORQ, or several data
  bits, during k8, when the registers are latched and the interrupt
  counter reset is a combinational AND of D7, D6 and D4): the simulator
  picks one, the silicon its gate delays. The stimulus avoids them. The
  Z80 pins change at the start of odd phases only, its clock rising at the
  end of k0, k4, k8, k12: M1 and IORQ never move in k8 [deduced].
- u204 can move several bits of S in one edge (RESET with M1, IORQ and RD
  together, or an invalid state); the HDL writes each bit in a statement of
  its own, so READY and the CAS latch see the intermediate states, which the
  model does not. No Z80 drives that combination (an acknowledge has no RD,
  a fetch no IORQ): the stimulus avoids it, and a doctest checks the jump.
- At power-on the line counter is at 0, as just after a VSYNC: VSYNC_O
  comes after two HSYNCs, 26 lines are blanked, and the interrupt counter
  is cleared [observed in the model and the HDL].

The CRTC has no reference HDL for its five types (MiSTer: types 0 and 1,
behavioural [MiSTer `rtl/UM6845R.v`]; CLK: a type 0 modelled on hoglet's
VHDL [CLK `Components/6845/CRTC6845.hpp`]): its model is behavioural,
advanced on each CCLK edge, with the sub-microsecond timings of the
Compendium's timing diagrams (when a write is taken depending on the
position of the I/O, ends of HSYNC shifted by one pixel depending on the
type [Compendium p. 26, 140, 143-145, 162]).

**The reference CRTC as written** (`emucpc::chips::crtc::Reference`,
`libs/chips`), a type 1 with its standard counting for now: one call per
tick, the pins as levels, like the reference gate array. On the CPC, the
CRTC's E input is NAND(/IORD, /IOWR), high for the whole of an I/O cycle;
/CS is A14, RS is A8, R/W is A9 [read, CPC 6128 service manual, CPU
circuit diagram]. The model makes the address and data registers
transparent while E is high, and the counters read the registers on the
rising edge of CCLK (start of k14) and act on its falling edge (start of
k3), when the outputs change. With the phases of the 40010 this gives back
the µs at which the Compendium takes a write: the 3rd of `OUT (C),r` and
`OUT (n),A`, the 5th of `OUTI` [Compendium p. 26] [deduced from the cycle
edges of the Z80, to be checked against the Compendium on the board]. The
two simpler readings do not: a write taken on the fall of E, or IORQ
sampled on the fall of CCLK, put `OUT (C),r` in the 4th µs. Rules
implemented, each with its doctest: equality comparisons only (C9 and C4
overflow to 31 and 127 [Compendium p. 77, 96]), vertical adjustment with
its own C5 counter, C4 still counting [Compendium p. 81, 85, 87], R12/R13
reloaded at each line start while C4 = 0 [Compendium p. 184, 242], VMA'
taken on C0 = R1 when C9 = R9 [Compendium p. 177-178], HSYNC of R3l µs,
none when R3l = 0, no restart during an HSYNC [Compendium p. 132, 143,
148, 152], VSYNC of 16 lines from C4 = R7 at any C0, with its two
protections [Compendium p. 133, 169, 171], border on C4 = R6 until the
next frame and while R6 = 0 [Compendium p. 189-190]. Left for M7:
interlace, cursor, light pen, register reads, R.F.D. and the other
exceptions of type 1, the sub-microsecond edges of HSYNC.

**The reference board as written** (`emucpc::machine::ReferenceBoard`,
`libs/machine`): the Z80, the reference gate array, the reference CRTC
and 64 KB of RAM, wired as on the CPC 6128 schematic [read, CPC 6128
service manual, CPU circuit diagram], with no ROM and no other chip. The
gate array and the CRTC are stepped once per tick with the Z80 pins
rebuilt from its `Cycle` records. RAM: column latched when CAS falls,
write strobed when CAS and MWE are both low (MWE goes straight to /WE),
outputs valid from the tick after the fall of CAS to the tick of its rise;
address multiplexer on CPU_N, video address MA13-12, RA2-0, MA9-0 and
CCLK as bit 0 [MiSTer `rtl/Amstrad_motherboard.v`]. The gate array reads
the RAM data bus, onto which the 74LS244 puts the Z80 data bus while
244EN is low. A bus nobody drives reads FFh: an `IN` with A9 = 0 writes
FFh to the CRTC, `IN A,(n)` included, although the Compendium has it
send A [Compendium p. 25]; that disagreement is to be measured on my 6128
and 464 *(decision, MaaaX, 2026-11-30)*. RESET is held for the first
4 µs after power-on: without it the gate array gives the Z80 no CAS (its
latch u708 is set by RESET or by a rise of MREQ) and its clock flip-flop
is not set [measured on the reference gate array]. When the Z80 samples
WAIT, the cycle is not known yet: `ready(t)` steps a copy of the gate
array and the CRTC to the sampling edge with the bus idle, which is exact
because READY depends on the sequencer only; the real chips are stepped at
the access, with the cycle and its data, and each answer is checked
against the real READY *(decision, MaaaX, 2026-11-30)*. Measured on this
board: the durations of `OUT (C),r`, `OUT (n),A`, `OUTI`, `OUTD`,
`IN r,(C)`, `INI`, `IND` and `IN A,(n)` are those of the Compendium
[Compendium p. 24], and the CRTC takes the writes of `OUT (C),r`,
`OUT (n),A`, `OUTI` and `OUTD` in the µs it gives [Compendium p. 26],
which checks the rule of the reference CRTC. That measurement was a
throwaway probe; the timing oracle (§ 5.2) turns the whole table into a
test.

### 3.3 The fast model and equivalence

Running the reference 800 million times per second is not sustainable
(§ 3.11). The video domain therefore has a second, **fast** model, which
advances in batches while staying exact to the tick:

- **What only changes at known phases is computed in one go.** A µs with
  no request from the Z80 is processed at once: CCLK edge and CRTC step,
  two bytes read, 16 pixels rendered from a table. A µs in which a colour
  write arrives at tick *t* is rendered in two segments, before and after
  the switching pixel; a µs in which the mode switches in the middle of a
  byte (mode splitting) goes through the **tick reference for that µs
  only**, then the fast model resumes: this is "pin-level simulation only
  where it is needed".
- **The fast model's tables are derived from the reference**, not written
  by hand: wait according to the sampling phase (16 entries), phase of the
  register latch, switching pixel per gate array model and per mode, black
  edges of HSYNC and VSYNC. They live in the source, and a test recomputes
  them with the reference: they cannot drift.
- **Equivalence proven by differential testing**: a `testkit` harness
  draws at random (with a recorded seed) sequences of writes (colours,
  modes, CRTC registers, RMR, video memory) at arbitrary ticks, replays
  them in both models, and compares at every µs the state, the pixel line,
  and the INT and READY edges. A few thousand seeds in CI, millions on
  demand.

The Z80 does not need two models: executed instruction by instruction, it
dates every edge of every machine cycle to the tick from the answers of
`ready`. It is exact as soon as `ready` is. The gate array reference
rebuilds, tick by tick, the levels of MREQ, IORQ, RD, WR and M1 from these
`Cycle` records (the `reg_sel` decoding needs them [MiSTer
`rtl/GA40010/ga40010.sv`]); the same reconstruction is used to compare the
bus activity T by T with SingleStepTests and with the logic analyser
(requirement R5).

### 3.4 Scheduler: the Z80 leads, the video domain catches up exactly

Main loop (per machine, instantiated by template for each probe type,
§ 4.4):

1. The Z80 executes one instruction. At each edge where it samples WAIT,
   `Board::ready(tick)` answers from the table (fast) or from the reference
   advanced up to that tick (reference).
2. Before any access that touches the video domain or depends on it
   (memory write, any I/O, read of the ASIC page, read of PPI port B which
   carries VSYNC, sampling of INT), the `Board` **catches up** the video
   domain to the tick of the access, then applies it. The catch-up
   processes whole µs in batches and the last, partial µs in segments: it
   is exact at any tick, unlike the "clump" of CPCEC, which lets writes to
   video RAM arrive too early [CPCEC `cpcec.c`].
3. Ordinary RAM reads and internal cycles catch nothing up: with at most
   one Z80 access per µs [MiSTer `rtl/GA40010/ga40010.sv`,
   `rtl/Amstrad_motherboard.v`], most instructions cause only one catch-up.
4. **Deadline list**: the video domain keeps up to date the next tick at
   which a signal visible to the Z80 will change (rise of INT, VSYNC on
   port B, Plus DMA interrupt); the slow devices and the input queue
   publish their next deadline in the same way. As long as the Z80 reaches
   no deadline and does not touch the video domain, nothing is caught up:
   the video domain then advances in a single batch.
5. **HALT and busy waits**: a Z80 stopped on HALT only performs idle M1
   cycles until INT; the machine takes from the deadline list the tick at
   which INT will rise and moves the Z80 there in one go, counting the
   skipped M1 cycles (R and the state stay exact). This is the common case
   in demoscene productions and in the firmware.
6. **Slow devices** caught up on access (as CLK does [CLK
   `Machines/AmstradCPC/AmstradCPC.cpp`]): the AY on a register write
   through the PPI, on a DMA command and when the sound buffer is filled;
   the FDC on each access to its ports and for its deadlines (index, next
   byte, overrun); the tape on each read of the port B bit.
7. **Timed inputs** (keys, media, resets) in a queue sorted by tick,
   applied when time reaches them; a keyboard read first consumes the
   earlier inputs (requirement R13).

### 3.5 Ordering contract

- **Within a tick**, synchronous semantics: each module reads the outputs
  of its neighbours **as they were at the end of the previous tick**,
  computes, then everything is committed together. The combinational paths
  of the schematic that act within the same tick (for example `reg_sel`
  during k8 [MiSTer `rtl/GA40010/ga40010.sv`]) are listed one by one in the
  module, each with its source.
- **Within a µs** (as seen by the program, a consequence of the table in
  § 3.2): Z80 access (k4-k8, RAM written in k6-k8), GA register latch (k8),
  1st video byte (end of k13), 2nd byte (end of k2), CCLK edge and CRTC
  step (k3). This is what the Compendium's timing diagrams show: a Z80
  write in µs *k* is seen by the video read of the same µs [Compendium
  p. 44-45].
- **Tick ties between domains** (a Z80 write and a DMA command, an I/O and
  a CCLK edge): the order is set by the reference, copied by the fast
  model, checked by the equivalence harness.

### 3.6 Interrupts

- INT is a pin dated to the tick, produced by `syncgen`: R52 counts the
  ends of CRTC HSYNC; INT is raised on the fall of bit 5, when the
  counter, at 32 or more, is reset to 0 (at 52, or by VSYNC at the end of
  the 2nd HSYNC); the reset by bit 4 of the mode register does not raise
  one [MiSTer `rtl/GA40010/syncgen.v`, `rtl/GA40010/syncgen_sync.v`;
  deduced from the HDL]; the acknowledge clears bit 5 only [MiSTer
  `rtl/GA40010/syncgen.v`], [Compendium p. 283-284].
- The Z80 samples INT on the edge of the last T of the instruction; the
  machine catches up the video domain to that tick and reads the pin. The
  "retroactive dating" of CLK [CLK `Machines/AmstradCPC/AmstradCPC.cpp`,
  `Processors/Z80/Implementation/Z80Implementation.hpp`] is not needed:
  the catch-up is exact to the tick.
- The acknowledge cycle (M1 + IORQ) is dated like the others; IM 1 and
  IM 2 then last 5 and 7 µs through the wait rule alone, to be checked
  against the Compendium [Compendium p. 285] and not against CPCEC (4 and
  6 [CPCEC `cpcec-z8.h`]).
- Edge cases that the tick makes emulable: the race of R52 at 31 against
  the clearing of bit 5 after an EI [Compendium p. 288], INT seen in T3 or
  in T4 of a NOP, one more instruction before the interrupt depending on
  the phase of the end of HSYNC [Compendium p. 289-290]. The Compendium
  considers these cases unreliable even on a real machine [Compendium
  p. 291] and describes them on CRTC 0 [Compendium p. 290]: nominal model
  CRTC 0 with the 40010 (my choice), differences per CRTC type adjustable
  (§ 3.10).
- Bus value in IM 2: `Quirks::im2_bus_value`. On the classic CPC it is
  undefined (high impedance) and may vary from one machine to another
  [Compendium p. 285]; "normally 0x0ff, although this is not guaranteed"
  [XHW Interrupts]; FFh by default, an emulation choice. 00h on a locked
  Plus, 56h observed on another machine [XHW Interrupts].
- Unlocked Plus: the ASIC always supplies a vector; IVR at 6805h, bits 7-3
  = IVR, bits 2-1 = source, bit 0 = 0 [AV4 §2.7], removed from the text of
  issue 1.5 but present in the silicon [XHW Misc registers]; measured
  vectors: DMA0 → 4, DMA1 → 2, DMA2 → 0, PRI → 6 [XHW Interrupts], in line
  with the table of issue 1.4 (MAME's `2 × channel` swaps DMA0 and DMA2
  [MAME `src/mame/amstrad/amstrad_m.cpp`]); priorities PRI > DMA2 > DMA1 >
  DMA0 [AV4 §2.7], [Caprice32 `src/asic.cpp`]; with bit 0 of the IVR at 0,
  the acknowledge also clears the DMA interrupts [AV4 §2.7]. Two defects
  of the PRI vector: vector 0 after a DMA interrupt when automatic
  acknowledge is active [XHW], and CPCEC's rule on bit 13 of the PC
  ("8K bug") [CPCEC `cpcec.c`], [CPCCore `CPCCoreEmu/Z80_Opcodes.hpp`];
  both in `Quirks`, active (§ 3.7, Q22). A PRI interrupt resets bit 5 of
  the 52-line counter, and replaces it as long as PRI ≠ 0 [XHW
  Interrupts], [AV5 §2.4].

### 3.7 Plus: what Arnold V says, what the machine does

**Sources and their weight.** The "Arnold V" specification [AV4], [AV5]
is an Amstrad design document, dated March and April 1990, before
production started (planned for May according to the schedule in [AV4]):
it states the intent, not the silicon that shipped [deduced]. The [XHW]
notes describe what a real 6128 Plus does where the specification is
silent or wrong; the Compendium covers CRTC 3 and the sub-microsecond
timings; my own measurements on my 6128 Plus (November 2026) cover DMA and
sound. Adopted order (§ 3.12): measurement on the machine > Compendium >
[XHW] > Arnold V > emulators.

**Differences between issues 1.4 and 1.5** [read, comparison of the two
files]:

| Topic (Arnold V section) | 1.4 (12 March 1990) | 1.5 (10 April 1990) | What the silicon does |
|---|---|---|---|
| Interrupts (§2.7) | "Vectored interrupts": IVR register at 6805h, vector = 5 bits of the IVR + source, priorities, automatic acknowledge depending on bit 0 of the IVR | "Interrupt Service": no vector any more, 6805h "(unused)" | IVR present and working [XHW Misc registers, Interrupts]: **issue 1.4 describes the machine on this point** |
| Unlocking (§2.11) | mechanism mentioned, sequence not given | synchronisation (a non-zero byte then 0), then `FF 77 B3 51 A8 D4 62 39 9C 46 2B 15 8A CD EE`; to lock again: the same sequence without `EE`; warning about a patent | see the `Quirks` table |
| Split (§2.3) | — | during vertical flyback, do not leave in 6801h the value 257 below the total number of lines (55 for 312), unless R5 = 1 or the split is reset to 0 (by the PRI) during that flyback | defect observed by [XHW], but at value 56 (Q21) |
| SAR (§2.6) | "not affected by DRAM mapping register" | "not affected by the RAM or ROM mapping registers", always reads RAM | — |
| ADC (§2.9) | input impedance 1 kΩ to ground | 180 kΩ to +5 V | — |
| Data separator (§2.13) | "will not be improved", external SED9420 | "deleted rather than improved", external SED9420 | — |
| Miscellaneous | commercial pages (range, schedule); monochrome monitor signal without sync pulses | written in the present tense ("has been added") where 1.4 uses the future; PD-1 joypad in the box | — |

**Functions and what we emulate.** Everything below is [read] in the cited
source; "Adopted" is the proposed decision.

| Function | What the sources say | Adopted |
|---|---|---|
| Register page | 4000h-7FFFh, opened by RMR2 (`101xxxxx` at 7Fxx, bits 4-3 = 11) only after unlocking; no write "through" to the RAM inside the page [AV5 §2.8, Appendix I]; invalid areas read back as 0xB0/0xB1 in a block, 0x7E/0x7F when reading the same address again [XHW Invalid areas] | Specification; value of the invalid areas adjustable, 0xB0 by default, to be measured through the M4 Board |
| ROM and cartridge | DFxx < 128: page 1 (BASIC), or 3 if the value is the disc code (0 or 7); ≥ 128: page `v & 31`; RMR2: low bank at 0000h, 4000h or 8000h, pages 0-7; expansion board has priority on the same page [AV5 §2.8]; contents of the system cartridge: page 0 firmware, 1 and 7 BASIC, 3 disc, 2 and 4-6 game [AV5 §3.1] | Specification; the contents are checked against the French cartridge read through the M4 Board (§ 5.7) |
| Palette | 32 entries of 12 bits at 6400h-643Fh, low byte = R (bits 7-4) and B, high byte = G; "dual ported … no restrictions on when it can be accessed" [AV5 §2.2]; G read back masked to 4 bits [XHW Palette]; GA port translated to 12 bits by a table (measured on the machine according to the source of the Arnold emulator [Arnold `src/cpc/asic.c`], also given by [XHW Palette]) | Byte-by-byte write, dated to the tick of each memory cycle: the observed intermediate colour (magenta between black and white [Arnold `src/cpc/asic.c`]) **comes out of the model**, without any setting |
| PRI | 8-bit register at 6800h; at 0, classic interrupt; otherwise "at the end of the scan line specified" [AV5 §2.4]; comparison `VCC == (PRI >> 3) & 31` and `RC == PRI & 7` [XHW Raster Interrupts]; the PRI resets bit 5 of the 52-line counter [XHW Interrupts] | See `Quirks` |
| Split | line at 6801h, SSA address at 6802h-6803h (high byte first) [AV5 §2.3]; 8-bit comparison `((VCC & 31) << 3) \| (RC & 7)`, hence two possible splits in a 312-line frame, defect at value 56 [XHW Screen Split] | 8 bits; defect at 55 or 56 settled by measurement (Q21) |
| Soft scroll | SSCR at 6804h: bits 3-0 delay in mode 2 pixels, bits 6-4 added to RA, bit 7 border over the first 16 pixels [AV5 §2.5] | Specification |
| Sprites | 16 sprites of 16 × 16 pixels of 4 bits at 4000h-4FFFh, read back masked to 4 bits [AV5 §2.1], [XHW Sprite Data]; X, Y position and magnification at 6000h + 8n; order border > sprite 0 > … > sprite 15 > screen [AV5 §2.1]; "When the data for a sprite is read or written, that sprite is removed from the display for the duration of the access" [AV5 §2.1]; X tracked on the CRTC character counter (repeated if R0 > 64), Y on `(VCC << 3) \| (RC & 7)` [XHW comparisons]; bytes +4 to +7: see `Quirks` | Drawn along the line at the pixel (as CPCEC does [CPCEC `cpcec.c`]), not once per frame (Caprice32 [Caprice32 `src/asic.cpp`]) nor on the fall of DE (MAME [MAME `src/mame/amstrad/amstrad_m.cpp`]); sprite palette read as the beam passes, as WinAPE and CPCEC do ([observed] in those emulators, not on the machine); **removal during an access** emulated (Rigol DHO804 test, Q23) |
| DMA sound | one 16-bit instruction per channel and per line; "After the leading edge of HSYNC … one dead cycle followed by an instruction fetch cycle for each channel which is active … The execute cycles then follow … LOAD requires at least 8 cycles. An extra cycle is added to a LOAD if the CPU is accessing the 8255, or two extra cycles if the CPU access was itself a PSG register write"; the Z80 waits up to 8 µs on the PPI during a LOAD; AY address register restored after a LOAD; PAUSE M = M × (N + 1) × 64 µs; REPEAT N = N + 1 passes; enables cleared "by either the CPU, a STOP instruction, or power on reset" [AV5 §2.6]; 6C00h-6C0Fh read back = DCSR; decoding by bits 14-12 of the instruction [XHW DMA channels] | Cycles of the specification. With three LOADs: dead cycle, three fetches, then executions at HSYNC + 4, + 12, + 20 µs [deduced, from the sequence given by [XHW] at the end of the document]: this is the 0, 8, 16 µs offset **[measured]** on my 6128 Plus (2026-11-17); LOOP takes one line (one instruction per line) [measured] on my 6128 Plus (2026-11-17). The position of the HSYNC edge in the grid of cycles is measured with the Hantek 6022BL (AY BDIR against C-SYNC) |
| Interrupts and IVR | § 3.6 | § 3.6 |
| Integrated PPI | writing the control register does not reset port C to 0 [Compendium p. 294], [XHW PPI]; port B always an input, port C always an output, control register read back according to a table [XHW PPI Control port] | Behaviour per model (`Ppi::Asic`), not a setting |
| `IN` on GA and CRTC | on the Plus, an `IN` on the GA or CRTC port acts as an `OUT` of the value read: 79h on the 6128 Plus, 78h on the 464 Plus ("Into the Eagle's Nest") [XHW Ports] | Per model; value in the profile |
| ADC | 6808h-680Fh, 6 bits, ≈ 200 updates per second [AV5 §2.9]; without a joystick 3Fh (ADC5 and ADC7 at 00h on the author's machine), writes have no effect [XHW Analogue inputs] | Specification; timed host inputs |
| 8-bit printer | bit 3 of R12 on D7 of the printer if a link is fitted [AV5 §2.12] | Profile option |
| Power-on | border undefined [AV5 §1.1]; registers without reset (POR column) [AV5 Appendix I]; without a cartridge, the colour reveals the ASIC revision (green-yellow rev. 1, purple rev. 2, blue on Richard Wilson's machine) [XHW] | `PowerOn` carries the revision; to be recorded on my machine (§ 5.8) |
| CRTC 3 | R4: C4 overflows when R4 < C4 [Compendium p. 103] (equality; WinAPE "=" ([observed] in WinAPE 2.0b2), CPCEC "≥" by fingerprint [CPCEC `cpcec.c`]); register reads through a 3-bit table, R10/R11 = internal states [Compendium p. 293], [XHW CRTC] | Compendium |
| ACID (40908) | cartridge protection, 17-bit shift register on `CLK4` [ACID]; a circuit with a JK flip-flop from `CCLR` to `SIN` replaces it [ACID noacid] | Not emulated: a `.cpr` image boots without it. It matters only for building a physical cartridge, not for the core |

**The Plus `Quirks`, one by one.**

| Setting | Sources | Which wins | Default | Test on the machine |
|---|---|---|---|---|
| `pri_compare` | CPCEC: 9 bits `(VCC & 63) × 8 + (RC & 7)` [CPCEC `cpcec.c`]; CPCCore: equivalent [CPCCore `CPCCoreEmu/VGA.cpp`]; MAME: lines since DE [MAME `src/mame/amstrad/amstrad_m.cpp`]; the Arnold emulator: `VCC & 31`, `RC & 7` [Arnold `src/cpc/asic.c`]; [XHW]: 8 bits, measured; [AV5 §2.3]: the "total − 257" warning about the split assumes an 8-bit counter [deduced] | [XHW], supported by Arnold V | **8 bits**; 9 bits (CPCEC) as an option | PRI = 8 on a 312-line frame: 2 interrupts per frame expected |
| `pri_raise` | start of HSYNC (CPCEC [CPCEC `cpcec.c`], CPCCore [CPCCore `CPCCoreEmu/VGA.cpp`]); end of HSYNC (MAME [MAME `src/mame/amstrad/amstrad_m.cpp`]); "end of the scan line" [AV5 §2.4]; "The raster interrupt occurs 10us following the HSYNC start", then further on "at least 10 cycles following HSYNC beginning. To be checked!!!!" [XHW] | None (the [XHW] measurement says it needs checking) | start of HSYNC | Hantek 6022BL: INT (pin 35 of the expansion port) against C-SYNC (pin 1 of the DIN socket) |
| `unlock_final` | `CD` unlocks, the next byte can be anything [Compendium p. 33]; `…CD EE`, lock again without `EE` [AV5 §2.11]; `EE` required but KLAX does without it (the Arnold emulator [Arnold `src/cpc/asic.c`]); 15th byte arbitrary (MAME [MAME `src/mame/amstrad/amstrad_m.cpp`]) | **Compendium** (measured; KLAX, a commercial game, unlocks without `EE`) | `CD` then any byte | through the M4 Board: sequence + `CD` + 00h, + `EE`, with no final byte, then read the ASIC page |
| `dma_sar_write_stops` | MAME: stops [MAME `src/mame/amstrad/amstrad_m.cpp`]; CPCEC [CPCEC `cpcec.c`], Quasar: no; [AV5 §2.6] lists what clears an enable, and the SAR write is not among them | **Arnold V** (and two emulators) | no stop | DMA test pattern with SAR rewritten, oscilloscope on the headphone socket |
| `dma_cpu_wait` | Z80 waits up to 8 µs on the PPI during a LOAD, cycle added to the LOAD [AV5 §2.6]; CPCEC models it [CPCEC `cpcec.c`], Arnold does not [Arnold `src/cpc/asic.c`] | **Arnold V** | active, as in the specification | Hantek 6022BL: READY (pin 39) during an `OUT` to the PPI on a line with a LOAD |
| Two-step palette write (no setting) | — | dating each byte to the tick produces it (above) | — | Rigol DHO804: black → white → black by `LD (nn),HL`, magenta then green for one µs expected |
| `im2_bus_value` | CPC: undefined, varies from one machine to another [Compendium p. 285]; "normally 0x0ff … not guaranteed" [XHW]; locked Plus: 00h, 56h on Richard Wilson's machine [XHW] | [XHW] for the Plus; no source for the CPC | FFh (CPC, emulation choice), 00h (Plus) | IM 2 with a table full of distinct handlers, through the M4 Board |
| `ivr_autoclear_bug`, `pri_vector_pc13` | IVR bit 0 = 0: after a DMA interrupt, the next PRI takes vector 0 instead of 6 [XHW]; CPCEC: PRI vector at 0 depending on bit 13 of the PC, forced once after reset ("8K bug") [CPCEC `cpcec.c`]; probably a single defect seen twice [deduced] | [XHW] (measured) for the observation; only CPCEC describes an executable rule | both active | same program, PC placed below and above 2000h, DMA interrupts then PRI |
| `sprite_mag_mirror` | bytes +5 to +7 "(unused)" [AV4], [AV5 Appendix I]; +4 to +7 = magnification on write, +0 to +3 read back at +4 to +7 [XHW]; WinAPE: +5 to +7 repeat +4 ([observed] in WinAPE 2.0b2); MAME: separate | **[XHW]** (measured), with WinAPE | mirror | writing 0 at +5 must switch the sprite off; read +4 to +7 back |
| `crtc3_r4_compare` | "≥" (CPCEC, PINBALL DREAMS fingerprint [CPCEC `cpcec.c`]); "=" (WinAPE) | **Compendium** p. 103 | equality | Shaker type 3; C4 overflow through the M4 Board |
| `split_bug_line` | 55 [AV5 §2.3] against 56 [XHW] | to be measured | the one the 8-bit model gives | split at 55 and at 56, R5 = 0, RGB capture |
| `r52_vsync_reset` (CPC and Plus) | 2nd HSYNC (HDL, Compendium p. 283) against 3rd (MAME [MAME `src/mame/amstrad/amstrad_m.cpp`]) | Compendium and HDL | 2nd | — |

### 3.8 Sound

**AY.** An external AY-3-8912 on every machine, the Plus included ("IC114
AY-3-8912" [SMP p. 20, 22]), driven by the PPI or by the PPI integrated in
the ASIC. Advanced at 1 MHz in batches, on each write and when the buffer
is filled; native output at 125 kHz (tone and noise every 8 µs, as in
CPCCore [CPCCore `CPCCoreEmu/PSG.cpp`]). Logic of the counters, the noise
and the envelope based on lvd's reverse-engineered schematic
(`lvd2/ay-3-8910_reverse_engineered`, die maps from siliconpr0n) [DEC]: it
settles disagreements between emulators (writing a period does not reset
the counter, unlike CPCCore [CPCCore `CPCCoreEmu/PSG.cpp`]; to be
confirmed on that schematic). Volume scale: the shape of the DAC from
lvd's work, the values from the measurement of B against A at 15 (14:
−1.9 dB; 13: −3.7; 12: −6.0; 11: −8.3; 10: −10.4; 9: −13.3; 8: −17.7; 7:
−18.6; 6: −22.2; 5: −26.4; 4: −29.5; 3: −31.1; 2 and 1 in the noise)
[measured] on my 6128 Plus, headphone socket without load,
2026-11-17 to 2026-11-19. AY writes from the PPI and from the DMA are
dated to the tick and can be traced.

**Output stage, read from the schematics** [read on the scans, legible
values]:

- **6128 Plus** [SMP p. 20]: each AY output loaded by 1 kΩ to ground
  (R161-R163) and connected through 10 kΩ to a common `SOUND` node
  (R158-R160, to pin 1 of the expansion port [AV5 Appendix II]); left =
  A through 10 kΩ (R164) + B through 22 kΩ (R165); right = C through
  10 kΩ (R167) + B through 22 kΩ (R166); on each side, a 1 µF capacitor
  (C137, C138) to a KTC1815Y emitter follower biased by 220 kΩ and
  100 kΩ (R193/R194, R196/R197), emitter resistor 220 Ω (R195, R198); the
  output is taken from the emitter, with no further capacitor, to the jack
  socket J103 (pin 2 = left, 3 = right) and to pins 6 (left) and 7 (right)
  of the DIN socket.
- **CPC 6128** [SM6 p. 17]: the same network (1 kΩ R121-R123, 10 kΩ to
  `SOUND` R114-R116; pin 2 of J103 = A through 10 kΩ (R120) + B through
  22 kΩ (R119), pin 3 = C through 10 kΩ (R117) + B through 22 kΩ (R118)),
  but neither capacitor nor transistor: a passive, DC-coupled output of
  about 7 kΩ [deduced]. Which pin is the left one cannot be read on the
  schematic.
- **464**: schematic not in my collection [SRC].

**What the schematic explains of the measurements** [deduced, orders of
magnitude, to be confirmed by the staircase test pattern]:

| Measurement ([measured] on my 6128 Plus, 2026-11-17 to 2026-11-19) | Explanation by the network |
|---|---|
| Weight of B 0.49 and 0.48 | 10/22 = 0.45 from the resistors alone; with ≈ 0.8 kΩ of source impedance at the nodes and the share of B that goes through `SOUND` to the node of A (≈ 4%), ≈ 0.49 |
| Crosstalk ≈ 4% (2.0 to 4.1% over seven DMA edges, 2026-11-17) | A reaches the node of C through R158 + R160 (20 kΩ) against ≈ 1 kΩ to ground: ≈ 4 to 5%; lower when the opposite channel plays loud, as the AY output stage of that channel then has a lower resistance |
| DC offset of +0.3 V | base at 1.56 V unloaded, pulled down by the base current through 68.75 kΩ: with a gain of 160, emitter around 0.31 V |
| AC coupling | 1 µF into ≈ 30 kΩ (≈ 7 kΩ of the network, plus 68.75 kΩ of bias in parallel with ≈ 35 kΩ seen into the base, gain of 160): cut-off around 5 Hz; 2.3 Hz if the base is ignored |
| −7 dB and harmonics with headphones | headphones assumed to be 32 Ω (impedance not recorded), DC-coupled to the emitter: the bias collapses (emitter around 0.06 V), output impedance ≈ 50 Ω, negative half-waves clipped: ≈ −8.7 dB and asymmetric distortion |
| Compression with two loud channels (B at 0.43 of A instead of 0.49) | interaction through the 1 kΩ and 10 kΩ network and non-linearity of the AY output stage [deduced, weak]: the staircase test pattern will tell |

**Adopted model**: a chain of stages, each adjustable and recorded in the
manifest.

| Stage | Content | Default |
|---|---|---|
| `raw` | three channels at the AY levels, unmixed (`wav raw`) | always available |
| `mix` | 3 × 2 matrix, measured weights (left 1; 0.49; 0 — right 0; 0.48; 1) | active |
| `crosstalk` | one value (4%) and a separate switch, to turn it on or off without touching the value *(decision, MaaaX, 2026-11-17)* | **value 4%, off** |
| `compression` | weight of B according to the level of the other channels, measured table | off until the staircase test pattern has been done |
| `coupling` | first-order high-pass around 5 Hz (Plus, deduced from the schematic, to be measured); none on the 6128 | active on the Plus |
| `load` | `none` (unloaded, as in the measurement) or `headphones32` (headphones assumed to be 32 Ω; non-linear emitter follower fitted to −7 dB and to the measured harmonics) | `none` |

The 6128 profile uses the same matrix (same network) until it is measured
(Q11). A small program in `devtools/` solves the schematic network by
nodal analysis to check the matrix and the crosstalk against the component
values; it does not run in real time. Filters and resampling to 48 kHz in
fixed point or in floating point without transcendental functions,
coefficients in `constexpr` tables (§ 4.3).

**Sound expansions.** Beyond the machine's own AY, an expansion can add
more sound chips: a card of my own design, emulated and configurable
(number of AY chips, their clocks, the output side of each channel, the
ports it answers on), with the PlayCity (two YMZ294 clocked by a Z80 CTC,
write-only registers) as a particular case of it; the hardware card itself
is a separate project *(decision, MaaaX, 2026-11-25)*. Each chip of an
expansion is an `ay` value in the peripheral's state (§ 2.2), advanced and
traced like the machine's own, and mixed through its own stages before the
`mix` stage above.

### 3.9 Dating of accesses and traces

- Every access is dated at the **tick where it reaches its destination**:
  the RAM's CAS for a memory write, the k8 latch for a GA register, the
  CRTC's capture edge for its registers, the cycle edge for a read. (The
  archived EmuCPC dated a write at the end of its instruction, visible from
  T − 1, point P4 of my earlier CPCEC-based EmuCPC (archived, not
  published): an approximation the tick makes unnecessary.)
- A trace line reads
  `frame t_us k vline hus hcc vcc rc pc addr val dest`: `k` (0-15) is the
  phase of the tick; the CRTC counters are those of that tick. For visible
  writes (colours, modes, ASIC registers), an optional `px` column gives the
  first pixel affected, computed by the model: it is read directly, without
  the "trace → pixel" formula of point P31 of my earlier CPCEC-based
  EmuCPC, whose batch mode converted a trace line into a pixel from the
  write's date and the geometry of the capture.
- The differential test against the archived EmuCPC converts between the
  two conventions (§ 5.6).
- Consequence outside this repository: existing readers of the archived
  trace format must be adapted before the first tick-dated trace
  (milestone M4, Q4). The format carries a version in its header line, so
  that a reader refuses what it does not know.

### 3.10 What the 1/16 µs step brings, and what it costs

**What it brings.** A single mechanism, the phases, where chips has
per-instruction tables and constants tuned by trial ("Logon's Run crashes
on rdy:1 and rdy:2" [chips `chips/am40010.h`]).

The Compendium describes 73 behaviours below the microsecond (my count).
They fall into six families:

| Family of rules below the µs | Mechanism in the tick model |
|---|---|
| Half µs: border byte (R1 > R0, R6 = 0 in conflict), colour change in the middle of the µs, 8 border pixels at the start of VSYNC [Compendium p. 50, 119, 122, 162, 188, 191] | DISPEN latched at every byte, rendering per pixel |
| Position of the I/O within the instruction: `OUT (C),r` against `OUTI`, R2.JIT, R3.JIT, R7.JIT, `OUTI` on R0 of CRTC 1 [Compendium p. 26, 31, 54, 124, 143-146, 162] | dated edges of the I/O cycle against the CRTC's capture edge |
| GA models: 40007/40008 one tick early, consumed bits at 1, HSYNC one pixel longer [Compendium p. 46, 58-60, 140] | parameters of the reference model |
| At the pixel: mode 2 one pixel earlier except on the 40489, colour on the 40489 3 pixels earlier, on the 40226 one pixel earlier in mode 2, mode splitting and pixel cooking, edges of the HSYNC and VSYNC black [Compendium p. 48-73, 140-145, 162-163] | shift register and `INK` reload at the tick |
| Sampling of INT, R52 race [Compendium p. 288-291] | INT and the Z80's last T dated at the tick |
| Monitor composite sync: C-HSYNC between 1.875 and 2 µs, edges at 1 or 2 pixels [Compendium p. 52, 134-135, 148, 166] | `HSYNC_O`, `VSYNC_O` at the tick; the monitor receives them at the tick |

On top of that: traces exact to the pixel, and direct comparisons with the
logic analyser (my Hantek 6022BL: 8 channels at 24 MHz, 41.7 ns per sample,
one tick to within ± 1) and with RGB capture by my Rigol DHO804 (≈ 15
samples per mode 2 pixel, calculated, not measured).

**What it costs.**

1. **Speed**: 16 times more steps than a µs core if one ticks naively;
   hence the fast model, the reference, the equivalence harness (§ 3.3),
   and a measurement milestone before everything else (§ 3.11, M2).
2. **Double work** on the gate array and the ASIC: two models, tables
   drawn from one for the other. Estimate: a third more work on the video
   domain, in exchange for an executable specification.
3. **Phases to calibrate where there is no HDL.** The rules that remain
   hard, and why:

| Rule | Why it is hard | What we do |
|---|---|---|
| ASIC 40489: colour 3 pixels earlier, `OUT (C),r` taken by the CRTC in the 4th µs (in the 3rd by the gate array, like `OUT (n),A` [Compendium p. 51]), its CRTC's own phase, 40 MHz master clock [Compendium p. 26, 29, 31, 51], [SMP p. 18] | Arnold V describes the functions, to the µs for the DMA, never below the µs [AV5 §2.6]; no gate-level description, nothing decapped [DEC]; the phase of CRTC 3 is a hypothesis of the Compendium's author [Compendium p. 29] | Calibrate on the Compendium, then measure on my 6128 Plus (DHO804 on RGB and on `CLK16`/`CLK4`, Hantek on IORQ, READY, INT and C-SYNC) |
| Mode splitting on the 40489 [Compendium p. 54] | Not described by the Compendium, which leaves type 3 untested | Measurement on my 6128 Plus; until then, behaviour of the 40010, flagged in the manifest |
| 40226 (type 4): switch at the 4th pixel, HSYNC black at the 19th [Compendium p. 54, 69, 144]; read-back of the PPI's port B kept apart (8255 not emulated by the 40226), not yet confirmed by the author [Compendium p. 294] | No HDL; no confirmed 40226 machine of mine | Compendium and Shaker photos of type 4 only |
| Capture of writes by the CRTC: depending on the instruction, the data is not yet present when the CRTC can update its registers [Compendium p. 26, 28, 31] | The 6845 has no tick-level description for types 0 to 4; only the result is measured | Capture window per type, aligned on the timing diagrams of p. 124, 141-146, 162; one test per diagram |
| Differences between individual chips: CRTC 1-A and 1-B, end of HSYNC on type 1 varying in lateness, influence of the 40008 on INT, power-supply stray pixels, analogue redundant colours [Compendium p. 49, 91, 289, 291] | Property of one chip, not of a model: no value is "the" truth | Nominal value, adjustable offsets in `Quirks`, stray pixels not emulated |
| Interlace on types 3 and 4: the even-frame VSYNC delayed by half a line (C0 = R0/2), common to all types [Compendium p. 173], and the C9/C4 counting [Compendium p. 235] | Algorithm reconstructed by measurement, chapters to be completed in a later version [Compendium p. 199] | Follow the Compendium, mark as uncertain, Shaker and BSC7 Interlace as tests |
| Phase of the AY relative to the CRTC [Compendium p. 28] | Not quantified | Phase chosen, recorded, measurable with the Hantek (`BC1`, `BDIR` of the AY against the sync) |
| Sound output stage: compression, load ([measured] on my 6128 Plus, 2026-11-17 to 2026-11-19) | Analogue, depends on the level of the other channels and on what is plugged in | Model by stages that can be switched off (§ 3.8), tables drawn from the staircase test pattern |
| Monitor (CTM 644, television) [Compendium p. 251-252] | Analogue: sync tracking, variable framing | Simple digital model, adjustable visible window; outside the truth of the core |

### 3.11 Performance: budget, means, measurement

**Budget.** ×50 = 800 M ticks per real second = **20 ns per emulated µs**,
all included. Estimate [deduced, not measured] with the fast model: Z80
≈ 0.3 instruction per µs at 10-20 ns each → 3 to 6 ns; CRTC step 2 to
3 ns; reading two bytes and rendering 16 pixels through a table 3 to 5 ns
(zero when the frame is not drawn); catch-ups and deadline tests 1 to 2 ns.
That is 10 to 16 ns: ×60 to ×100 without drawing, ×40 to ×60 when drawing.
The tick reference, at 3 to 6 ns per tick, would give ×10 to ×20: good for
tests and for the rare µs, not for everyday use.

**Means**, in order of expected effect:

1. The fast model, per µs and per segment (§ 3.3); never a per-tick loop
   outside the reference.
2. Pixels not computed for frames that are not captured: in batch mode,
   only the last frame of a `run` is drawn, as in the batch mode of my
   earlier CPCEC-based EmuCPC (archived, not published). Pixels have no
   feedback on emulation (the light pen and light guns, which read the
   beam, force drawing when they are plugged in).
3. HALT taken straight to the tick of INT (§ 3.4).
4. Probes compiled separately: the loop without a probe contains no trace
   test (`if constexpr`, § 4.4).
5. Compact data: `std::array<std::uint8_t, 65536>` indexed by a
   `std::uint16_t` (no overflow possible, no check to make), pixel tables
   per mode precomputed (`constexpr`), video-domain state contiguous; in
   the release build `-O2` (or `-O3`, for the bench to decide), LTO
   (`INTERPROCEDURAL_OPTIMIZATION`), without `_GLIBCXX_ASSERTIONS`; the Z80
   and the `Board` in the same translation unit (instantiation of
   `Cpu::step<Board>` in `machine`), so that every bus access is inlined
   without depending on LTO.
6. Video domain instantiated per gate array model (template
   `VideoDomain<G>`) if measurement shows that per-model branches cost.
7. Fallback if the budget is not met: pixel rendering is a pure function of
   a per-µs log (bytes read, dated changes); it can move to a second thread
   without touching determinism.

**Measurement, from milestone M2** (§ 8): `emucpc-bench` (target `bench`),
without ROM, on four synthetic programs assembled in the repository: border
colour changed every 3 µs over the whole frame, R6 = 0 all border, HALT
loop on interrupt, `LDIR` into video memory. Results in ticks per second
for the fast model (with and without drawing) and for the reference, kept
in `bench/history.csv`; pass threshold 800 M ticks/s without drawing on my
workstation (Intel Core i7-6700HQ, a 2015 laptop processor, 4 cores at
2.6 GHz, 3.5 GHz in turbo [observed, 2026-11-28]: a modest machine on
purpose, so that faster ones only gain); CI flags any loss of more than 10 %. If the threshold is not
reached, the means change before the rest is written.

### 3.12 Order of authority and reference for each chip

**General rule.** For a **value** (an instant, a pixel, a level): our own
measurement on a real machine, dated and replayable > published
measurements on real machines (Compendium and Shaker photos; [XHW];
z80test CRCs) > description drawn from the silicon (schematic or HDL from a
decap; it gives the **structure**) > design specification (Arnold V, data
sheets) > emulators (a hint, never a proof). A schematic drawn from the
silicon and verified by a measurement ranks above published measurements
for the structure; unverified, it fixes no value on its own. § 3.2 applies
this rule to the 40010.

**State of decaps** [DEC, reported 2026-11-20, not rechecked] and chosen
reference:

| Chip | What exists | Chosen reference |
|---|---|---|
| Z80 | decapped: die images (Visual 6502), analyses by Ken Shirriff, netlist-level simulator Z80 Explorer; no complete, downloadable and verified netlist found | z80test (CRCs taken from a real Zilog) and SingleStepTests for results; Compendium for durations on the CPC; Z80 Explorer to settle an internal question (WZ, Q, bus order) when the tests contradict each other; the Z80 variant of each of my machines found by the identification program (§ 5.8) |
| Gate array 40010 | decapped; Gerald's schematics marked "not verified against real 40010" (a reviewer points out a small defect in them); transcribed into the HDL of MiSTer [MiSTer `rtl/GA40010/ga40010.sv`] and of AMSGateArray, the latter tried in place of the 40010 of a real 6128 according to its README [reported, AGA `README.md`] | HDL for the structure, Compendium for one-tick differences, my 6128 (DHO804, Hantek) beyond that (§ 3.2) |
| Gate array 40007 | partly decapped; sources disagree on how the schematic works in a 6128 | Compendium (parameters of § 3.2); none of my machines has one (my 464 has a 40008) |
| Gate array 40008 | nothing reported | Compendium; my 464, which has one, against the 40010 of my 6128 where the Compendium is silent |
| AY-3-8910/8912 | decapped; reverse-engineered schematics by lvd, die maps by siliconpr0n | lvd's schematic for the logic and the shape of the DAC; my measurements for the levels ([measured] on my 6128 Plus, 2026-11-17 to 2026-11-19); Amstrad's schematics for the output stage (§ 3.8) |
| CRTC HD6845SP (type 0) | unfinished die photography project (`lanceewing/hd6845sp`, no activity since 2021) | Compendium and Shaker photos |
| UM6845R (types 1A, 1B), MC6845 (type 2) | nothing | Compendium and Shaker photos; CPCCore's tests as a checklist; my machines only where these are silent or contradict each other |
| ASIC 40489 (Plus, type 3) | nothing decapped | Arnold V for the functions, Compendium for CRTC 3 and sub-µs instants, [XHW] for measured differences, my 6128 Plus to decide (§ 3.7) |
| Pre-ASIC 40226 (type 4) | nothing | Compendium and Shaker photos only (no machine) |
| 8255 | nothing | data sheet, Compendium ch. 29; [XHW] for the Plus's integrated PPI |
| µPD765 | nothing | data sheet, agreement between emulators (CLK, MAME `upd765` under BSD [MAME `src/devices/machine/upd765.cpp`], CPCEC) as a hint; my 6128 and the Gotek to decide |
| Video DAC 40464 (Plus) | nothing | Arnold V, CM14 monitor input linear from 0 to 10 mA per gun [AV5 §5.1]; levels measured with the DHO804 |
| ACID 40908 | reverse-engineered (nocash, 2010) [ACID] | outside the core (§ 3.7) |

---

## 4. Machine state, snapshots, determinism, probes

### 4.1 A single structure

`Machine` (CPU + `Board`) **is** the state: a value type, copyable
(`Machine copy = machine;`) and comparable (defaulted `operator==`), with
no internal pointer, no callback, no reference to the outside; the current
tick, the phase, the internal counters of every chip (DMA states, unlock
sequence, latches) are part of it. Media images (discs, tapes, cartridges)
are shared with copy-on-write through a small template `Shared<T>` (a
wrapper around a `std::shared_ptr<const T>`: reading shares, the first
write copies the image if it is shared; `==` compares contents), so that a
copy of the machine is cheap; copies and writes happen only on the
emulation thread. The frame buffer being drawn is part of it too: a
capture after a restore shows the same partial frame. This follows my
convention for captures taken mid-frame: they show the frame being drawn,
new lines above the beam, old ones below *(decision, MaaaX, 2026-11-18)*;
it also settles a point the [SSM] standard leaves open.

### 4.2 Snapshots

- **In memory**: a copy (`const Machine snapshot = machine;`). Used for
  rewind, to "compare two variants from the same state", and in tests.
- **On disc**: **SNA v3** (reading v1 to v3, writing v3), standard chunks
  `MEM0`-`MEM8`, `CPC+`, plus a versioned **`EMUC`** chunk that carries the
  complete state and the fingerprint of each component; another emulator
  ignores `EMUC` and reads the rest, we reload identically. This is the
  shape of CPCCore's `MachineState` (exchange image + versioned private
  chunks) [CPCCore `CPCCoreEmu/MachineState.h`, `CPCCoreEmu/Snapshot.cpp`].
  The same `.sna` goes to the real machine through the M4 Board, which will
  read only its standard part (to be checked).
- **Serialisation without a library** (C++20 has no reflection; we do not
  wait for C++26's): a **writer of versioned chunks**, written by hand.
  Each component has `void save(ChunkWriter&) const` and
  `void load(ChunkReader&)`; one chunk per component (4-byte tag, version,
  length); fields written one by one, at fixed width, little-endian, never
  by `memcpy` of a structure (padding and layout depend on the compiler); a
  chunk of unknown version is refused with a message, a chunk of an older
  version is converted. Guards against a forgotten field:
  `static_assert(sizeof(C) == N, "update save/load and bump the chunk
  version")` on components made of fixed-width fields (adding a field
  breaks the build until `save`/`load` have been reviewed); and for all of
  them, the round trip `save` → `load` → `==` (defaulted operator, hence
  complete) on states taken during real execution (Shaker, our
  cartridges), plus the per-component fingerprint (D4).
- Snapshot taken **between two instructions**: that is where commands
  apply (requirement S8); the video-domain state is then in the middle of a
  µs, which raises no difficulty.

### 4.3 Determinism rules

1. No host clock, no thread, no I/O in the core (§ 2.1).
2. All randomness comes from a PCG32 held in the state (a few lines of our
   own), seeded by the configuration: RAM at power-on (fixed pattern by
   default, seeded random as an option), weak bits of discs, drive jitter.
   CPCCore fixes its seed in the same way [CPCCore
   `CPCCoreEmu/EmuRandom.cpp`]. Never `<random>`: its engines are specified
   down to the algorithm, its distributions
   (`std::uniform_int_distribution`…) are not, and libstdc++ (Linux, MinGW)
   and libc++ (macOS) do not draw the same values.
3. No iteration over a `std::unordered_map` or `std::unordered_set` in an
   output (the order is specific to each standard library): `std::map`, a
   sorted vector or insertion order; JSON written by
   `nlohmann::ordered_json` (insertion order), keys in field order.
4. Integer arithmetic in the core; in sound, no `std::sin`, `std::exp`,
   `std::pow` at run time (glibc, Windows's UCRT and macOS's library do not
   return the same last bits): tables computed once and written into the
   source (`constexpr`); the symbol check of § 2.1 refuses them in the
   core. Floating point compiled with `-ffp-contract=off` (otherwise GCC
   may fuse `a * b + c` into one FMA instruction where the target has one,
   and the result depends on the processor) [deduced]; never
   `-ffast-math`.
5. Output files in `\n`, opened in binary mode on Windows too (as in point
   P16 of my earlier CPCEC-based EmuCPC); PNG encoder (uncompressed, like
   the archived one, point P20) and SHA-256 written by us, without a
   library.
6. In batch mode: no settings file read, no host joystick, sound without a
   device (as in point P10 of my earlier CPCEC-based EmuCPC).
7. Verified: the same script twice, in parallel, from another directory,
   under Linux and under Windows (Wine), and under macOS (libc++) on
   GitHub's runners; snapshot then resume against continuous execution,
   per-component fingerprint (this is how CPCCore names the component its
   serialiser forgets [CPCCore `UnitTests/TestStateDeterminism.cpp`]).

### 4.4 Probes that cost nothing when switched off

```cpp
template <class P>
concept Probe = requires(P& p, const Instant& at, std::uint16_t a, std::uint8_t v,
                         Dest d, Dir dir, const HwEvent& ev) {
    typename std::bool_constant<P::active>;            // compile-time switch
    { p.exec(at, a) }            -> std::same_as<Flow>;
    { p.mem_write(at, a, d, v) } -> std::same_as<Flow>;
    { p.io(at, a, v, dir) }      -> std::same_as<Flow>;
    { p.event(at, ev) }          -> std::same_as<Flow>;
};

struct NoProbe {
    static constexpr bool active = false;
    Flow exec(const Instant&, std::uint16_t) { return Flow::Continue; }
    // mem_write, io, event: the same, empty
};

class Machine {
public:
    template <Probe P> Stop run(Limit limit, P& probe);  // explicit instantiations in machine.cpp
};
// in the loop:  if constexpr (P::active) { const Instant at = now(); flow = probe.exec(at, pc); … }
```

- `NoProbe` (`active = false`, empty members): `if constexpr` removes
  everything; the loop without a probe is a separate instance, chosen at
  the start of each `run` (CLK does the same with template parameters
  [CLK `Machines/AmstradCPC/AmstradCPC.cpp`,
  `ConcreteMachine<has_fdc, catches_ssm>`]). `run` is explicitly
  instantiated in `machine.cpp` for `NoProbe` and for the session's
  composite probe, which keeps the template out of the public headers.
- `Instant` (tick, frame, line, CRTC counters, PC) is built only if
  `active`. Probes see the Z80 address **and** the real destination
  (`Dest`, a `std::variant` of `Ram{offset}`, `Asic`, `Rom{block}`),
  without depending on the page table. This is the lesson of MAME, whose
  memory taps see only Z80 addresses through bank pointers, and whose Plus
  reinstalls the 4000h-7FFFh handlers at every reset, dropping a tap set
  before it [MAME `src/mame/amstrad/amstrad_m.cpp`, `amstrad_rethinkMemory`,
  `MACHINE_RESET_MEMBER(amstrad_state, plus)`].
- Breakpoints, `run until`, `on … do`, traces, profiler, SSM: all probes,
  composed by the session.

---

## 5. Test strategy

Every suite runs through `ctest`, sorted by labels: `fast` (the local CI,
at every commit), `full` (on demand: the whole of SingleStepTests, Shaker,
differential tests), `local` (whatever needs a ROM, downloaded data, the
archive, or a test cartridge from another project of mine, used for local
tests only and never published: never on the public CI, skipped cleanly
when the data is missing), `hw` (the real machine, § 5.7). Heavy data
(SingleStepTests, ROMs, photos) stays out of Git.

**Test framework: doctest** *(decision, MaaaX, 2026-11-20)* (§ 10,
point 15). Surveyed on 2026-11-20 [WEB]:

| Framework | Version, date | Licence | For | Against |
|---|---|---|---|---|
| **doctest** (github.com/doctest/doctest) | 2.5.3, 2026-07-06; active repository (last push 2026-10-18) | MIT | a single header, the lightest build of the three; `doctest_discover_tests` for ctest (`scripts/cmake/doctest.cmake`); decorators `skip`, `may_fail`, **`should_fail`** (fails if the test passes: a discrepancy fixed by accident shows up), `description`, `timeout` [read, `doc/markdown/testcases.md`]; `SUBCASE` for tables of cases | no mocks (not needed here: the chips are values, tested directly) |
| Catch2 (github.com/catchorg/Catch2) | 3.16.1, 2026-10-08 | BSL-1.0 | generators, `BENCHMARK`, rich reports | a compiled library since version 3, heavier to build twice (Linux, MinGW) |
| GoogleTest (github.com/google/googletest) | 1.18.0, 2026-08-10 | BSD-3-Clause | gMock, parameterised tests | the heaviest; mocks with no use here |

All three licences are compatible with GPL-3.0-or-later. doctest serves
the unit tests of each library; the data-driven **benches**
(SingleStepTests, z80test, Shaker, differential tests, ACE-DL, real
machine) are small programs that read their data and return an exit code,
declared to ctest with their labels: their cases come from data files
(1,604 for SingleStepTests), not from macros written in the source.

**JSON library: nlohmann/json** *(decision, MaaaX, 2026-11-20)* (§ 10,
point 15), in the `session` library, the server, the tools and the benches,
never in the core: socket, manifest, `state`, help, SingleStepTests.
Surveyed on 2026-11-20 [WEB]: nlohmann/json 3.12.0 (2025-04-11, active
repository: last push 2026-11-18), MIT, a single header;
`nlohmann::ordered_json` keeps insertion order (deterministic output,
§ 4.3). Fallback, for the SingleStepTests reader alone if its speed is not
enough (1.6 GB to read in full): simdjson 5.2.0 (2026-11-15), Apache-2.0
or MIT at the user's choice (`LICENSE` and `LICENSE-MIT` files in the
repository), read-only, much faster [deduced from its design, not measured
here]; I measure before adding it.

### 5.1 Z80

- **SingleStepTests** (1,604 files, 1,000 cases each): harness with flat
  memory, `ready` always true; full final state (WZ, Q, P, `ei`, R) and
  RAM; as an option, bus activity cycle by cycle. Bench `emucpc-ssts`:
  read through the SAX interface of nlohmann/json, files spread over the
  cores; in CI (`fast`), the first 10 cases of each file, reading stopped
  at the tenth (16,040 cases: reading everything costs 57 s on one core,
  the sample 0.5 s) *(decision, MaaaX, 2026-11-24)*; everything on demand
  (`full`); data outside the repository, folder given by
  `EMUCPC_SSTS_DIR`, test skipped (code 77) without it. Known limits:
  `LDIR` over one iteration only, neither interrupts nor WAIT, values
  taken from the ares emulator and not from the hardware [SSTS].
- **z80test** (CRCs of the Zilog): the CODE blocks of the official 1.2a
  `.tap` files (MIT, in `third_party/z80test/`), run by `emucpc-z80test`
  on a minimal stand-in for a 48K Spectrum (ROM area read-only, printing
  through `RST 10h` intercepted, text decoded, verdict read from the
  `Result:` line), for the Zilog, NEC and ST variants; `z80ccfscr`
  compared with Patrik Rak's reference images; the `SCF`/`CCF` variant
  established by the NEC and ST tests *(decision, MaaaX, 2026-11-26)*
  [z80test, R30]. Porting the sources to rasm is left as a test of the
  assembler.
- **Durations and positions**: the full table of chapter 26 and the
  microseconds of the I/O accesses and memory writes of chapters 4.4 and 8
  [Compendium p. 22-31, 44-45, 281-282], instruction by instruction, under
  the wait rule of the 40010: a test of the machine, not of the Z80 alone.

### 5.2 Compendium, rule by rule

Inventory `docs/compendium_inventory.md`: one line per rule (chapter,
page, CRTC types concerned, below the µs or not, uncertain or not), the
test that carries it, its status (done, partial, not tested, not
applicable). As the Compendium is under CC BY-NC-ND, the public inventory
does not paraphrase it: it points to the page and only describes what
**our** test checks; my reading notes on the Compendium stay out of the
public repository (§ 9.3). Finally, an unresolved discrepancy gets a test
marked `should_fail`, with the divergence written in its `description`
(`TEST_CASE("…" * doctest::should_fail() * doctest::description("…"))`):
this is CPCCore's method (an inventory section → test → status, failing
tests written from the Compendium kept as `DISABLED_`) [CPCCore
`UnitTests/COMPENDIUM_TESTS.md`], and the test signals itself the day the
discrepancy disappears. The test programs are small Z80 blocks assembled
by our assembler (or written as bytes, as CPCCore does); the harness
records C0, the phase and the 16-pixel blocks, as
`CompendiumMachine.h` does [CPCCore `UnitTests/CompendiumMachine.h`].
CPCCore's CRTC and Compendium tests (197 `TEST` cases named
`Compendium_*`, `CRTC_*`, `GateArray_*` at commit `44972bf`, my count)
serve as a checklist, rewritten, not copied [CPCCore
`UnitTests/TestCRTC.cpp`, `UnitTests/TestCompendium_*.cpp`].

### 5.3 OK/KO binaries

CPCCore's Z80 and ASIC binaries (`UnitTests/res/z80`, `res/plus`, 68 for
the Plus, AMSDOS header, OK and KO addresses read in `TestZ80.cpp`,
`PLUS.cpp`, `ASIC.cpp`) [CPCCore `UnitTests/TestZ80.cpp`,
`UnitTests/PLUS.cpp`, `UnitTests/ASIC.cpp`]; Arnold's acid tests as
Caprice32 embeds them (result sent to the printer, compared with a
reference) [Caprice32 `test/integrated/acid/test.sh`]. A `load bin
<file>` command (body at the header's address, jump as `MC START
PROGRAM` does) is enough, with no disc. These binaries cannot be
redistributed as they are (provenance and licence not established:
CPCCore's MIT `LICENSE` does not say it covers them [deduced], [SRC]): a
script fetches them outside the repository, with pinned SHA-256 sums
(§ 9.4).

### 5.4 Shaker: CSL + SSM against the photos

The 25 scripts (5 modules × 5 CRTCs), captures named
`EMUCPC_<crtc>_<HHLL>.png`, alias `shaker26.dsk` → `shaker27.dsk`,
case-insensitive names, CRTC changed on the fly [Shaker]. Comparisons:
byte for byte with the previous run (non-regression); by eye against the
≈ 1,500 photos of Shakerland, on a contact sheet; pixel by pixel against
AMSpiriT if its images can be obtained; the table from SSM code to photo
has to be requested from Longshot [Shaker], [SSM].

### 5.5 Our measurements so far, as test cases

| Measurement | What it constrains | Source |
|---|---|---|
| 4096-colour still image (point P4 of my earlier CPCEC-based EmuCPC, on a test cartridge from another project of mine, used for local tests only, never published): 16 writes to 6420h per line, 3 µs apart, the first at character 61, 19,968 µs per frame | positions and durations; in public, the same measurement on a cartridge of our own that reproduces the pattern | [measured] in the batch mode of my earlier CPCEC-based EmuCPC (archived, not published), 2026-11-14 |
| Beam → pixel (point P31 of my earlier CPCEC-based EmuCPC): border rebuilt from the trace, pixel by pixel, on the still image and on `border_out` (`OUT (C),C`, `OUT (C),A`, `OUT (n),A`, `OUTI`, `OUTD`) | rendering to the pixel; to be redone with tick timestamps (§ 3.9), on `border_out` in public and on the still image locally | [measured] in the batch mode of my earlier CPCEC-based EmuCPC (archived, not published), 2026-11-16 |
| Program state sequence (point P32 of my earlier CPCEC-based EmuCPC, on a test cartridge and checker from another project of mine: local test only): 130 frames, 30 program states in order, with R6 = 1 and R6 = 0; against MAME, the same writes to the µs | scheduling, PRI with R6 = 0 | [measured] in my earlier CPCEC-based EmuCPC, 2026-11-17 |

Test cases for sound and DMA, taken from my measurements [measured] on my
6128 Plus, 2026-11-17 to 2026-11-20 (Rigol DHO804 on the headphone
socket); each runs in EmuCPC on our own cartridges and test patterns (no
ROM):

| Case | Expected | Stage or module |
|---|---|---|
| A1 Channel offset | LOAD of channels 0, 1, 2 at t, t + 8, t + 16 µs in the line | DMA (§ 3.7) |
| A2 LOOP | 32 LOAD + LOOP → 474 Hz = 15,625 / 33 | DMA |
| A3 Rewritten volume | the same volume rewritten on every line: no line at 15,625 Hz in the spectrum | AY |
| A4 Mix | left = A + 0.49 B, right = C + 0.48 B, tones at 1,008 Hz, channels alone at 15 | `mix` |
| A5 Scale of B | the 12 values measured from 3 to 14, relative to 15, within ± 0.5 dB | AY (DAC) |
| A6 Crosstalk | off: 0; on: 4 % of the opposite channel | `crosstalk` |
| A7 Compression | B at 15 with A at 15: 0.43 of A (once the stage is measured and enabled) | `compression` |
| A8 Coupling | Plus output with no DC component after a few seconds | `coupling` |
| A9 Load | `headphones32`: −7 dB, 2nd harmonic from −24 to −28 dB, 3rd from −26 to −28 dB, symmetric within 1 dB | `load` |
| A10 Emulators | non-regression against their known discrepancies: neither three channels at the same instant (MAME), nor B at 0.75 (WinAPE) | — |

Values from [XHW] and from the specification turned into conformance
tests, on our cartridges: IM 2 vectors, read-back of sprite positions and
of the palette, `IN` on the GA port (79h), read-back table of the PPI
control register, DCSR read back at 6C00h-6C0Fh, ADC with no joystick,
double split of a 312-line frame, PAUSE, REPEAT, `INT | STOP` [AV5 §2.6].

**Test cartridges.** Public: only our own, `banks`, `dump`,
`border_out`, `playcity_read` (assemblable `.asm` sources included) and
those still to be written (synthetic programs of the speed bench, test
patterns, identification program, conformance cases above), after
checking that nothing from Amstrad is embedded in them (§ 9.4). Local,
never published: three test cartridges from another project of mine,
used for local tests only *(decision, MaaaX, 2026-11-20)*: it is a
different project; their tests carry the `local` label, and every
behaviour they check eventually gets its public equivalent on a cartridge
of our own. The Python checkers of my earlier CPCEC-based EmuCPC are
adapted to tick timestamps, or rewritten in C++ (doctest, in `testkit`)
when they compare internals. A Plus cartridge written by us boots with no
Amstrad ROM at all: these tests run on the public CI.

### 5.6 Differential tests against the archived EmuCPC and ACE-DL

- **Archive** (local only *(decision, MaaaX, 2026-11-20)*): my earlier
  CPCEC-based EmuCPC, built once from the tag `archive/cpcec-2026-11-20`
  in a `git worktree` outside the public repository; same scripts
  (compatible syntax); captures, `state` and traces compared, converting
  the timestamps (end of instruction against tick of the access). Every
  difference is classified: archive wrong (source cited), us wrong,
  unknown → real machine. The archive detects changes, it does not tell
  what is true. This bench never runs on the public CI.
- **ACE-DL** (Windows, under Wine): same snapshot, same breakpoints,
  `getStatus` against our `state`. Prerequisite: establish the TCP
  framing and the form of the events, which its API documentation does
  not give [ACE-DL API].

### 5.7 Real machine: the bench

The bench is settled. Machines: my 6128 Plus (CRTC 3); my 6128 (French
AZERTY, serial 5326828875, board Z70290, CRTC UMC UM6845 = type 0, gate
array 40010, Zilog Z8400APS NMOS, NEC D8255AC-5, GI AY-3-8912, Zilog
Z765APS; its sound output is a home modification, no longer original);
my 464 (French AZERTY, serial 5316924169, board Z70200, CRTC UMC UM6845R
= type 1, gate array 40008, Zilog Z8400APS NMOS, Toshiba TMP8255AP-5);
and a late 6128 assembled in Thailand (serial 671-9418028), a candidate
for CRTC type 4 (ASIC 40226), not yet opened nor tested. Instruments:
Rigol DHO804 oscilloscope, Hantek 6022BL, M4 Board (RancanuoTeam edition,
IDC version, with a Centronics adapter for the Plus and an EDGE-to-IDC
adapter for the 6128 and the 464), bought ready-made rather than built
*(decision, MaaaX, 2026-11-18)*, Gotek with FlashFloppy as external
drive B, TL866II+ programmer. What the bench does, instrument by
instrument:

- **M4 (automatic loop)**: `xfer` (C) or `pyxfer.py` sends a file
  (`-u`), runs it (`-x`: BASIC, binary, `.SNA` snapshot), sends and runs
  in one go (`-y`), sends a ROM into a slot (`-f`), sends a `.CPR` image
  and boots it on the Plus (`-c`, `-p`), resets the CPC (`-s`), fetches a
  file back (`-d`) (capabilities [read] in https://github.com/M4Duke/cpcxfer;
  nothing tried yet). `ci/hw.sh <test>` (`hw` label of
  ctest) chains: assembly, run in EmuCPC in batch mode, sending and
  launch through the M4, wait, fetching the result file back, byte-for-
  byte comparison. Instants are measured by the program itself (loops
  locked to the VSYNC, the Compendium's method [Compendium p. 39-41]). On
  the Plus, the M4 goes through the Centronics adapter; on the 6128 and
  the 464, through the EDGE adapter.
- **SST39SF040 flash cartridge** (a spare Amstrad cartridge board
  `2700-023P-1` whose AM27C512 EPROM gives way to the flash: 256 KB
  without touching the tracks, 512 KB with one wire): a second way to
  launch a test cartridge on the Plus, without the M4, and for the tests
  that require a cold boot.
- **Reading the French system cartridge** with a small program that
  walks the pages through RMR2 and DFxx and writes them to the M4's SD
  card: reference SHA-256 sum for the Plus ROM, check of the page layout
  given by [AV5 §3.1]. The content stays out of the repository (§ 9.4).
- **DHO804, picture**: R, G, B and sync from the SCART on the four
  channels, 75 Ω load in place, one whole frame (20 ms) per acquisition,
  sampled in the middle of each mode 2 pixel, rebuilt into the 12-bit
  `raw` format through a calibration table taken from a test pattern,
  then compared with EmuCPC's `raw` capture at the same instant (a
  program that freezes the picture). The oscilloscope does the RGB
  capture, no capture device is bought *(decision, MaaaX, 2026-11-19)*.
  Order of magnitude computed, not measured: ≈ 15 points per pixel. Also:
  frequency and phase of the Plus's `CLK16` and `CLK4` (Q24).
- **DHO804, sound**: headphone socket, unloaded then under load
  (headphones or resistor), with a **staircase test pattern** (0 to 15 per
  channel, alone then with the others at a fixed level): my edge analysis
  of 2026-11-17, with levels 0 and 15 only and no load, could not tell
  the two effects apart; this pattern separates compression and coupling,
  and provides the tables of `compression` and `load` (§ 3.8).
- **Hantek 6022BL** under sigrok, 8 channels at 24 MHz (41.7 ns):
  **several captures** of a sequence replayed identically every frame,
  one or two channels common to all of them (M1, marker) to realign them,
  triggered by an `OUT` to the printer port (without opening the
  machine); a `devtools/` program merges the captures (± 42 ns between
  them) into a single timing diagram, compared with EmuCPC's converted
  trace. No 32-channel analyser (out of budget) *(decision, MaaaX,
  2026-11-20)*. One-off events (boot, loading) are logged by the test
  program itself. On the Plus, M1, IORQ, WR, RD, READY, INT and `CLK4`
  are on the expansion port [AV5 Appendix II]; it already carries the M4:
  an intermediate tap on the IDC ribbon is needed (to be checked).
- **Targeted campaign** on the questions of § 7 and the `Quirks` of
  § 3.7, not a test of everything; each test becomes a named test with
  its date.

### 5.8 Hardware identification program

A Z80 program of our own, standalone (`.bin` for the CPC, `.cpr` for the
Plus), that writes a report on screen and into a file fetched back by the
M4:

| Question | Method | Source |
|---|---|---|
| CRTC type | reading &BF00 (the readable registers differ from one type to another; a 3-bit table on types 3 and 4); status register &BE00 (type 1); R3 = 0 (no HSYNC on 0 and 1, 16 µs on 2, 3, 4); C4 overflow | [Compendium p. 292-293] |
| Plus or "Low Cost" | ASIC unlocking: the Plus sequence opens nothing on type 4, for which a sequence of its own is implied but not described | [Compendium p. 33, 294] |
| PPI | does writing the control register reset port C to 0? (8255 yes, ASIC no) | [Compendium p. 294], [XHW PPI] |
| Z80 variant | undocumented flags of `SCF`/`CCF` (Zilog, NEC, ST) | [z80test] |
| Plus model | `IN` on the GA port: 79h (6128 Plus) or 78h (464 Plus) | [XHW Ports] |
| Bus value in IM 2 | vector table full of distinct handlers, ASIC locked then unlocked; on the CPC, the value is undetermined according to the Compendium, recorded machine by machine | [XHW Interrupts], [Compendium p. 285] |
| ASIC revision | by hand: colour at power-on with no cartridge | [XHW] |

It is first **validated in EmuCPC on the five CRTC types** and the
emulated models (each expected answer is a test), then run on my 464,
6128 and 6128 Plus: it answers Q18 and settles the profiles of my
machines. As long as the emulator does not cover every type, the program
can already run on the machines (assembled by `rasm` until M11): its
answers guide the order of the CRTC types at M3 and M7.

---

## 6. User interface and tools

### 6.1 Dear ImGui on SDL3

**Choice** *(decision, MaaaX, 2026-11-20)*: Dear ImGui, `docking` branch, on
SDL3 (window, sound, keyboard, gamepads, file dialogs). Why: immediate mode
redraws the interface from the state on every frame, with nothing to keep in
sync with the machine; windows dock and undock; ready-made widgets cover part
of our tools; everything is C++ and C, in the same build chain as the rest.

**State surveyed on 2026-11-20** [WEB, GitHub API and the pages cited]:

- **Dear ImGui** (github.com/ocornut/imgui), MIT: version 1.93.0 of
  2026-10-14, last push on 2026-11-18. The `docking` branch is not merged
  into `master`, but its wiki calls it "well maintained" and adds "It is
  safe and recommended to use that branch"; it also carries the windows that
  can be detached into system windows ("multi-viewports"); the `DockBuilder`
  API, which places windows from code, is described there as "not great, it
  is unfinished" [read, github.com/ocornut/imgui/wiki/Docking].
- **Backends of the `docking` branch** [read, `backends/` folder and file
  headers]: `imgui_impl_sdl3` (platform: keyboard, mouse, gamepads,
  clipboard, detachable windows; known defect: mouse wheel lost on a
  minimised detached window, under Windows); `imgui_impl_opengl3` and
  `imgui_impl_sdlgpu3` (rendering, both support detachable windows);
  `imgui_impl_sdlrenderer3`.
- **SDL3** (github.com/libsdl-org/SDL), zlib: version 3.4.20 of 2026-11-03;
  published with it: the sources, a development archive for MinGW
  (`SDL3-devel-3.4.20-mingw.tar.gz`) and a disk image for macOS. Functions we
  depend on, all "available since SDL 3.2.0" [read, wiki.libsdl.org/SDL3]:
  `SDL_PutAudioStreamData` and `SDL_SetAudioStreamFrequencyRatio` (callable
  from any thread), `SDL_ShowOpenFileDialog` (main thread);
  `SDL_PumpEvents` "should only be called on the main thread".

**Renderer: OpenGL 3.3** (decided, § 10 point 14)
*(decision, MaaaX, 2026-11-20)*.

| | OpenGL 3.3 (`imgui_impl_opengl3`) | SDL_GPU (`imgui_impl_sdlgpu3`) |
|---|---|---|
| Tube-screen shaders | GLSL as text, compiled at run time: hot reload while tuning during milestone MV | one format per driver: SPIR-V (Vulkan), DXBC or DXIL (Direct3D 12), MSL (Metal) [read, SDL3 wiki, `SDL_GPUShaderFormat`]; hence offline compilation, for example by SDL_shadercross (zlib; SPIR-V and HLSL inputs; DXIL output requires `dxcompiler` and `dxil`) [read, `README.md` of SDL_shadercross, consulted on 2026-11-20], added to the MinGW chain |
| Xvfb (window tests, `EMUCPC_TEST_WINDOW` option, taken over from my earlier CPCEC-based EmuCPC) | Mesa software OpenGL (llvmpipe), installed on my workstation (`libgl1-mesa-dri` 25.2.8) [observed, 2026-11-20] | Mesa software Vulkan (lavapipe, `mesa-vulkan-drivers` 25.2.8 installed) [observed, 2026-11-20], not tried |
| Wine | Wine's `opengl32` on the host's OpenGL [deduced, to be tried at M0] | Vulkan through `winevulkan`, or Direct3D 12 through vkd3d [deduced, not tried] |
| macOS | deprecated since macOS 10.14, still working (OpenGL 4.1 at most), possible removal [read, Apple's archived OpenGL guide, developer.apple.com/library/archive/documentation/GraphicsImaging/Conceptual/OpenGL-MacProgGuide/opengl_rev_hx/opengl_rev_hx.html] | Metal; the Dear ImGui backend accepts MSL shaders from macOS 10.14 [read, the file's changelog] |
| Dear ImGui backend | the oldest and most used | younger; requires `ImGui_ImplSDLGPU3_PrepareDrawData()` before the render pass; texture type changed in 2025 [read, file header] |

Why OpenGL 3.3: it works with no extra tool in the three places where tests
run (Linux, Xvfb, and Wine [deduced, to be tried at M0]), and the CRT
shaders can be tuned live. Presentation is isolated behind a small
`Presenter` interface in `emucpc_ui` (upload the 12-bit texture, run the
shader chain, draw Dear ImGui); shaders are written in a subset of GLSL that
glslang can compile to SPIR-V: moving to SDL_GPU, should macOS remove
OpenGL, would only cost the `Presenter` and the shader compilation.
SDL_Renderer is not retained: designed for simple 2D drawing, it has not
been examined for a multi-pass shader chain.

**Ready-made widgets**, copied into `third_party/` at a recorded commit
(survey of 2026-11-20 [WEB]):

| Widget | Repository, version | Licence | Use |
|---|---|---|---|
| `imgui_memory_editor` | github.com/ocornut/imgui_club, last push on 2026-08-23 | MIT | base of the hex editor: read-only mode, go to an address, range highlighting, read and write functions supplied by the caller [read, repository page]; the tool plugs the `MachineView` into it for reading and `Command`s for writing (§ 6.4) |
| ImGuiColorTextEdit, goossens's fork | github.com/goossens/ImGuiColorTextEdit, 1.93.0 of 2026-10-18 (numbered like Dear ImGui), last push on 2026-11-19 | MIT | base of the code editor: syntax colouring without regular expressions, languages added through an API, text comparison [read, repository page]; this fork because the release notes of Dear ImGui 1.92.9 cite this rewrite and call BalazsJako's original "unmaintained" [read, release notes of v1.92.9 on GitHub, consulted on 2026-11-20]; a Z80 language with RASM syntax is still to be written; behaviour on long sources to be measured |
| ImPlot | github.com/epezent/implot, 1.1 of 2026-10-25 | MIT | profiler (time per routine, map of time against beam position), sound levels and waveforms, latency histograms |
| imgui-node-editor | github.com/thedmd/imgui-node-editor, 0.9.4 of 2026-10-14 | MIT | no planned use; noted for a possible node-based tool |

**Risks and countermeasures.**

- The Dear ImGui API moves (each version lists its breaking changes;
  example: texture type of the SDL_GPU backend, changed on 2025-08-08
  [read]) → Dear ImGui and its widgets copied at a recorded commit, upgraded
  together and on purpose (goossens's fork follows Dear ImGui's numbers);
  Dear ImGui confined to `ui` and to the views of `tools`.
- `docking` branch outside `master`, `DockBuilder` unfinished [read] →
  default layouts set once through `DockBuilder`, then kept by the user's
  `imgui.ini` file.
- Minimised detached windows under Windows (mouse wheel lost) [read] → known
  defect, no effect on emulation; to be watched at each upgrade.
- Look: Dear ImGui's style (`ImGuiStyle`) is enough for developer mode;
  the enhanced look draws its own menus (§ 6.2).

### 6.2 Mode, look and screen; threads, image, sound, keyboard

**Three independent settings** *(decision, MaaaX, 2026-11-28)*, which
replace the "two faces" decided on 2026-11-20 (a player mode with drawn
menus and the tube shaders, a developer mode with a sober theme and a sharp
screen): what the interface offers, what it looks like and how the CPC's
screen is rendered are three separate choices. A single shell in
`emucpc_ui` reads the `MachineView` and sends `Command`s; each setting
switches live (one key, one menu) without touching emulation, and none
contains any machine logic.

- **Mode: user or developer.** User mode is the emulator for everyday use,
  windowed or full screen: machine choice, media, snapshots, settings,
  navigable by keyboard and gamepad (Dear ImGui gamepad navigation,
  `ImGuiConfigFlags_NavEnableGamepad`). Developer mode adds the dockable and
  detachable windows (`docking` branch), the tools of § 6.4 and the agent
  panel (§ 6.5).
- **Look: enhanced or simple**, each with a light, dark or colour theme.
  The enhanced look draws its own menus through Dear ImGui's draw lists
  (`ImDrawList`: our fonts, our palette, our restrained transitions); the
  simple look uses Dear ImGui's ordinary widgets, styled by `ImGuiStyle`.
  In developer mode, the tool windows keep the ordinary widgets in both
  looks; the theme applies to them.
- **CPC screen: tube or sharp.** The tube screen is rendered by a chain of
  GLSL shaders in passes over intermediate textures: 12-bit buffer → levels
  and gamma from the display table → scanlines and spot profile → phosphor
  persistence (accumulation texture, double-buffered, decay per frame) →
  mask, curvature, reflections and vignetting of the tube. Look profiles
  (`CTM644`, `CM14`, television), parameters in a user file. Visual
  references: Retro Virtual Machine *(decision, MaaaX, 2026-11-20)* and,
  for the tube, photos of my Sony CRT television (RGB SCART), my visual
  reference, with no processing or latency. The sharp screen is scaled by
  an integer factor without smoothing.
- **Shaders touch neither `png`, nor `raw`, nor `bmp`, nor determinism**:
  they only see the displayed texture. A "screen copy" of what is displayed
  (shaders included) is a separate command, marked as such in the manifest.
- **Visual design milestone** (MV, § 8): mock-ups of the enhanced look and
  of the three themes (menus, typography, palette, animations) settled
  before the code, then the tube shader chain tuned against the references;
  within the budget of P6. The default of each setting is fixed there.

**Threads.** The main thread holds SDL3 and Dear ImGui (SDL3 wants its video
and its events on the main thread [read, SDL3 wiki, `SDL_PumpEvents`]); the
emulation thread owns the `Session`; SDL3 has its own sound thread; the
socket server has its own thread if it is open (in batch as in a window).
All origins (interface, socket, script) post their `Command`s into **a
single queue** (§ 2.5), which the emulation thread drains between two
instructions (§ 6.3); responses and events go back through one queue per
client; frames through triple buffering (last complete frame and frame in
progress); sound pushed by the emulation thread into an `SDL_AudioStream`
(`SDL_PutAudioStreamData`, callable from any thread [read, SDL3 wiki]),
which SDL3 resamples for the device.

- **Pacing**: emulation follows the fill level of the sound buffer (40 to
  60 ms targeted), with a ±0.5 % correction of the resampling ratio through
  `SDL_SetAudioStreamFrequencyRatio` (ratio from 0.01 to 100, callable from
  any thread [read, SDL3 wiki]) so as not to drift; the interface shows the
  last complete frame at the display's refresh rate (50/60 Hz judder
  accepted, a "50 Hz" option if the display allows it). None of this enters
  the core or batch mode.
- **Display**: texture of the 12-bit buffer, adjustable display table
  (gamma; the three levels of the classic CPC placed where the ASIC places
  them, levels 0, 6 and 15 [read, CPCEC `cpcec.c`, `video_asic_table`]); it
  touches neither `png` nor `raw`.
- **Keyboard**: SDL3 position codes (`SDL_Scancode`, physical keys,
  independent of the layout) mapped onto the matrix, adjustable table;
  numeric keypad = the CPC's f keys, the PC's F1 reserved for the interface
  (as in my earlier CPCEC-based EmuCPC); gamepads through SDL3's
  `SDL_Gamepad` API.
- **Window settings** in JSON in the user folder given by
  `SDL_GetPrefPath`, window layout in `imgui.ini`; never read in batch mode;
  a working folder that holds user settings is never deleted without listing
  its contents first (a settings file was lost that way in my earlier
  CPCEC-based EmuCPC).

### 6.3 A single command core

Batch, CSL, socket and interface go through the same door:

```cpp
namespace emucpc::session {
enum class Effect { Read, MachineWrite, Ui };          // drives the mixed-mode levels (§ 6.5)

struct CommandSpec {                                   // one row of a constexpr table
    std::string_view name, syntax, help;
    std::string_view params_schema;                    // JSON Schema text, served by `hello`
    Effect effect;
    OriginSet origins;
    Phase when;
};

struct Origin { enum class Kind { Human, Agent, Script, Csl } kind; ConnId conn = {}; };

using Command = std::variant<cmd::Model, cmd::Crtc, cmd::Run, cmd::Png, cmd::Trace, cmd::Dump,
                             cmd::State, cmd::Key, cmd::Reset, cmd::Break, cmd::ReadMemory,
                             cmd::Snapshot, cmd::At, cmd::Ui /* … */>;

class Session {
public:
    Result<Response, CommandError> execute(const Command& cmd, Origin origin);
    std::vector<SessionEvent> pump(Budget budget);     // advances running jobs
};
}
```

- **Readers**: our language (one command per line, `#`), CSL (one
  instruction may yield several commands; `;`, ASCII and typographic quotes,
  `csl_load`) [CSL], R23, the JSON of the native socket and the ACE facade
  [ACE-DL API], S1-S4, interface actions. No mixing of syntaxes within one
  file.
- **A single queue**: all origins post their commands into it; the
  emulation thread applies them in order, between two instructions (S8);
  each command keeps its `Origin`, which the log and the agent panel see
  (§ 6.5). `std::visit` on the `Command` selects the handler; a command added
  to the `std::variant` without a handler does not compile.
- **Long commands** (`run`, `sheet`, `stats`, `wait_ssm`, `run until`):
  jobs that `pump` advances; in batch mode, to the end; on the socket and in
  the window, in slices, the end signalled by a `stopped` event (S5-S6).
- **Timestamps**: every response carries the emulated instant (frame, µs,
  phase, line, CRTC counters) (S7); every applied command enters the
  replayable log with its origin and its application tick (S8), exported as
  a script through `at <tick>` lines.
- **Help**: `--help-script` and the socket's `hello` command (S13) come out
  of the same `constexpr` table of `CommandSpec`, JSON schemas of the
  parameters included (this is what `emucpc-mcp` reads); the block in the
  documentation is a copy of it checked by the tests, as in my earlier
  CPCEC-based EmuCPC (its point P12).
- **Outputs**: `--out` folder in batch mode; on the socket, base64 in the
  response or a file with path and checksum, at the client's choice (S9);
  manifest and exit codes taken from the batch mode of my earlier
  CPCEC-based EmuCPC (archived, not published): 0 script run to the end,
  1 emulator could not start, 2 bad command line, 3 script error, 4 output
  impossible, 10 to 255 status chosen by the script (`quit`), 1 to 9
  reserved for EmuCPC; plus 5 (timeout) and 6 (assertion).

### 6.4 Tools: interface, registry, list

```cpp
namespace emucpc::tools {
struct ToolContext {
    const MachineView& view;     // light copy published each frame and after each state change
    CommandClient& cmd;          // the only way to act on the machine
    const Symbols& symbols;
    ToolSettings& settings;
};

class Tool {
public:
    virtual ~Tool() = default;
    virtual std::string_view id() const = 0;
    virtual std::string title() const = 0;
    virtual void show(ToolContext& cx) = 0;                          // Dear ImGui calls inside
    virtual void on_event(const SessionEvent&, ToolContext&) {}
};

using ToolFactory = std::unique_ptr<Tool> (*)();
std::span<const ToolFactory> builtin_tools();                        // compile-time registry
}
```

- **Compile-time registry** (`builtin_tools()` returns factories): no
  dynamic plug-ins, because C++ has no stable ABI between our compilers
  (gcc, MinGW, Apple clang) and Dear ImGui keeps its context in a global
  variable private to each loaded module [deduced]; a contributor adds a
  tool through a pull request. Adding a tool = one class and one line.
- A tool **never touches the machine**: it reads `MachineView` (a light copy
  published each frame and after each command that changes the state:
  registers, counters, beam) and sends `Command`s. Whatever it does, a
  script or the socket can do; conversely, an agent's `ui.*` commands (open,
  place, highlight, annotate) reach the tool through `on_event` (§ 6.5).
- The **model** of each tool (assembler, DSK catalogue, sprites, tracker
  patterns) lives in a target without Dear ImGui; only the view uses it:
  changing the interface library would only cost the views.

| Tool | Content | Grounds |
|---|---|---|
| Debugger and inspector | disassembly with symbols, stepping (into, over, out, line, frame, tick), breakpoints on exec, memory, I/O with masks, conditions, counters, specialised ones (FDC, VBL, HBL, INT, WinAPE and Maxam opcodes), views of CRTC, GA, ASIC (sprites, DMA), PPI, AY, FDC, beam | [ACE-DL API], R27, [chips `ui/ui_dbg.h`, `ui/ui_cpc.h`], WinAPE help (memory and port breakpoints with conditions and pass counters), noted for step E9 of my earlier CPCEC-based EmuCPC |
| Profiler and timing | time per PC and per routine, map of CPU time against beam position, WinAPE-style `timer_start`/`timer_stop` timers, interrupt latency; graphs through ImPlot | WinAPE help (`timer_start`/`timer_stop` in µs), noted for step E9 of my earlier CPCEC-based EmuCPC; ImPlot (§ 6.1) |
| Hex editor | views `z80` (what the Z80 reads now, ROMs and ASIC page as paged in), `ram` (physical RAM by offset), `asic` (the ASIC page 4000h-7FFFh), `cart` (a 16 KB cartridge bank), the views of `dump` in my earlier CPCEC-based EmuCPC; difference against a snapshot; on `imgui_memory_editor`. Ideas taken from ImHex (https://github.com/WerWolv/ImHex, GPL-2.0, also built on Dear ImGui; read for its ideas, no code copied, § 9.3): an inspector of the bytes under the cursor (8 and 16 bits, signed, Z80 instruction, CPC or Plus colour, pixels in modes 0, 1 and 2), templates of known structures (AMSDOS header, SNA, DSK track information, CPR chunks, sprite data), bookmarks, highlighting by region (ROM, RAM, ASIC page, screen), a region shown as an image | § 6.1; ImHex *(decision, MaaaX, 2026-11-28)* |
| Code editor | on ImGuiColorTextEdit (goossens's fork): Z80 colouring with RASM syntax (language to be written), then, with the assembler (M11), assembly on save, errors in the margin, symbols sent to the debugger | `asm`, § 6.1 |
| Assembler and disassembler | also as standalone binaries; round trip with `rasm` (reassembled to the same bytes, a warning when that is not possible) | *(decision, MaaaX, 2026-11-18)* |
| Media manager | DSK/EDSK (AMSDOS catalogue, add, extract, create), CPR (banks), SNA (contents), CDT (blocks); SDL3 file dialogs | `media` |
| Graphics editor | screens in modes 0/1/2, 16 × 16 sprites of the Plus, 12-bit palette, binary and source export, live writing into the machine | *(decision, MaaaX, 2026-11-20)* |
| Graphics viewers | screens, sprites, palettes and fonts found in memory or in media files, shown as they would be displayed, without editing them | *(decision, MaaaX, 2026-11-28)* |
| Tracker | a music editor with a playback mode: three AY voices and the DMA lists of the Plus, playback in the emulator, export for a player; waveforms through ImPlot | *(decision, MaaaX, 2026-11-20)*; editor with a playback mode *(decision, MaaaX, 2026-11-28)* |
| Music viewers | the AY registers and the DMA lists of the running machine or of a file, shown per channel (notes, envelopes, levels, noise) | *(decision, MaaaX, 2026-11-28)* |
| Bridge to the real machine | upload, run, reset and fetch back through the M4 Board (`xfer`, from Duke's `cpcxfer`), `.cpr` cartridge on the Plus; RGB image captured with the Rigol DHO804, rebuilt as `raw` and compared; Hantek 6022BL captures realigned and merged, compared with the trace; results of the identification program | *(decision, MaaaX, 2026-11-20)*, § 5.7, § 5.8 |
| Agent panel (developer mode) | live log of commands by origin, levels, pending approvals, suspension and withdrawal of control | § 6.5 |

The ready-made widgets make the hex editor and the profiler graphs almost
free, and the code editor much cheaper: the widget exists, what remains is
the Z80 language and the connection to the assembler [deduced]. Hence the
proposed order (§ 10 point 11). Each tool ships with its page of the user
manual, translated into the interface's languages, written with the tool
itself (F19).

### 6.5 Mixed mode: the human and the agent on the same session

*(decision, MaaaX, 2026-11-20)*: an agent works in the instance that is open
in developer mode, while I watch it and use it. Nothing new in the core: it
is the command core of § 6.3, opened to the socket by the graphical
instance, plus what is needed to see and control what the agent does.

**Connection.**

- The graphical instance opens the socket server on request (menu, or
  `--serve` alongside the window), **locally only**: `127.0.0.1` (S3),
  never another network interface; a random token, written to a user file
  readable by that user only, is required on the first line. Several agents
  can connect; each has its identifier, its level and its row in the panel.
- The protocol is that of F7 (JSON per line, `id`, events, S7 timestamps):
  an agent writes the same way for a windowless instance (`--serve`) and for
  the user's window.

**What the agent can do.**

- On the machine: pause, resume, step, breakpoints, memory read and write,
  `state`, traces, captures, media loading, keys and typed text, snapshots.
  Each command goes through the single queue and is applied between two
  instructions, and the `MachineView` is published **right after** each
  command that changes the state, in addition to each frame: every open
  window updates, even with the machine paused.
- On the interface, so that the human sees what it does: `ui.*` commands —
  open a tool or bring it to the front, take the disassembler or the hex
  editor to an address, highlight a range (duration, colour), set a label or
  an annotation (stored in the project's symbol table, not in the machine),
  show a message. They never change the machine state: without a window,
  they are accepted, logged and have no effect.

**Control by the human.**

- **Agent panel** (developer mode): live log of every command and its
  response, with its origin (human, agent n, script), its emulated instant
  and its status; buttons to suspend the agent (its queue is held), withdraw
  its control, change its level.
- **Levels** per agent: **read-only** (queries, captures, traces, `ui.*`);
  **ask** (any command that changes the state of the machine or of the
  media waits for the human's approval in the panel, with "accept for this
  session"); **full control**. Default: **ask**. `ui.*` commands never
  require approval.
- **Run/pause arbitration**: each pause has an owner. The human always
  wins: a human pause can be lifted by an agent only at the full-control
  level; an agent can always pause (it is harmless) and lift its own pauses.
  Breakpoints carry their owner; the stop is signalled to all (`stopped`,
  S6). When an agent disconnects, its pending approvals are dropped and the
  run state stays as it is (in mixed mode, no "continue" on disconnection,
  unlike ACE [ACE-DL API]; ACE's behaviour is kept in batch mode, S12).
- **No race** between the interface and the socket: there is only one
  queue and one consumer (the emulation thread); interface actions are
  `Command`s like any other. A heavy request from an agent (full `dump`,
  streamed trace) is split by `pump` according to a per-frame budget (P6).

**Reproducibility.** The session log (D3) records each applied command, its
origin and its **application tick**, and the human's inputs (keys, gamepad)
as timestamped inputs. It is exported as a script in our language, each line
preceded by `at <tick>`; replayed without a window, it gives back the same
bytes (test of M10b: a recorded mixed session, replayed in batch, with
identical `state` hashes and captures). `ui.*` commands appear in it as
timestamped comments.

**MCP adapter: `emucpc-mcp`.** A **small separate program**, in the same
repository, that speaks MCP (Model Context Protocol) on its standard input
and output to the agent (Claude Code, for example) and our socket protocol to
an EmuCPC instance: the user's window instance (mixed mode, with the token)
or a windowless instance it starts itself (`--serve`). Why a separate
program:

- **A single source of truth**: it knows no command by heart; on
  connection, it asks for the command table (`hello`, S13: names, syntax,
  help, JSON schema of the parameters, taken from `CommandSpec`) and turns
  it into MCP tools. A command added to the core shows up by itself.
- **Levels and panel apply**: the MCP agent is a socket client like any
  other, visible and controllable.
- **Isolation**: MCP moves fast. Its 2026-07-28 revision, the current
  version of the specification, removes the `initialize` handshake in
  favour of metadata carried by each request (`_meta`) and a
  `server/discover` request that every server must serve; on stdio, a
  client that handles both eras "SHOULD" probe with `server/discover` and
  fall back to `initialize` against a server older than 2026-07-28 [read,
  modelcontextprotocol.io/specification/2026-07-28/changelog.md,
  …/basic/transports/stdio.md, …/specification/versioning.md, consulted on
  2026-11-20]. Its dependencies and its upgrades therefore stay out of
  `emucpc` and of the core; the adapter shares no code with the build and
  follows the documented socket protocol (`docs/protocol.md`).
- **Transport**: MCP's stdio is JSON-RPC with one message per line, no
  embedded newline, nothing else on standard output, logging on standard
  error [read, `stdio.md`]: very close to the framing of our socket (JSON
  per line).

**MCP library** (survey of 2026-11-20 [WEB, github.com/modelcontextprotocol
organisation]): official SDKs in C#, Go, Java, Kotlin, PHP, Python, Ruby,
Rust, Swift and TypeScript, **none in C++**. Licences: the MCP project is
moving from MIT to Apache-2.0 ("All new code and specification contributions
to the project are licensed under Apache-2.0", `LICENSE` files of the
TypeScript and Rust SDKs [read]); the Python SDK is under MIT [read].
Community C++ SDKs, unofficial: `hkr04/cpp-mcp` (MIT), `0xeb/fastmcpp`
(Apache-2.0), `Neumann-Labs/mcp-cpp` (GPL-3.0), `KotDath/mcpp` (MIT, alpha,
last push in February 2026); whether they follow the 2026-07-28 revision is
not verified. An official conformance suite exists
(github.com/modelcontextprotocol/conformance).

Decided (§ 10 point 16): **`emucpc-mcp` in Python, on the official SDK**
*(decision, MaaaX, 2026-11-20)* (`pip install "mcp[cli]"`, version 2.3.0 of
2026-10-02, MIT, Python ≥ 3.10 [read, PyPI]). The SDK handles both eras of
the protocol: its client probes with `server/discover` and falls back to
`initialize` against an old server; its server, the side `emucpc-mcp`
needs, answers `server/discover` on all transports and also serves clients
that use the handshake [read, `docs/protocol-versions.md` and
`docs/run/legacy-clients.md` of v2.3.0, consulted on 2026-11-20; the second
file only shows this in detail for Streamable HTTP, serving old clients over
stdio is to be checked at M10b]. It is the shortest path: the SDK absorbs
the protocol revisions; what remains is to open the socket, read `hello`,
declare one MCP tool per command through the low-level handlers
(`tools/list`, `tools/call`) and relay, of the order of 150 lines [deduced;
the low-level API of 2.x is to be checked at M10b]. The price: Python 3.10
or later for whoever wants the adapter, not for whoever only wants the
emulator. It is tested by ctest (label `mcp`, skipped without Python or the
SDK) against a `--serve` instance. Fallback, kept with the decision, should
a native binary without Python become necessary: an `emucpc-mcp` in C++ on
nlohmann/json, an MCP server limited to tools (answer to `server/discover`
and, for clients older than 2026-07-28, to `initialize`; `tools/list`,
`tools/call`, `notifications/cancelled`), checked by the official
conformance suite; that is more code to revisit at each protocol revision.
The community C++ SDKs are not retained: unofficial, tracking of revisions
not established.

Heavy data (captures, traces) is returned as file paths with a checksum
(S9), not as base64 in the agent's context.

---

## 7. Risks and open questions

Each item carries a recommendation; those that needed my decision are taken
up in § 10. Q1, Q27 and Q29 are settled (§ 10 points 14 to 16): the column
then gives the decision. Tests on the real machine go through the bench of
§ 5.7.

| # | Question | Recommendation |
|---|---|---|
| Q1 | **Renderer under Dear ImGui**: OpenGL 3.3 or SDL_GPU | **Decided** (§ 10 point 14) *(decision, MaaaX, 2026-11-20)*: OpenGL 3.3; works as is under Linux and Xvfb, to be tried under Wine at M0, GLSL shaders tunable while running; presentation isolated behind `Presenter`, so that it can move to SDL_GPU if macOS drops OpenGL (§ 6.1). |
| Q2 | **Speed at tick level** (×50 = 800 M ticks/s) | Fast model + reference + equivalence, measured at milestone M2 before anything else is built; fallback: rendering on a second thread (§ 3.11). |
| Q3 | **Calibrating the HDL against the Compendium** (one-tick differences between MiSTer, AMSGateArray and measurements) | Order of authority of § 3.12: the Compendium settles matters at tick level, the real machine beyond it; each calibration is a test with its page. |
| Q4 | **Trace timestamps at the tick of the access** (the archive timestamped at the end of the instruction) | Adopt it; add `k` and `px`; convert in the differential; **warn the readers of the old format** (test tools in another project of mine) before the first trace in the new format. |
| Q5 | **CRTC 3 versus 4** | A single implementation: without the ASIC functions, no known behaviour tells the two apart today [Compendium p. 21], with one exception, specific to type 3 and carried by a type trait: R4 set to 0 at C0 = 0 during an I/O that also selects a ROM (bit 5 of B at 0) can make C4 overflow [Compendium p. 103]; bit 3 of status register 2 might tell them apart, not verified [Compendium p. 293]; R4 compared for equality on both [Compendium p. 103]; the differences lie in the gate array (40489 or 40226) and the PPI; `crtc 4` = "cost-down" 6128; `crtc 3` without a model = 6128 Plus (Shaker scripts select CRTC 3 or 4 without naming a model [Shaker]). |
| Q6 | **Last byte of the unlock sequence**: `CD` (CPCEC, Compendium), `CD EE` (Arnold V 1.5, the Arnold emulator), any 15th byte (MAME) | The Compendium prevails over Arnold V (§ 3.7): `CD` unlocks, the next byte is an acknowledgement of any value [Compendium p. 33]; KLAX unlocks without `EE`. Test the three endings through the M4. |
| Q7 | **Width of the PRI comparison** | 8 bits (`VCC & 31`, `RC & 7`), measured by [XHW] and consistent with the warning of Arnold V about the split; CPCEC's 9 bits as an option. Test: PRI = 8 over 312 lines, 2 interrupts per frame expected. |
| Q8 | **Instant of an `OUT`**: before the wait states (chips: `_iowrite` before `_wait()` [chips `chips/z80.h`]), after them (CLK: action on the terminal bus cycle [CLK `Machines/AmstradCPC/AmstradCPC.cpp`]), at the start of the instruction (the Arnold emulator: the cycle updates around `Z80_DoOut` are commented out [Arnold `src/cpc/z80/z80funcs.h`]), at the µs of IORQ (CPCEC: duration split at IORQ by `Z80_STRIDE_IO` [CPCEC `cpcec.c`]) | None of these conventions: the edges of the I/O cycle at tick level, against the k8 latch of the GA and the CRTC's sampling edge; the result must give back the Compendium's µs (3rd, 4th on CRTC 3/4, 5th for `OUTI`) [Compendium p. 26]. |
| Q9 | **DMA**: rewriting SAR, Z80 wait, instant of the cycles | Arnold V prevails: no stop on SAR, Z80 wait of up to 8 µs on the PPI during a LOAD, "dead cycle + fetches + executions" cycles that give back the measured offset [AV5 §2.6] (channels 0, 1, 2 at t, t + 8 µs, t + 16 µs, [measured] on my 6128 Plus, 2026-11-17). Tests: test pattern rewriting SAR; READY on the Hantek. |
| Q10 | **ASIC palette in two steps** | No setting: timestamping each byte at its tick produces the intermediate colour. Confirmation test on the Rigol DHO804 (magenta, white, green). |
| Q11 | **Stereo mix of the classic CPC** | Same resistor network as the Plus, without capacitor or transistor [SM6 p. 17]: same default matrix; which pin is left, level and crosstalk to be measured on the DHO804 on my 6128. |
| Q12 | **Reset of R52 by VSYNC**: 2nd HSYNC (HDL, Compendium) or 3rd (MAME) | 2nd [MiSTer `rtl/GA40010/syncgen.v`], [Compendium p. 283]. |
| Q13 | **Credit of the Compendium** (CC BY-NC-ND) | **Decided** (§ 10 point 9) *(decision, MaaaX, 2026-11-21)*: from publication on, the credit the Compendium asks for [Compendium p. 13] in `CREDITS.md`, in the sources that use it and in the "About" window, with the link Shakerland asks for [Shaker]; no derived document in the repository (§ 9.3). |
| Q14 | **HFE** | Not now: FlashFloppy reads CPC DSK images (to check on my Gotek); HFE when a protection needs it. |
| Q15 | **Analogue ports, emulated M4 Board, Multiface II, PlayCity** | The analogue ports of the Plus, specified by [AV5 §2.9], come in at M5; the rest after M12; emulating the M4 is a job of several days (estimate). |
| Q16 | **Internal snapshot format** | SNA v3 + versioned `EMUC` block (§ 4.2). |
| Q17 | **RAM contents at power-on** | Fixed pattern by default, seeded random as an option (RAM not cleared at start-up is one of the emulator-detection methods listed on the CPCWiki page "Emulator evaluation tools" [WEB]). |
| Q18 | **CRTC types, gate array and Z80 of my 464 and 6128; revision of my 6128 Plus's ASIC** | Identification program (§ 5.8), run through the M4 as soon as I have it, even before the emulator covers every type. |
| Q19 | **TCP framing of ACE-DL** | Read it in the VS Code extension, or ask its author, before writing the facade: the documentation does not give it [ACE-DL API]. |
| Q20 | **Instant the PRI interrupt rises**: start of HSYNC (CPCEC), end (MAME), "end of line" (Arnold V), 10 µs after the start of HSYNC "to be checked" [XHW] | Start of HSYNC by default; measure INT against C-SYNC with the Hantek on the Plus. |
| Q21 | **Line of the split defect**: 55 (Arnold V) or 56 [XHW] | Let the 8-bit model produce it; RGB capture at both values. |
| Q22 | **Vector 0 instead of 6 for the PRI** ([XHW] with automatic acknowledgement, CPCEC through bit 13 of the PC) | Both rules active; a test program that separates the two causes. |
| Q23 | **Sprite erased during an access to its data** [AV5 §2.1] (my readings of the emulators say nothing about it) | Emulate it; check it on the DHO804 (writes into a sprite's data while it is displayed). |
| Q24 | **Clocks of the Plus**: 40 MHz master, `CLK16` and `CLK4` | Measure on the DHO804 the regularity of the edges of `CLK16` and the relative phase of the two; if `CLK16` is not regular, record it, without changing the step (§ 3.1). The absolute value matters little: it varies from one machine to another with the crystal's tolerance; 40 / 16 = 2.5 not being an integer, the question is whether `CLK16` comes from another source (drifting phases) or from a division alternating by 2 and by 3 (irregular edges) [deduced]. |
| Q25 | **Sound output stage**: compression and load not measured on a staircase; cut-off of the coupling deduced from the schematic (≈ 5 Hz), not measured; impedance of the headphones not recorded | Defaults of § 3.8; staircase test pattern unloaded and under load on the 6128 Plus, then on the 6128; cut-off read from the same pattern. |
| Q26 | **Security of the mixed mode** | Local listening only, token in a user file, "ask" level by default, visible log (§ 6.5). |
| Q27 | **MCP**: a young protocol that moves (revision 2026-07-28 without `initialize`), with no official C++ SDK | **Decided** (§ 10 point 16) *(decision, MaaaX, 2026-11-20)*: separate program `emucpc-mcp`, in Python on the official SDK, built on the command table read at connection; nothing MCP in the core nor in `emucpc`; C++ fallback checked by the official conformance suite (§ 6.5). |
| Q28 | **Replay of a mixed session** | `at <tick>` in our language; M10b test: session recorded then replayed in batch, same bytes; any `ui.*` command that would change the machine is a fault. |
| Q29 | **Test framework and JSON library** | **Decided** (§ 10 point 15) *(decision, MaaaX, 2026-11-20)*: doctest (MIT, one header, `should_fail` for known deviations) for unit tests, benches as programs declared to ctest; nlohmann/json (MIT, `ordered_json`) outside the core; simdjson only if reading SingleStepTests is too slow, with a measurement to back it (§ 5). |
| Q30 | **No memory safety at compile time** (C++) | State as values with no internal pointer; warnings as errors, ASan + UBSan on the fast tests, `_GLIBCXX_ASSERTIONS` in Debug, clang-tidy; purity of the core checked through links, includes and symbols (§ 0.1, § 2.1). |
| Q31 | **Bus value in IM 2 on the classic CPC**: undetermined and variable from one machine to another according to the Compendium [Compendium p. 285], "normally 0x0ff" according to [XHW] | FFh by default, an emulation choice (§ 10 point 7), to be checked on the machines: read on my 464 and 6128 by the identification program (§ 5.8). |

Risks of method: the workload (the video domain twice, four benches of
truth, two looks and two screens of the interface); the uncertainties of the Compendium (59
by my count), which can only be resolved on machines I do not all have; the
ASIC with no hardware description, judged by a pre-production
specification, old measurement notes and a single machine; the lack of
memory safety at compile time, compensated by the checks of § 0.1; the
mixed mode, which must never become a second path to the machine.

---

## 8. Order of milestones

Each milestone ends on an automatic oracle, for long coding runs without
stopping: as long as the oracle is not green, I code; when it is, I move on
to the next one. No dates. The working plan is `ROADMAP.md`, whose steps follow these
milestones in order (M0 is step E1, M1 is E2, M2 is E3, MB is E4, M3 to
M10 are E5 to E12, M10b is E13, MV is E14, M11 to M14 are E15 to E18).
Two milestones run alongside the main sequence:
**MB** (bench of the real machine), as soon as the M4 Board is here; **MV**
(visual design of the enhanced look and of the tube screen), as soon as M10
has laid down the shell.

| Milestone | Content | Oracle |
|---|---|---|
| M0 CMake skeleton, Z80 and SingleStepTests | public repository `MaaaX-EPOCH84/emucpc` with a fresh history (§ 9.5), commits under the `MaaaX-EPOCH84` identity, `LICENSE` GPL-3.0-or-later, `CREDITS.md`, `third_party/VERSIONS.md`; CMake and its presets (Linux, MinGW), `ci/deps.sh` (SDL3), MinGW `-posix` variant and `libwinpthread` settled, OpenGL 3.3 tried under Wine (§ 0.1, § 6.1), `ci/run.sh`: Linux, Windows through MinGW under Wine, ASan + UBSan build, clang-tidy, `check_core.sh`, `check_third_party.sh`, same bytes under Linux and under Windows; `pre-commit` hook; Z80 exact in results (every instruction, WZ, Q, P, IFF, IM, HALT) on a flat bus, doctest; `emucpc-ssts` bench; empty `emucpc --help-script`; GitHub workflow (Linux, Windows, macOS, no ROM) when the public repository is created | local CI green, SingleStepTests sample included, under Linux and under Windows (Wine); full SingleStepTests green on demand; licences of the copies checked; then workflow green on the three systems |
| M1 Z80 at tick level | edges of each machine cycle timestamped at the tick, `ready` and Tw, bus activity T by T, SSM detection, NEC and ST variants | bus activity of SingleStepTests; z80test (Zilog CRCs); SSM codes detected |
| M2 Phases and speed bench | reference 40010 at tick level, coupled to the Z80 through READY; minimal CRTC (standard counting of type 1) and 64 KB of RAM, enough to produce HSYNC, VSYNC and INT; fast model; tables drawn from the reference; equivalence harness; `emucpc-bench` on the four synthetic programs (assembled by `rasm` until M11, sources and binaries in the repository) | durations of Compendium ch. 26 and access µs of ch. 4.4 and 8 produced by the model; equivalence green; **≥ 800 M ticks/s** without drawing, otherwise the means are revised before M3 |
| **MB Bench of the real machine** (alongside, as soon as the M4 is here) | `bridge`: M4 Board through `xfer` then natively, `ci/hw.sh`; identification program (§ 5.8, by `rasm`); reading of the French system cartridge; DHO804 → `raw` tool; merging of the Hantek captures; staircase audio test pattern | identification read on the 464, the 6128 and the 6128 Plus; one frame of the Plus rebuilt as `raw`; one send-run-fetch round trip with no human action |
| M3 6128 machine and batch | memory and pages, ROMs, expansions, PPI, keyboard, CRTC (types read by MB first, otherwise 1 then 0), R52, monitor, rendering; session, language (`model`, `crtc`, `ram`, `run`, `bmp`, `png`, `raw`, `quit`), manifest, exit codes; start-up up to BASIC; minimal window (image and keyboard) so that I can see | determinism; BASIC prompt against the archive (local differential) |
| M4 Batch parity | `trace` (timestamped at the tick), `dump`, `state`, `sheet`, `stats`, geometry, full frame; `load bin`; differential with the archive | tests and checkers of the batch mode of my earlier CPCEC-based EmuCPC (archived, not published: script cases, manifest, trace, port, event, count, sheet and stats checkers) ported (public on our cartridges, local on test cartridges from another project of mine, never published); deviations from the archive classified; readers of the old trace format warned of tick timestamps |
| M5 Plus | ASIC as in § 3.7 (Arnold V, `Quirks`, IVR, integrated PPI, ADC), cartridges, GX4000; DMA at the cycles of the specification | our cartridges in `tests/data`, Arnold V and [XHW] conformance tests (§ 5.5), beam at pixel level, `res/plus` OK/KO binaries, cases A1-A3; locally, the one-off cross-check of point P32 of my earlier CPCEC-based EmuCPC, on test material from another project of mine; first tests of Q6, Q7, Q20 on the machine through MB |
| M6 Media and control | µPD765, DSK/EDSK, tape CDT/CSW/WAV, timed keys and text, CSL, SSM, `reset`, `run until/within`, `run us/lines`, `at <tick>` | Shaker runs to the end; Still Rising from disc |
| M7 Exhaustive CRTC and gate array | the five types, 40007/40008, the Compendium inventory complete; identification program validated on the five types | inventory: everything "done" or a deviation written down; Shaker contact sheets against photos; identification right everywhere |
| M8 Sound | AY after lvd, output stage of § 3.8 (4 % crosstalk off by default), `wav` and `wav raw`, AY and DMA traces, level per frame | cases A1-A10 (§ 5.5; [measured] on my 6128 Plus, 2026-11-17 to 2026-11-19); WAV files identical on the three systems |
| M9 States and socket | SNA v3 + `EMUC` snapshots, rewind, `on … do`, `assert`, breakpoints, log; native server and ACE facade; `wire` | snapshot round trip per component; protocol conformance tests; ACE-DL differential |
| M10 Interface, developer mode | Dear ImGui shell on SDL3 and OpenGL 3.3, dockable and detachable windows, debugger and inspector, hex editor (`imgui_memory_editor`), media manager, profiler (ImPlot), code editor without assembly (ImGuiColorTextEdit, Z80 highlighting); user mode, simple look and sharp screen (§ 6.2) | my own trials; window under Xvfb as an option, like the `EMUCPC_TEST_WINDOW` option of my earlier CPCEC-based EmuCPC |
| M10b Mixed mode and MCP | socket opened by the graphical instance, origins, single queue (in place since M9), levels, agent panel, `ui.*`, log export; `emucpc-mcp` (Python, official SDK) | mixed session recorded then replayed in batch, same bytes; an MCP agent drives a windowless instance and my window |
| **MV Visual design** (alongside, after M10) | mock-ups of the enhanced look and of its themes approved by me, drawn menus, GLSL shader chain of the tube screen, aspect profiles | my approval of the mock-ups, then of the screen; budget P6 met; `png` and `raw` identical with shaders on or off |
| M11 Assembler | assembler, disassembler, standalone binaries, code editor connected to the assembler (assembly on save, errors in the margin, symbols) | same bytes as `rasm`; disassembler round trip |
| M12 Accuracy on the machine | campaign Q6-Q12, Q18, Q20-Q25, Q31 through the M4, the DHO804 and the Hantek | each question closed by a recorded measurement |
| M13 Creation | graphics editor and viewers, tracker and music viewer, expansions (Multiface II, DDI-1), HFE if needed | depending on the tool |
| M14 Sound expansions | the configurable card of my own design (number of AY chips, clocks, output side of each channel, ports), the PlayCity as a particular case of it (§ 3.8) | PlayCity music played as on the real card; the card's settings recorded in the manifest |

The Plus comes before the discs because my first use case runs from
cartridges; the speed bench comes before the machine because it is the one
that can invalidate the timing model; MB runs as soon as the M4 is here
because its answers (CRTC types, ASIC) steer M3, M5 and M7; the mixed mode
comes after the socket and the developer mode, of which it is only a
composition.

---

## 9. Public project: licence and provenance

EmuCPC is a public open-source project, under GPL-3.0-or-later, in the
repository `MaaaX-EPOCH84/emucpc` with a fresh history, commits under the
`MaaaX-EPOCH84` identity. What follows is not legal advice; it is the
discipline that lets me publish without taking over what I have no right to
take over. Usual reading adopted: a hardware behaviour is not protected;
its expression (text, code, schematic, laid-out table) is.

### 9.1 Licence of the project: GPL-3.0-or-later

Licences of what I read:

- **GPL**: CPCEC (GPL v3: header of `cpcec.c`, `gpl.txt` [CPCEC]);
  Caprice32 (`COPYING.txt` in GPL v2; "or (at your option) any later
  version" in 92 files of `src/`, including `cap32.cpp`, no notice in
  others, including `asic.cpp` [observed on 2026-11-20 in the Caprice32
  clone, commit `a0d78f0`]) [Caprice32 `COPYING.txt`]; the Arnold emulator
  (GPL-2.0 or later) [Arnold `LICENSE`, `src/cpc/asic.c`]; Xcpc (GPL-2.0 or
  later) [Xcpc `lib/xcpc/libxcpc.cc`]; MAME's `amstrad*.cpp` (GPL-2.0+)
  [MAME `src/mame/amstrad/amstrad_m.cpp`]; gate array, CRTC, PPI and FDC
  of MiSTer (GPL v2 or later) [MiSTer `rtl/GA40010/ga40010.sv`];
  AMSGateArray (GPL v2+ headers, GPL v3 `LICENSE` file) [AGA
  `Verilog/AMS40010.v`, `LICENSE`]; reverse-engineered schematic of the AY
  by lvd (`lvd2/ay-3-8910_reverse_engineered`, GPL-3.0 according to the
  GitHub API [WEB]).
- **Permissive**: CPCCore and SugarboxV2 (MIT) [CPCCore `LICENSE`],
  [Sugarbox `LICENSE`]; CLK (MIT according to the badge of its `README.md`,
  file absent from my partial copy) [CLK `README.md`]; chips (zlib) [chips
  `LICENSE`]; MAME's `mc6845`, `ay8910`, `i8255`, `upd765` (BSD-3-Clause)
  [MAME `src/devices/video/mc6845.cpp`]; RASM (MIT, its `LICENSE` file,
  github.com/EdouardBERGE/rasm); z80test and SingleStepTests (MIT) [SRC].

What the licence entails: a single licence for the whole repository,
compatible with all the dependencies of § 9.2 (MIT and zlib; Apache-2.0,
compatible with GPL v3 and not with v2, if one of the options of § 9.2
brings it in) and with the GPL-2.0-or-later and GPL v3 sources the
reference 40010 is closest to; a source under GPL-2.0 only, or of uncertain
licence such as the Caprice32 files without a notice, is read only to
understand.
Code taken from a permissive source (RASM, CPCCore, chips) keeps its
original notice in the file and in `CREDITS.md`. As long as I am the only
author of a library (the Z80, the formats, the assembler), I can also
publish it under MIT OR Apache-2.0; to be decided before the first outside
contribution to that library.

### 9.2 Dependencies and their licences

Survey of 2026-11-20 [WEB, GitHub API: SPDX licence of the repository,
latest published version, latest push]:

| Dependency | Version and state | Licence | Role | Where |
|---|---|---|---|---|
| Dear ImGui, `docking` branch (github.com/ocornut/imgui) | 1.93.0 of 2026-10-14; latest push on 2026-11-18 | MIT | interface | `ui`, views of `tools` |
| SDL3 (github.com/libsdl-org/SDL) | 3.4.20 of 2026-11-03 | zlib | window, sound, keyboard, gamepads, file dialogs, user folder | `ui` |
| OpenGL 3.3 | system API; loader shipped with the `imgui_impl_opengl3` backend (`imgui_impl_opengl3_loader.h`) | (system) | rendering, tube-screen shaders | `ui` |
| `imgui_memory_editor` (github.com/ocornut/imgui_club) | latest push on 2026-08-23 | MIT | hex editor | `tools` |
| ImGuiColorTextEdit, goossens fork (github.com/goossens/ImGuiColorTextEdit) | 1.93.0 of 2026-10-18; latest push on 2026-11-19 | MIT | code editor | `tools` |
| ImPlot (github.com/epezent/implot) | 1.1 of 2026-10-25 | MIT | graphs | `tools` |
| nlohmann/json (github.com/nlohmann/json) | 3.12.0 of 2025-04-11; latest push on 2026-11-18 | MIT | JSON | `session`, `server`, `wire`, benches |
| doctest (github.com/doctest/doctest) | 2.5.3 of 2026-07-06; latest push on 2026-10-18 | MIT | unit tests | `tests/` |
| *Option*: simdjson (github.com/simdjson/simdjson) | 5.2.0 of 2026-11-15 | Apache-2.0 or MIT (`LICENSE` and `LICENSE-MIT` files) | fast reading of SingleStepTests, if measurement calls for it | `devtools/` |
| *Option*: SDL_shadercross (github.com/libsdl-org/SDL_shadercross) | latest push on 2026-09-03 | zlib | shaders for SDL_GPU, if that backend is chosen | build chain |
| *Option*: imgui-node-editor (github.com/thedmd/imgui-node-editor) | 0.9.4 of 2026-10-14 | MIT | possible node-based tool | `tools` |
| MCP SDK for Python, `mcp` (github.com/modelcontextprotocol/python-sdk) | 2.3.0 of 2026-10-02 | MIT | `emucpc-mcp`, a separate program, outside the CMake build | `apps/emucpc-mcp` |
| Our own code | — | GPL-3.0-or-later | PNG, SHA-256, PCG32, sockets, block serialisation, command queues | — |

Compared and not chosen: Catch2 3.16.1 (BSL-1.0) and GoogleTest 1.18.0
(BSD-3-Clause), both compatible (§ 5).

Permanent check: `ci/check_third_party.sh`, in the local CI and on GitHub.
Each folder of `third_party/` has its licence file, its SPDX identifier in
an allow-list (MIT, Zlib, BSL-1.0, BSD-2-Clause, BSD-3-Clause, ISC,
Apache-2.0, and the licences compatible with GPL-3.0-or-later) and its line
in `third_party/VERSIONS.md`: origin, commit, SHA-256 of the copied
content, licence, local modifications listed one by one; this is the method
I applied to CPCEC in my earlier CPCEC-based EmuCPC and chose for RASM
*(decision, MaaaX, 2026-11-18)*. The checksum of the SDL3 archive is pinned
in `ci/deps.sh`. A copy without a line, or whose checksum no longer matches
without a listed modification, makes the commit fail. Published binaries
(releases on GitHub) embed the list of third-party licences, drawn from
`VERSIONS.md`.

### 9.3 What may enter the repository

- **Compendium** (CC BY-NC-ND 4.0): I implement the behaviours it describes
  and cite chapter and page in the code and the tests; the credit asked for
  on p. 13 goes into `CREDITS.md`, the "About" window and the sources
  concerned (text in § 10 point 9). **No derived document**: no digest (my
  own reading digest stays private), no rule-by-rule paraphrase, none of its
  timing diagrams or tables copied. The public inventory (§ 5.2) contains
  only references and the description of our own tests; the expected values
  (durations, positions, pixels) are facts there, written with their page.
  The PDF itself is not in the repository: a link.
- **Amstrad documents** (Arnold V specification 1.4 and 1.5, service
  manuals of the 6128 and of the Plus machines, pinouts): Amstrad's rights,
  today held by a rights holder yet to be established; no redistribution
  permission verified. I **cite** them (issue and section, page of the PDF,
  reference designator of a component) and implement the facts they give
  (addresses, bits, cycles, component values); I copy into the repository
  neither their text, nor their tables, nor their schematics, nor the files
  themselves, unless a written permission is verified. Same rule for [XHW],
  [DIF] and the ACID reverse engineering (authors and licences not
  established): cited, not copied.
- **Code, HDL and schematics under GPL** (CPCEC, MiSTer, AMSGateArray,
  Caprice32, Arnold, Xcpc, MAME, the AY schematic by lvd): read to
  understand, then **rewritten** in our structure, with our names; no code,
  comment or constant table copied (CPCEC's durations per instruction, for
  example, are produced by our phase model anyway). A comment may say "end
  of HSYNC_O, behaviour found in MiSTer `rtl/GA40010/syncgen_sync.v`".
  The public code and tests cite only public sources (Compendium page,
  section of Arnold V, file of an open project, dated measurement), never
  my private notes.
- **Code under a permissive licence** (CPCCore, CLK, chips, RASM, MAME in
  BSD-3): adaptable while keeping the notice; I still prefer to rewrite.
- **Private working notes**: my reading notes on other emulators and
  documents, my hardware notes, the raw measurements of my machines, the
  plan of my earlier CPCEC-based EmuCPC and the project's working context
  files stay out of the public repository (§ 9.5). The 6128 Plus
  measurements enter as expected values in the tests, with their date, if
  I choose to.

### 9.4 ROMs and test data

| Data | Licence or right | In the public repository? |
|---|---|---|
| Amstrad ROMs (464, 664, 6128, AMSDOS, system cartridge of the Plus) | Amstrad's 1999 redistribution permission (Cliff Lawson), with conditions: notices intact, no sale, separate agreement of Locomotive Software for its parts; rights since passed to Sky according to secondary sources; read in quotations, not verified | **No.** Path given by the user, or retrieval by `ci/fetch-roms.sh` with pinned checksums; to be reopened only on a verified written permission |
| Contents of the French system cartridge read through the M4 (§ 5.7) | Amstrad | No: local reference, only its SHA-256 is published |
| ParaDOS and other expansion ROMs | not established | No |
| Our sources and test cartridges (`banks`, `dump`, `border_out`, `playcity_read` as `.asm` and `.cpr`, synthetic programs of the speed bench, identification program, test patterns, conformance cases) | ours | **Yes**, sources included, after checking that none embeds an Amstrad ROM: it is the public parity standard |
| Test cartridges from another project of mine | my work for another project | **No**: it is a different project *(decision, MaaaX, 2026-11-20)*; local tests only, ctest label `local` |
| z80test | MIT | Yes (sources and notice), or retrieval |
| SingleStepTests | MIT | No: 1.6 GB; retrieval by script, pinned checksums |
| CPCCore binaries (`res/z80`, `res/plus`), acid tests of the Arnold emulator (Caprice32 embeds them) | CPCCore's MIT licence does not cover these files; provenance not verified [CPCCore `UnitTests/res/`], [SRC] | No: retrieval outside the repository |
| Shaker (`shaker27.dsk`, CSL), Shakerland photos | Longshot's rights, licence not recorded | No: retrieval; photos never copied, compared by eye |
| Commercial or third-party games and demos (Still Rising, KLAX, Batman Forever…) | proprietary | No: local tests only |
| Oscilloscope and Hantek captures, rebuilt RGB images | mine | Derived values in the tests, at my choice |

Consequence for the public CI: it runs **without any ROM or data from my
other project** (Z80, phase models, synthetic programs, our Plus
cartridges, which start on their own, Arnold V conformance tests); any test
that needs a ROM, retrieved data, a test cartridge from my other project or
the local archive carries the `local` label and is skipped cleanly when the
data is missing.

### 9.5 Repository

**Public repository `MaaaX-EPOCH84/emucpc`**, with a fresh history that
starts at milestone M0, with `LICENSE`, `CREDITS.md` and
`third_party/VERSIONS.md` from the first commit; commits under the
`MaaaX-EPOCH84` identity; created on GitHub on 2026-11-25.
The archive of the work on CPCEC is **local only**: tag
`archive/cpcec-2026-11-20`, branch `archive/cpcec`, a complete Git bundle
kept offline *(decision, MaaaX, 2026-11-20)*; nothing of its history enters
the public repository. Local layout: the CPCEC-based work moved to a
separate local folder, and the new repository, at the original location,
holds only publishable documents, the private working notes being excluded
from Git. Name: `emucpc` (no emulator of that name found in a search on
2026-11-14).

---

## 10. Decisions

**Decided** (the other settled decisions are in § 0):

0. **Licence and repository**: GPL-3.0-or-later for the whole repository
   (§ 9.1); public project, repository `MaaaX-EPOCH84/emucpc` with a fresh
   history, commits under the `MaaaX-EPOCH84` identity (§ 9.5); archive of
   the work on CPCEC kept locally only; ROMs and test binaries outside the
   repository (§ 9.4). Test cartridges from another project of mine: **not
   published**, local tests only, because it is a different project; the
   public tests rely on cartridges written for EmuCPC
   *(decision, MaaaX, 2026-11-20)*.
1. **Language, build, interface**: C++20 (§ 0.1); CMake and the local
   chain (gcc under Linux, MinGW-w64 tried under Wine, `ci/run.sh`,
   `pre-commit` hook that requires a green CI, GitHub Actions for macOS)
   (§ 2.1); Dear ImGui, `docking` branch, on SDL3 (§ 6.1); human and agent
   mixed mode (§ 6.5) *(decision, MaaaX, 2026-11-20)*. Three independent
   interface settings, mode (user or developer), look (enhanced or simple,
   light, dark or colour theme) and CPC screen (tube or sharp), with a
   visual design milestone (§ 6.2, MV) *(decision, MaaaX, 2026-11-28)*,
   replacing the two faces, player mode and developer mode, of 2026-11-20.

Technical choices decided (answers to Q1, Q29 and Q27):

14. **Renderer**: OpenGL 3.3 core (`imgui_impl_opengl3`), GLSL shaders;
    SDL_GPU as a fallback behind the `Presenter` interface, if macOS drops
    OpenGL (§ 6.1) *(decision, MaaaX, 2026-11-20)*.
15. **Test framework and JSON**: doctest for unit tests, benches as
    programs declared to ctest with labels; nlohmann/json outside the core;
    simdjson only if the measurement of SingleStepTests calls for it (§ 5)
    *(decision, MaaaX, 2026-11-20)*.
16. **`emucpc-mcp`**: in Python, on the official MCP SDK (MIT); C++
    fallback on nlohmann/json, checked by the official conformance suite
    (§ 6.5) *(decision, MaaaX, 2026-11-20)*.

**Also decided**, after I read the whole document: points 2 to 13
*(decision, MaaaX, 2026-11-21)*.

2. **Timing model and order of authority**: reference 40010 at tick level
   after the HDL, fast model by µs and segments, equivalence by
   differential; order of authority per chip of § 3.12 (measurement on the
   machine, then published measurements, then HDL or schematics derived
   from the silicon, then specification, then emulators), with for each
   chip its reference: AY after lvd, CRTC after the Compendium and the
   Shaker photos, ASIC after Arnold V and my 6128 Plus. The 1/16 µs step
   also holds for the Plus, despite its 40 MHz master clock (§ 3.1)
   *(decision, MaaaX, 2026-11-21)*.
3. **Threshold of the speed bench** at milestone M2: ≥ 800 M ticks/s
   without drawing, ≥ ×30 while drawing everything, on my workstation
   *(decision, MaaaX, 2026-11-21)*.
4. **CMake targets** (§ 2.1): one static library per folder of `libs/`,
   `emucpc::…` namespaces; core without I/O, clock, thread or exception,
   checked through its links, includes and symbols; compensations for
   memory safety (§ 0.1); small dependencies copied into `third_party/` at
   a recorded commit, SDL3 built from its pinned archive; `wire` apart from
   the core; `emucpc-mcp` outside the build
   *(decision, MaaaX, 2026-11-21)*.
5. **Trace timestamps at the tick of the access**, columns `k` and `px`
   (the archive timestamped at the end of the instruction); the readers of
   the old format (test tools in another project of mine) warned before the
   first trace in this format (§ 3.9) *(decision, MaaaX, 2026-11-21)*.
6. **Snapshots**: SNA v3 + `EMUC` block, written by the versioned block
   writer (§ 4.2) *(decision, MaaaX, 2026-11-21)*.
7. **`Quirks`**, defaults established against Arnold V, [XHW] and the
   measurements (table of § 3.7): PRI on **8 bits** ([XHW], CPCEC's 9 bits
   as an option), PRI interrupt at the start of HSYNC pending the
   measurement, unlock as in the Compendium (`CD` then a byte of any
   value), SAR without stop and Z80 wait on the PPI as in Arnold V, palette
   in two steps produced by the model (no setting), IM 2 bus value FFh on
   the CPC (an emulation choice: the Compendium says it is undetermined
   [Compendium p. 285], Q31) and 00h on the locked Plus, IVR vectors as in
   Arnold V 1.4 with the two defects of the PRI vector, sprite bytes +4 to
   +7 mirrored ([XHW], measured, against the specification), R52 at the
   2nd HSYNC *(decision, MaaaX, 2026-11-21)*.
8. **CRTC 3 and 4**: one implementation, R4 compared for equality
   [Compendium p. 103], plus a trait specific to type 3 for the overflow of
   C4 on an I/O with ROM selection [Compendium p. 103] (Q5); `crtc 4` =
   "cost-down" 6128; `crtc 3` implies the Plus
   *(decision, MaaaX, 2026-11-21)*.
9. **Credit of the Compendium**: the credit asked for on p. 13 from
   publication on (`CREDITS.md`, sources, "About"), and its text (Q13).
   Amstrad documents are cited, not redistributed (§ 9.3)
   *(decision, MaaaX, 2026-11-21)*.
10. **Assembler**: subset of the RASM syntax, differential against `rasm`,
    standalone binaries *(decision, MaaaX, 2026-11-21)*.
11. **Tools and mixed mode**: registry at compile time, no dynamic
    plug-ins; order: debugger and inspector, hex editor (on
    `imgui_memory_editor`, almost free), media manager, profiler (graphs by
    ImPlot), code editor (existing widget: Z80 highlighting from M10,
    assembly with M11), agent panel, graphics editor, tracker (§ 6.4).
    Mixed mode (§ 6.5): local listening with a token, "ask" level by
    default, human takes priority over run control, log replayable through
    `at <tick>`; MCP adapter as a separate program
    *(decision, MaaaX, 2026-11-21)*.
12. **Sound**: output stage of § 3.8 (4 % crosstalk off by default,
    compression and load off until the staircase test pattern); **HFE**
    postponed; expansions after M12 *(decision, MaaaX, 2026-11-21)*.
13. **Order of milestones** M0 (CMake skeleton, Z80 and SingleStepTests)
    to M13 (M14, sound expansions, added on 2026-11-25), with MB (bench, as soon as the M4 is here) and MV (visual
    design) alongside, and M10b (mixed mode and MCP) after the socket and
    the developer mode (§ 8) *(decision, MaaaX, 2026-11-21)*.
17. **Languages** (F19): interface in English, French, Spanish, German
    and Italian; user documentation in English with translations into the
    same languages, made by the work that touches each document; code,
    comments and developer documentation, this document included, in
    English only *(decision, MaaaX, 2026-11-28)*.

---

## Appendix A. Requirements R1-R32 and S1-S13

Requirements drawn from the public standards, test suites and protocols
that EmuCPC must serve. The R requirements cover the core, scripting and
test benches; S1-S13 are the requirements of the socket protocol (R26).
Each line gives the public source it derives from; "own design" marks a
requirement I added, with the source it is set against.

**Z80 core**

- **R1** SSM detection inside the Z80 decoder: an `ED LL` with a neutral
  second byte (the standard's list, C0-FF included) immediately followed by
  an `ED HH` of the same kind emits the code HH·256 + LL and clears the
  pending half; any other opcode clears it too; no cost when SSM is off and
  no effect on emulated timing [SSM]; also implemented by [CLK
  `Machines/AmstradCPC/AmstradCPC.cpp`] and [Sugarbox
  `Sugarbox/SugarboxApp.cpp`]. Matching rules settled in point P9: no
  overlap between codes, `ED 77` refused, an interrupt between the two
  halves cancels the code by default *(decision, MaaaX, 2026-11-27)*.
- **R2** The Z80 core is separable from the machine: it can run alone on a
  flat memory with simulated ports [SSTS], [z80test].
- **R3** Internal registers exposed and loadable: `WZ` (MEMPTR), `Q`, `P`,
  "EI just executed", `IFF1`, `IFF2`, `IM`, 8-bit `R`, HALT state [SSTS]
  (fields of `initial` and `final`), [z80test] (`z80memptr`, `z80ccf`).
- **R4** Selectable `SCF`/`CCF` variant (Zilog, NEC, ST), Zilog by default;
  the variant of each of my real machines to be identified [z80test].
- **R5** Optional bus pins cycle by cycle (address, data, RD, WR, MREQ,
  IORQ), to compare with SingleStepTests and to drive the gate array's
  wait logic [SSTS] (`cycles` field).

**Video, beam, captures**

- **R6** CRTC choice `0`, `1A`, `1B`, `2`, `3`, `4`; **switch while
  running** without reset (Shaker module B-1); error if the type is not
  emulated [CSL] (`crtc_select`), [Shaker].
- **R7** Gate array variants `40007`, `40008`, `40010`, at least named, and
  cleanly refused if not emulated [CSL] (`gate_array`).
- **R8** The CRTC's VSYNC as seen by the PPI (port B bit 0), observable to
  the µs: `wait_vsyncoffon`, `screenshot vsync`, `snapshot vsync` [CSL].
- **R9** Screenshot at any instant (the monitor image at that instant);
  default name `EMUCPC_<crtc>_<HHLL>.<ext>` for SSM captures;
  `screenshot_name` kept for the next capture and for code `#FFFE`; a
  written policy for name collisions [SSM], [CSL].
- **R10** `getScreen` capture: PNG cropped to the visible area,
  deinterlaced, in base64 [ACE-DL API].

**Time and synchronisation**

- **R11** Advance by emulated µs (`wait`), stopping at the first
  instruction boundary that reaches the target, not rounded to a frame;
  the overshoot is recorded [CSL].
- **R12** Stop conditions: SSM code (any or a given one), VSYNC, drive
  motor cycles (port `FA7E`), port or memory write, PC; all **with a
  timeout** and a status of their own (the standard has no timeout:
  [deduced] from its unbounded waits) [CSL], [SSM].
- **R13** A queue of events timestamped to the µs (keys, media, resets), so
  that everything a script or a client does lands at a defined, replayable
  instant [CSL] [deduced].

**Keyboard**

- **R14** Injection into the keyboard matrix (10 rows) at emulated
  instants: press, duration, interval, interval after CR; CSL defaults
  (19 968 µs) [CSL] (`key_delay`).
- **R15** Text translated to keys according to the **layout of the loaded
  firmware** (English, French, Spanish), with SHIFT and CTRL; unknown
  character ignored but reported; simultaneous keys `{…}`; `\(KOF)` [CSL]
  (`key_output`).
- **R16** `keyboard_write`: the raw matrix is set and held until the next
  one (persistence to be confirmed) [CSL].
- **R17** Recording of the user's actions as CSL (a lead given by the
  standard) and as a batch script [CSL].

**Media, configuration, snapshots**

- **R18** Discs in A and B, drive A by default; tapes (`.cdt`, `.csw`,
  `.wav`) with play, stop and rewind; directory prefixes; case-insensitive
  lookup; name aliases (the `shaker26.dsk` case); an error stops the script
  [CSL], [Shaker].
- **R19** ROMs: lower, upper 0-255, cartridge, Multiface 2; named memory
  expansions (128K, 256K, Silicon Disc, 4 MB, dk'tronics 512K) [CSL]
  (`rom_config`, `memory_exp`).
- **R20** Models 464, 664, 6128, 464 Plus, 6128 Plus, GX4000; `crtc 3`
  implies the Plus (§ 10 point 8) [CSL] (`cpc_model`), [Shaker].
- **R21** `reset soft` and `reset hard` at any time, with written
  semantics [CSL], [ACE-DL API].
- **R22** SNA snapshots v1, v2 and **v3**, read and write, version chosen;
  v3 extensions (ROMs, discs, tapes) with errors reported to the script;
  triggered by code `#FFFF` [CSL], [SSM].

**Script, CSL, log**

- **R23** Complete CSL v1.5 reader, translated to the command core;
  `csl_load` (chaining, optional `.CSL`, path relative to the script); ASCII
  and typographic quotes; `;` starts a comment [CSL], [Shaker].
- **R24** CSL error report: script, line, instruction, reason, script
  version, supported version; a line-by-line log (line, +µs, instruction)
  besides the manifest [CSL].
- **R25** Our batch language gets the same primitives (reset, µs, keys,
  conditions, SSM), so that a CSL script and a batch script have the same
  power [CSL] [deduced].

**Socket and debugging**

- **R26** Requirements S1 to S13 below [ACE-DL API].
- **R27** Breakpoints on execution, memory and I/O with masks, conditions
  and counters (`watcher`); specialised breakpoints on the FDC (17 events),
  VBL, HBL, INT, WinAPE and Maxam opcodes; step, step over, step out
  [ACE-DL API].
- **R28** Sikoview codes `#FFFD` and `#FFFC` tied to the start and the stop
  of a trace [SSM].

**Test tooling**

- **R29** Shaker bench: the 25 CSL scripts, SSM captures, byte comparison
  with the previous run, contact sheet for visual comparison with the
  photos [Shaker], [CSL], [SSM].
- **R30** z80test bench: text printed through the firmware's `TXT OUTPUT`
  (`&BB5A`) captured into a log, or a harness of our own assembled by rasm
  [z80test]. (Point P8 runs instead the official 1.2a binaries on a minimal
  Spectrum bus of our own.)
- **R31** SingleStepTests bench: harness outside the CPC, streaming reader,
  a subset in the local CI, data outside Git [SSTS].
- **R32** The source of every reference recorded; the Compendium cited
  with its link, as Shakerland asks [Shaker], [Compendium p. 13].

**Socket protocol**

- **S1** Compatibility: every ACE-DL command, same names, same fields, same
  replies, case-insensitive keys, `{"error":"unknown command"}`; the exact
  framing must be established before writing a line; an "ACE" mode
  reproduces it [ACE-DL API].
- **S2** Native framing: one JSON object per line (UTF-8, `\n`) in both
  directions; optional `id` field echoed back; events carry `event`
  instead of `id`; a request without `id` gets the ACE form (own design,
  set against [ACE-DL API], which leaves the framing unstated).
- **S3** Listening: `127.0.0.1` only by default; configurable port (6128
  by default for the ACE-DL extension, a port AMSpiriT already uses);
  enabled by an option, in the window as in batch [ACE-DL API].
- **S4** A single command core: every batch command is available
  (`{"cmd":"script","line":"trace write c000-ffff to t.txt"}`), as are CSL
  instructions (`{"cmd":"csl","line":…}` or a file); the ACE commands are
  facades over it; the same table feeds the help [ACE-DL API], [CSL].
- **S5** Time: `run` with units (frames, µs, lines, instructions) and
  conditions (`until`: write, port, PC, SSM, VSYNC, motor) with a timeout;
  immediate reply, end signalled by `stopped` [ACE-DL API] (`continue` and
  `stopped`).
- **S6** Events: `stopped` {reason: `breakpoint`, `step`, `halt`, `until`,
  `ssm`, `timeout`, `error`; breakpoint id; PC; timestamped beam},
  `mediaChanged`, `ssm` {code, beam, file produced}, and, on subscription,
  `frame` and streamed trace lines [ACE-DL API].
- **S7** Timestamps: every reply carries the emulated instant (frame, µs,
  line, µs within the line, CRTC counters), so a client always knows
  "when" it reads (own design, set against [ACE-DL API] `getStatus`).
- **S8** Determinism: commands apply between two instructions, at a
  recorded emulated instant; the whole session is logged as a replayable
  batch script that gives back the same bytes (own design).
- **S9** Bulky data: memory, captures and traces in base64 in the reply,
  or written to the output folder with path and checksum in the reply, at
  the client's choice [ACE-DL API] (`getScreen` in base64).
- **S10** Breakpoints: those of ACE-DL (execution, memory, I/O, masks,
  `watcher` with counter, conditions) plus the specialised ones (FDC, VBL,
  HBL, INT, WinAPE and Maxam opcodes); **stable** identifiers in native
  mode, unlike ACE-DL, whose identifiers change after a removal
  [ACE-DL API].
- **S11** State: `getStatus` in ACE form, `state` in ours, both drawn from
  the same read of the machine [ACE-DL API].
- **S12** One controlling connection, others read-only (assumed useful for
  a debugging window next to an agent); `continue` on disconnection, as in
  ACE-DL [ACE-DL API].
- **S13** Capabilities: a `hello` command returns version, model, CRTC,
  and the available commands and events (own design).
