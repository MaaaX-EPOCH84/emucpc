// ================================================================
//     ______                 __________  ______
//    / ____/___ ___  __  __/ ____/ __ \/ ____/
//   / __/ / __ `__ \/ / / / /   / /_/ / /
//  / /___/ / / / / / /_/ / /___/ ____/ /___
// /_____/_/ /_/ /_/\__,_/\____/_/    \____/
//
// EmuCPC — Amstrad CPC, CPC Plus and GX4000, down to the 1/16 µs
// ================================================================
// Author: Maxime MARCONATO (MaaaX^^, aka EPOCH84)
// ================================================================
// License: GNU General Public License v3.0 or later — see LICENSE.
// SPDX-License-Identifier: GPL-3.0-or-later
// ================================================================

// The behaviour of the CRTCs and of the gate array relies on The Amstrad CPC
// CRTC Compendium by Longshot (Logon System), licensed under CC BY-NC-ND 4.0.
//
// Reference model of the CRTC, at the tick (1/16 µs), at the level of its
// pins: one call to step() per tick of the 16 MHz clock, like the reference
// gate array (ga/reference.hpp). For now it is a type 1 (UMC UM6845R) with
// its standard counting; the other types and the rest of the Compendium
// come at step E9. Page numbers are those of the French edition of the
// Compendium (v1.11); the English edition is at most one page away.
//
// Wiring on the CPC (schematic of the CPC 6128 service manual): CLK is CCLK
// from the gate array; E is NAND(/IORD, /IOWR), high for the whole of an
// I/O cycle, read or write; /CS is A14, RS is A8, R/W is A9. The CRTC sees
// neither RD nor WR, so a read instruction with A9 low writes to it
// (Compendium p. 25).
//
// Bus: the address and data registers are transparent while E is high with
// /CS low and R/W low (RS low: the address register, RS high: the selected
// register). Counting: the counters read the registers on the rising edge
// of CCLK and act on its falling edge, when the outputs change. A write is
// therefore taken in the µs that follows if E rose before the rising edge
// of CCLK, otherwise one µs later. With the phases of the 40010 (CCLK high
// from k14 to k2) this gives back the µs of the Compendium (p. 26): the
// 3rd µs of OUT (C),r and OUT (n),A, the 5th of OUTI. Deduced, not
// measured; checked against the Compendium once the CRTC sits on a board.
//
// One tick: the bus is applied from the inputs of the tick, then a rising
// edge of CCLK (low on the previous tick, high on this one) takes the
// registers, a falling edge (high, then low) advances the counters and sets
// the outputs, which are those of the end of the tick.
#pragma once

#include <array>
#include <cstdint>

namespace emucpc::chips::crtc {

// Pins read by the CRTC during one tick, as levels (true = high; "_n" pins
// are active low). Idle bus by default.
struct Inputs {
    bool reset_n = true;
    bool cclk = false;
    bool e = false;      // NAND(/IORD, /IOWR)
    bool cs_n = true;    // A14
    bool rs = false;     // A8
    bool r_w = true;     // A9: high = read
    std::uint8_t d = 0xFF;

    friend constexpr bool operator==(const Inputs&, const Inputs&) = default;
};

// Levels of the output pins at the end of a tick.
struct Outputs {
    std::uint16_t ma = 0;  // MA0-MA13
    std::uint8_t ra = 0;   // RA0-RA4
    bool hsync = false;
    bool vsync = false;
    bool dispen = false;
    bool cursor = false;  // not modelled yet: always low

    friend constexpr bool operator==(const Outputs&, const Outputs&) = default;
};

// Number of registers R0-R17; the address register selects among 32, and a
// write to R16-R31 does nothing.
inline constexpr unsigned register_count = 18;

// Bits of each register kept by a type 1 (Compendium p. 22): R3 keeps its
// 8 bits but only the low 4 (HSYNC width) count, R8 its interlace bits.
inline constexpr std::array<std::uint8_t, register_count> register_masks{
    0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0x1F, 0x7F, 0x7F, 0x03, 0x1F, 0x7F, 0x1F, 0x3F, 0xFF, 0x3F, 0xFF, 0x00, 0x00};

class Reference {
public:
    // One tick: see the top of this file.
    Outputs step(const Inputs& in) noexcept;

    // Registers as written by the Z80, and as taken by the counters on the
    // last rising edge of CCLK.
    std::array<std::uint8_t, register_count> regs{};
    std::array<std::uint8_t, register_count> seen{};
    std::uint8_t address = 0;  // address register (5 bits)

    // Counters, named as in the Compendium: C0 character, C9 raster line in
    // the character row, C4 character row, C5 line of the vertical
    // adjustment, C3l µs of HSYNC, C3h line of VSYNC.
    std::uint8_t c0 = 0;
    std::uint8_t c9 = 0;
    std::uint8_t c4 = 0;
    std::uint8_t c5 = 0;
    std::uint8_t c3l = 0;
    std::uint8_t c3h = 0;
    bool adjust = false;  // vertical adjustment (R5 lines) in progress

    // Video pointer: VMA counts the characters, VMA' keeps the start of the
    // next character row (taken when C0 = R1 and C9 = R9).
    std::uint16_t vma = 0;
    std::uint16_t vma_row = 0;

    bool hsync = false;
    bool vsync = false;
    bool vsync_armed = true;    // C4 differed from R7 since the last VSYNC
    bool h_display = false;     // from C0 = 0 to C0 = R1
    bool border_r6 = false;     // C4 reached R6, until the next frame

    bool cclk = false;  // level of CCLK on the previous tick

    friend bool operator==(const Reference&, const Reference&) = default;

private:
    void write(bool rs, std::uint8_t value) noexcept;
    void character() noexcept;
    void end_of_line() noexcept;
    [[nodiscard]] Outputs outputs() const noexcept;
};

}  // namespace emucpc::chips::crtc
