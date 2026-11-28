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

# Reference sources

The emulators, documents and test suites EmuCPC is read against or checked
against. Survey of 2026-11-18, completed on 2026-11-20. The open-source
emulators were read from shallow clones at the commits below; none of them
was built or run for this survey, and neither their Plus support nor their
accuracy is assessed here. Licences were read on GitHub or in the
repositories.

## Open-source emulators and hardware descriptions

| Project | Repository | Commit (date) | Licence | Notes |
|---|---|---|---|---|
| CPCCore, the core of Sugarbox (Lone) | github.com/Tom1975/CPCCore | `44972bf733` (2026-10-22) | MIT | Unit tests (Google Test, 349 MB of data), among them tests written section by section from *The Amstrad CPC CRTC Compendium* v1.11 (`UnitTests/COMPENDIUM_TESTS.md`; tests named `DISABLED_` are those still failing); ASIC, cartridges, five CRTC configurations |
| Sugarbox V2 (user interface) | github.com/Tom1975/SugarboxV2 | `4fdb5b7100` (2026-09-18) | MIT | User interface around CPCCore; a DAP debugger for VS Code according to its release notes (not checked) |
| Caprice32 | github.com/ColinPitrat/caprice32 | `a0d78f0f7c` (2026-10-29) | GPL-2.0 | |
| Arnold (Kevin Thacker) | github.com/burzumishi/arnold | `b1b917c0bc` (2014-10-07) | GPL-2.0 | Unofficial mirror, frozen in 2014; its author also wrote many of the documents on the Plus |
| chips (Andre Weissflog) | github.com/floooh/chips | `7ef8776f63` (2026-11-08) | Zlib | Chips as C headers, stepped pin by pin, cycle by cycle: `z80.h`, `mc6845.h`, `am40010.h` (gate array), `ay38910.h`, `i8255.h`, `upd765.h`, system `systems/cpc.h` |
| Xcpc | github.com/ponceto/xcpc-emulator | `ded006a69a` (2026-10-09) | GPL-2.0 | Mirror |
| MAME, CPC part | github.com/mamedev/mame | `cfe5c78bcb` (2026-11-18) | BSD-3-Clause or GPL-2.0, depending on the file | Read in part: `src/mame/amstrad/`, `src/devices/bus/cpc/`, MC6845, AY-3-8910, 8255, µPD765, Z80 |
| Clock Signal (Thomas Harte) | github.com/TomHarte/CLK | `85283342eb` (2026-11-17) | MIT | Read in part: `Machines/AmstradCPC/`, 6845, AY38910, 8255, 8272, Z80; no Plus seen in these files |
| Amstrad core for MiSTer (FPGA) | github.com/MiSTer-devel/Amstrad_MiSTer | `6c2c39b660` (2026-06-03) | none declared on GitHub | Hardware described in HDL; started from CoreAmstrad (Renaud Hélias), rewritten since |
| AMSGateArray | github.com/codedchip/AMSGateArray | `4fb8c86164` (2022-03-06) | GPL-3.0 | Verilog for a CPLD replacing the 40007 and 40010 gate arrays: a hardware description, not an emulation |
| CPCEC (César Nicolás-González) | http://cngsoft.no-ip.org/cpcec.htm | version 20261030 (2026-10-30) | GPL-3.0 | My earlier EmuCPC was built on it (archived, not published) |

## Closed emulators, used as judges only

| Emulator | What I have of it |
|---|---|
| WinAPE 2.0b2 (Richard Wilson) | Runs under Wine; the reference of the CPC scene |
| ACE-DL (Roudoudou, from OffseT's ACE) | Windows package of 2026-11-12; can be driven through a JSON socket (remote-control API documentation `WEBAPI.md`) |
| Retro Virtual Machine, CPCE | Nothing gathered |

## Documents

Addresses checked on 2026-11-28 by opening each page or file. The cpctech
site of Kevin Thacker no longer answers (its host serves a certificate for
another name), so its pages are cited through their Internet Archive
snapshots, each found identical to the copy I read. The main CPCWiki
site sits behind a browser check; the same wiki answers on
`oldwiki.cpcwiki.eu`.

| Document | Address |
|---|---|
| *The Amstrad CPC CRTC Compendium* v1.11, Longshot (Logon System), 295 pages, CC BY-NC-ND 4.0: the five CRTC types, the gate array, the wait states of the Z80, measured on real machines. No version 1.12 found | English: http://logon.system.free.fr/down/ACCC1.11-EN.pdf · French: http://logon.system.free.fr/down/ACCC1.11-FR.pdf (the same files on https://shaker.logonsystem.eu/) |
| "Arnold V" specification of the Plus ASIC (Amstrad), issue 1.4, March 1990, HTML by Kevin Thacker | https://web.archive.org/web/20231129175111/http://cpctech.cpcwiki.de/docs/arn5new.html |
| Same, issue 1.5, 10 April 1990 | https://web.archive.org/web/20221206073427/http://cpctech.cpcwiki.de/docs/arnold5a.html |
| "Extra CPC Plus Hardware Information" (cpctech): links LK1 to LK6, signals of the ACID, behaviours found on a real 6128 Plus | https://web.archive.org/web/20260519065604/http://cpctech.cpcwiki.de/docs/cpcplus.html |
| "CPC+ Differences" (cpctech) | https://web.archive.org/web/20260519072336/http://cpctech.cpcwiki.de/docs/cpcpdiff.html |
| Service manual 464 Plus, 6128 Plus, GX4000, MM12, CM14 (Amstrad), with schematics | https://oldwiki.cpcwiki.eu/manuals/Service%20Manual%20Amstrad%20Plus.zip (listed on https://oldwiki.cpcwiki.eu/index.php/Service_Manuals) |
| Service manual CPC 6128, CTM644, GT65 (Amstrad), with schematics | https://oldwiki.cpcwiki.eu/manuals/service.manual.cpc6128.ctm644.gt65.zip |
| Amstrad Cartridge Identification Device (ACID, 40908), reverse-engineered by nocash (Martin Korth), February 2010: a 17-bit shift register clocked by CLK4 | https://oldwiki.cpcwiki.eu/index.php/Amstrad_Cartridge_Identification_Device |
| Verilog implementation of the ACID (Octoate, Nilquader) | https://oldwiki.cpcwiki.eu/index.php/Verilog_implementation_of_the_ACID_chip |
| NoACID schematic (a JK flip-flop on CCLR → SIN, Nilquader) | https://oldwiki.cpcwiki.eu/imgs/f/f9/NoAcid_sch.png |
| Cartridge slot pinout (CPC Plus and GX4000) | https://oldwiki.cpcwiki.eu/index.php/Connector:Cartridge_Slot_(CPC_Plus_only) |
| Expansion port pinout | https://oldwiki.cpcwiki.eu/index.php/Connector:Expansion_port · cpctech "External Connectors of the CPC and CPC+": https://web.archive.org/web/20260721062936/http://cpctech.cpcwiki.de/docs/connect.html |
| AY-3-8910 reverse-engineered at transistor level, with a Verilog model (lvd), GPL-3.0 | https://github.com/lvd2/ay-3-8910_reverse_engineered |

## Test suites and standards

| Suite or standard | Contents | Source |
|---|---|---|
| SHAKER 2.7, CSL v1.5, SSM v1.2 (Longshot) | **SHAKER 2.7** (`shaker27.dsk`), the CRTC test suite, with about 1 500 photos of real machines on its portal for the five CRTCs; **CSL** v1.5 (*CPC Script Language*, 6 pages: driving an emulator by script — reset, CRTC, gate array, model, ROMs, discs, tapes, snapshots, keys, waits in emulated µs, on the frame sync or on an SSM code, screenshots); **SSM** v1.2 (2 pages: the program asks for a screenshot with the sequence `ED ll ED hh`); `Shaker_CSL.zip`, 25 CSL scripts (modules per CRTC); `shaker_addon.dsk` (pixel-accurate fine scrolling on every CRTC) | https://shaker.logonsystem.eu/ (SHAKER: `Shaker_CSL/shaker27.dsk`; standards: https://shaker.logonsystem.eu/ssmcsl). On 2026-11-28 the CSL standard served there is v1.6 (November 2026), which adds a `joystick` command; v1.5 is the version read for EmuCPC |
| z80test (Patrik Rak) | Instructions, undocumented flags, MEMPTR; ported to the CPC according to CPCWiki | github.com/raxoft/z80test, `c490c0c`; release 1.2a in `third_party/z80test/` |
| SingleStepTests z80 | Z80 tests instruction by instruction in JSON (state before and after, bus activity at every cycle), 1 604 files, 1.6 GB on disk, MIT | github.com/SingleStepTests/z80, `ebe1875` |
| Emulator evaluation tools (CPCWiki) | Tests and reference programs by subject (Z80, Plus, colours, graphics, sound, disc, protections), and ways of detecting an emulator | https://oldwiki.cpcwiki.eu/index.php/Emulator_evaluation_tools |

Located but not gathered:

- **Kevin Thacker's tests** ("acid tests": CPC, Plus, FDC, drive): on
  2026-11-18 `cpctech.org.uk` redirected to `cpctech.cpcwiki.de`, whose TLS
  certificate did not match its name, and the HTTP address answered 404.
  Files with the same names (`asictest.bin`, `dmatest.bin`,
  `dmatiming.bin`, `asicraster.bin`…) are in CPCCore's
  `UnitTests/res/plus/`; their origin is not checked.
- **Richard Wilson's Plus test suite** (WinAPE): instructions and
  interrupts, CPC and Plus; on winape.net and cpc-power.com.
- **AMSpiriT** (amspirit.fr): the first emulator to implement CSL and SSM,
  according to Shakerland; Sugarbox implements them too.

## Still to gather

- ACE-DL's `docs/breakpointCondition.md` (syntax of breakpoint conditions),
  cited by `WEBAPI.md`.
- Data sheets of the chips (Z80, HD6845S, UM6845R, MC6845, AY-3-8912, 8255,
  µPD765); schematics of the 464 board (those of the 6128 and of the Plus are
  in the service manuals above).
- Kevin Thacker's pages (cpctech), Grimware.
