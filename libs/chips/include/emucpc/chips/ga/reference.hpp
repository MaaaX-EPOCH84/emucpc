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
// Reference model of the 40010 gate array, at the tick (1/16 µs), at the
// level of its pins: one call to step() per tick of the 16 MHz clock.
//
// Its structure follows the decapped chip as drawn by Gerald
// ("40010-simplified_V03.pdf", in the AMSGateArray repository) and as
// written in HDL in the MiSTer Amstrad core (rtl/GA40010: ga40010.sv, the
// asynchronous syncgen.v and casgen.v, video.sv), which I read and rewrote
// here with names and a split of my own; nothing is transcribed. Where the
// HDL has an asynchronous flip-flop (ripple counters, latches clocked by a
// signal other than the 16 MHz clock), the model has one too: step() lets
// such events ripple until the levels are stable, as a simulator would.
// devtools/emucpc-ga-hdl compares it tick by tick with that HDL.
//
// Sequencer: an 8-bit Johnson counter S, 16 states per µs. Phase k0 is
// S = 00h, then k1 = 01h, k2 = 03h … k8 = FFh, k9 = FEh … k15 = 80h. At
// power-on S = 00h, so that the phase of tick t is t & 15.
//
// One tick: the inputs of the tick are applied, the levels settle, the
// outputs are read (end of the tick), then the clock edge that ends the tick
// updates the clocked registers from the levels of the tick.
#pragma once

#include <array>
#include <cstdint>

namespace emucpc::chips::ga {

// Pins read by the gate array during one tick, as levels (true = high;
// "_n" pins are active low). Idle bus by default.
struct Inputs {
    bool reset_n = true;
    bool a15 = false;
    bool a14 = false;
    std::uint8_t d = 0xFF;  // data bus: Z80 byte or RAM byte
    bool mreq_n = true;
    bool m1_n = true;
    bool rd_n = true;
    bool iorq_n = true;
    bool hsync = false;  // from the CRTC
    bool vsync = false;
    bool dispen = false;

    friend constexpr bool operator==(const Inputs&, const Inputs&) = default;
};

// Levels of the output pins at the end of a tick (true = high).
struct Outputs {
    std::uint8_t sequence = 0;  // S, the sequencer state during the tick
    bool cclk = false;          // CRTC clock (1 MHz)
    bool phi_n = false;         // Z80 clock, inverted
    bool ready = false;         // to the WAIT input of the Z80
    bool cas_n = true;
    bool ras_n = true;
    bool casad_n = true;  // CAS address multiplexer
    bool cpu_n = true;    // low: the Z80 address goes to the RAM
    bool mwe_n = true;    // RAM write enable
    bool e244_n = true;   // I/O buffer enable
    bool romen_n = true;
    bool ramrd_n = true;
    bool rom = false;  // the address falls in an enabled ROM
    std::uint8_t mode = 0;
    bool hsync_o = false;  // to the monitor
    bool vsync_o = false;
    bool int_n = true;  // to the Z80
    bool hcntlt28 = true;  // fewer than 28 lines since VSYNC: blanking
    bool red_oe_n = false;
    bool red = false;
    bool green_oe_n = false;
    bool green = false;
    bool blue_oe_n = false;
    bool blue = false;
    // Not pins, for tests and the comparison with the HDL: the ripple
    // counters of the sync generator at the end of the tick (lines since
    // VSYNC, lines of the interrupt, µs of HSYNC).
    std::uint8_t lines = 0;
    std::uint8_t ints = 0;
    std::uint8_t delay = 0;
    // Nor these: the state of the video block at the end of the tick.
    std::uint8_t mode_decoded = 0;  // bit 0 mode 0, bit 1 mode 1, bit 2 mode 2
    std::uint8_t video_byte = 0;
    bool dispen_latched = false;
    std::uint8_t shift_reg = 0;
    std::uint8_t colour = 0;

    friend constexpr bool operator==(const Outputs&, const Outputs&) = default;
};

// Level of one gun (0, 1 = half, 2 = full) from its two pins: the 50 %
// output floats when its enable is high.
[[nodiscard]] constexpr int gun_level(bool oe_n, bool full) noexcept {
    if (oe_n) {
        return 1;
    }
    return full ? 2 : 0;
}

// Levels of the asynchronous nets that clock or reset flip-flops: kept from
// one evaluation to the next to see their edges.
struct EdgeNets {
    bool hsync_n = true;
    bool cclk = true;
    bool phi_n = false;
    bool mreq_n = true;
    bool reset_n = true;
    bool m1_n_rise = false;
    std::uint8_t lines = 0;   // hcnt
    std::uint8_t ints = 0;    // intcnt
    std::uint8_t delay = 0;   // hdelay
    bool lines_clear0 = false;
    bool lines_clear1 = false;
    bool ints_clear0 = false;
    bool ints_clear1 = false;
    bool delay_clear0 = true;
    bool delay_clear1 = true;
    bool int_clear = false;
    bool mode_sync = true;
    bool video_latch = false;
    bool force_blank = true;

    friend constexpr bool operator==(const EdgeNets&, const EdgeNets&) = default;
};

class Reference {
public:
    // One tick: see the top of this file.
    Outputs step(const Inputs& in) noexcept;

    // Levels the sequencer alone sets for the tick about to be stepped, from
    // the state S held now; step() returns the same. The board reads them
    // before step() to drive what the gate array itself reads in that tick:
    // CCLK clocks the CRTC and selects the RAM address bit 0, CPU_N the RAM
    // address multiplexer, 244EN the buffer that puts the Z80 data bus on
    // the RAM data bus.
    [[nodiscard]] bool cclk_level() const noexcept;
    [[nodiscard]] bool cpu_n_level() const noexcept;
    [[nodiscard]] bool e244_n_level(bool iorq_n) const noexcept;

    // Pen to colour registers (hardware colour numbers, 5 bits), border,
    // selected pen, mode and ROM enables as written by the Z80.
    std::array<std::uint8_t, 16> ink{};
    std::uint8_t border = 0;
    std::uint8_t pen = 0;
    std::uint8_t mode = 0;
    bool lower_rom_off = false;
    bool upper_rom_off = false;

    // Sequencer and its decoded, clocked outputs.
    std::uint8_t s = 0;
    bool phi_n = false;
    bool ras_n = false;
    bool casad_n = false;
    bool ready = false;  // the READY latch (set k4-k6, held while CASAD is low)

    // CAS generation.
    bool m1_n_seen = false;  // M1 taken on the rising edge of PHI
    bool cpu_cas_enabled = false;  // low after an M1 until MREQ rises: no refresh CAS
    bool video_cas1 = false;
    bool video_cas2 = false;
    bool cpu_cas = false;  // the CAS latch of a Z80 cycle

    // Syncs and interrupts.
    std::uint8_t lines = 0;  // HSYNC counter since VSYNC (5 ripple bits)
    std::uint8_t ints = 0;   // HSYNC counter of the interrupt (6 ripple bits)
    std::uint8_t delay = 0;  // µs counter inside HSYNC (4 ripple bits)
    bool vsync_seen = false;    // VSYNC from the CRTC, taken on CCLK falling
    bool vsync_o_seen = false;  // VSYNC_O, taken on CCLK falling
    bool clear52 = false;       // latch: 52 lines counted, until HSYNC ends
    bool ack_clear = false;     // latch: interrupt acknowledged, until M1 ends
    bool int_n = true;

    // Video.
    bool dispen_latched = false;
    std::uint8_t video_byte = 0;
    bool mode0 = false;  // mode decoded at the end of HSYNC_O
    bool mode1 = false;
    bool mode2 = false;
    bool load = false;   // shift register loaded on this tick
    bool phi_seen = false;
    bool dispen_kept = false;
    bool pixel_clock = false;  // toggles each tick, resynchronised by load
    bool colour_keep = false;
    bool ink_select = false;
    bool border_select = false;
    bool shift = false;
    bool keep = false;
    std::uint8_t shift_reg = 0;
    std::uint8_t colour = 0;  // hardware colour of the current pixel
    bool red_oe_n = false;
    bool red = false;
    bool green_oe_n = false;
    bool green = false;
    bool blue_oe_n = false;
    bool blue = false;

    Inputs in{};
    EdgeNets edges{};

    friend bool operator==(const Reference&, const Reference&) = default;

private:
    struct Nets;
    [[nodiscard]] Nets nets() noexcept;
    void settle() noexcept;
    void clock_edge() noexcept;
    [[nodiscard]] Outputs outputs() noexcept;
};

}  // namespace emucpc::chips::ga
