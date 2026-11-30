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
// Reference 40010: see reference.hpp. The unit numbers of Gerald's schematic
// (u204, u708, u816…) are given where a net is named after one, so that the
// schematic can be followed.
#include <emucpc/chips/ga/reference.hpp>

namespace emucpc::chips::ga {

namespace {

constexpr bool bit(std::uint8_t value, unsigned n) noexcept { return ((unsigned{value} >> n) & 1U) != 0; }

constexpr std::uint8_t with_bit(std::uint8_t value, unsigned n, bool on) noexcept {
    const auto mask = static_cast<std::uint8_t>(1U << n);
    return on ? static_cast<std::uint8_t>(value | mask) : static_cast<std::uint8_t>(value & ~mask);
}

constexpr bool rose(bool was, bool now) noexcept { return !was && now; }
constexpr bool fell(bool was, bool now) noexcept { return was && !now; }

// One bit of a ripple counter: toggles on its clock edge, cleared while its
// clear is high (on the rise of the clear, and on a clock edge during it).
struct RippleBit {
    bool clocked;
    bool clear_rose;
    bool clear;
};

constexpr bool ripple(bool value, RippleBit e) noexcept {
    if (!e.clocked && !e.clear_rose) {
        return value;
    }
    return e.clear ? false : !value;
}

// Levels of the six colour pins for a hardware colour (u14xx of the
// schematic): each gun is low, high or floating (half level).
struct ColourPins {
    bool red_oe_n, red, green_oe_n, green, blue_oe_n, blue;
};

constexpr ColourPins colour_pins(std::uint8_t c) noexcept {
    const bool c0 = bit(c, 0);
    const bool c1 = bit(c, 1);
    const bool c2 = bit(c, 2);
    const bool c3 = bit(c, 3);
    const bool c4 = bit(c, 4);
    const bool any = c1 || c2 || c3 || c4;
    return {
        .red_oe_n = !any || (c3 && c4),
        .red = (c0 && !c4) || c3,
        .green_oe_n = (c1 && c2) || !any,
        .green = (!c2 && c0) || c1,
        .blue_oe_n = !((c1 || c2) && (c3 || c4)),
        .blue = c0,
    };
}

constexpr std::uint8_t sequencer_next(std::uint8_t s, bool fill) noexcept {
    // Johnson counter: bit 0 takes the inverse of bit 7, bits 1-6 shift
    // (forced to 1 by u204, which resynchronises an invalid state), bit 7
    // takes bit 6.
    std::uint8_t next = bit(s, 7) ? 0 : 1;
    for (unsigned i = 1; i <= 6; ++i) {
        next = with_bit(next, i, bit(s, i - 1) || fill);
    }
    return with_bit(next, 7, bit(s, 6));
}

}  // namespace

struct Reference::Nets {
    bool hsync_n;
    bool cclk;
    bool cpu_n;
    bool mwe_n;
    bool e244_n;
    bool vsync_o;
    bool hcntlt28;
    bool lines_clear0;
    bool lines_clear1;
    bool reg_select;
    bool irq_reset;
    bool ints_clear0;
    bool ints_clear1;
    bool int_clear;
    bool delay_clear0;
    bool delay_clear1;
    bool hsync_o;
    bool m1_n_rise;
    bool cas_n;
    bool video_latch;
    bool mode_sync;
    bool force_blank;
    bool rom;
};

bool Reference::cclk_level() const noexcept { return !(bit(s, 2) || bit(s, 5)); }

bool Reference::cpu_n_level() const noexcept { return !(bit(s, 1) && !bit(s, 7)); }

bool Reference::e244_n_level(bool iorq_n) const noexcept { return !(!iorq_n && bit(s, 2) && bit(s, 3)); }

// Combinational levels from the state and the inputs; the four latches
// built from gates (u816, the acknowledge latch, READY, u712) are updated
// here, as they follow their inputs without a clock.
Reference::Nets Reference::nets() noexcept {
    const bool s0 = bit(s, 0);
    const bool s2 = bit(s, 2);
    const bool s3 = bit(s, 3);
    const bool s4 = bit(s, 4);
    const bool s5 = bit(s, 5);
    const bool s6 = bit(s, 6);
    const bool s7 = bit(s, 7);
    Nets n{};
    n.hsync_n = !in.hsync;
    n.cclk = cclk_level();
    n.cpu_n = cpu_n_level();
    n.mwe_n = !(in.rd_n && s0 && s5);
    n.e244_n = e244_n_level(in.iorq_n);

    // Line counter after VSYNC: VSYNC_O from its 4th to its 8th HSYNC,
    // blanking until the 28th.
    n.vsync_o = bit(lines, 2) && !bit(lines, 3) && !bit(lines, 4);
    n.hcntlt28 = !(bit(lines, 2) && bit(lines, 3) && bit(lines, 4));
    n.lines_clear0 = !in.reset_n || !n.hcntlt28;
    n.lines_clear1 = in.vsync && !vsync_seen;

    // Registers: written in k8 by an I/O cycle with A15 = 0 and A14 = 1
    // (no M1: not during an interrupt acknowledge).
    n.reg_select = s0 && s7 && !in.iorq_n && !in.a15 && in.a14 && in.m1_n;
    n.irq_reset = n.reg_select && bit(in.d, 7) && !bit(in.d, 6) && bit(in.d, 4);

    // Interrupt counter: cleared at 52 lines until the HSYNC ends (u816),
    // at the start of VSYNC_O, by the Z80 (bit 4 of the control register);
    // its bit 5 also by the acknowledge, held until M1 rises.
    clear52 = n.hsync_n && ((bit(ints, 2) && bit(ints, 4) && bit(ints, 5)) || clear52);
    ack_clear = !in.m1_n && (ack_clear || !(int_n || in.iorq_n || in.m1_n));
    n.ints_clear0 = clear52 || (n.vsync_o && !vsync_o_seen) || n.irq_reset;
    n.ints_clear1 = n.ints_clear0 || ack_clear;
    n.int_clear = n.irq_reset || ack_clear;

    // HSYNC_O: from the 2nd µs of the HSYNC of the CRTC to its 6th at most.
    n.delay_clear0 = n.hsync_n || bit(delay, 3);
    n.delay_clear1 = n.hsync_n;
    n.hsync_o = bit(delay, 2);

    // READY: set from k4 to k6, held while CASAD is low.
    ready = (s3 && !s6) || (!casad_n && ready);

    // CAS: two video CAS per µs; the Z80's when MREQ falls in k4 or k5,
    // unless it is the refresh that follows an M1 (u708).
    n.m1_n_rise = !in.m1_n || m1_n_seen;
    const bool cpu_cas_allowed = !cpu_cas_enabled || in.mreq_n || !s4 || s5;  // u710
    cpu_cas = cpu_cas_allowed && s2 && (video_cas1 || cpu_cas);
    n.cas_n = cpu_cas || video_cas1 || video_cas2;
    n.video_latch = s3 || n.cas_n;

    n.mode_sync = !n.hsync_o;
    n.force_blank = n.hcntlt28 || in.hsync;
    n.rom = (!lower_rom_off && !in.a15 && !in.a14) || (!upper_rom_off && in.a15 && in.a14);
    return n;
}

// Lets the asynchronous flip-flops ripple until nothing changes.
void Reference::settle() noexcept {
    constexpr int max_passes = 64;  // the longest ripple is 6 bits deep
    for (int pass = 0; pass < max_passes; ++pass) {
        const Nets n = nets();
        const EdgeNets was = edges;
        EdgeNets now = was;
        now.hsync_n = n.hsync_n;
        now.cclk = n.cclk;
        now.phi_n = phi_n;
        now.mreq_n = in.mreq_n;
        now.reset_n = in.reset_n;
        now.m1_n_rise = n.m1_n_rise;
        now.lines = lines;
        now.ints = ints;
        now.delay = delay;
        now.lines_clear0 = n.lines_clear0;
        now.lines_clear1 = n.lines_clear1;
        now.ints_clear0 = n.ints_clear0;
        now.ints_clear1 = n.ints_clear1;
        now.delay_clear0 = n.delay_clear0;
        now.delay_clear1 = n.delay_clear1;
        now.int_clear = n.int_clear;
        now.mode_sync = n.mode_sync;
        now.video_latch = n.video_latch;
        now.force_blank = n.force_blank;
        if (now == was) {
            return;
        }
        edges = now;

        const auto fell_bit = [&](std::uint8_t a, std::uint8_t b, unsigned i) {
            return fell(bit(a, i), bit(b, i));
        };
        const auto rose_bit = [&](std::uint8_t a, std::uint8_t b, unsigned i) {
            return rose(bit(a, i), bit(b, i));
        };

        // Interrupt counter: bit 0 on the end of HSYNC, then a ripple.
        const bool ic0r = rose(was.ints_clear0, now.ints_clear0);
        const bool ic1r = rose(was.ints_clear1, now.ints_clear1);
        std::uint8_t next_ints = ints;
        next_ints = with_bit(next_ints, 0,
                             ripple(bit(ints, 0), {rose(was.hsync_n, now.hsync_n), ic0r, n.ints_clear0}));
        for (unsigned i = 1; i <= 4; ++i) {
            next_ints = with_bit(next_ints, i,
                                 ripple(bit(ints, i), {fell_bit(was.ints, now.ints, i - 1), ic0r,
                                                       n.ints_clear0}));
        }
        next_ints = with_bit(next_ints, 5,
                             ripple(bit(ints, 5), {fell_bit(was.ints, now.ints, 4), ic1r, n.ints_clear1}));

        // Line counter: bit 2 counts on the rise of bit 1.
        const bool lc0r = rose(was.lines_clear0, now.lines_clear0);
        const bool lc1r = rose(was.lines_clear1, now.lines_clear1);
        std::uint8_t next_lines = lines;
        next_lines = with_bit(next_lines, 0,
                              ripple(bit(lines, 0), {rose(was.hsync_n, now.hsync_n), lc0r, n.lines_clear0}));
        next_lines = with_bit(next_lines, 1,
                              ripple(bit(lines, 1), {fell_bit(was.lines, now.lines, 0), lc1r, n.lines_clear1}));
        next_lines = with_bit(next_lines, 2,
                              ripple(bit(lines, 2), {rose_bit(was.lines, now.lines, 1), lc1r, n.lines_clear1}));
        for (unsigned i = 3; i <= 4; ++i) {
            next_lines = with_bit(next_lines, i,
                                  ripple(bit(lines, i), {fell_bit(was.lines, now.lines, i - 1), lc1r,
                                                         n.lines_clear1}));
        }

        // HSYNC delay: counts the falling edges of CCLK during HSYNC; bit 2
        // on the rise of bit 1.
        const bool dc0r = rose(was.delay_clear0, now.delay_clear0);
        const bool dc1r = rose(was.delay_clear1, now.delay_clear1);
        const bool cclk_fell = fell(was.cclk, now.cclk);
        std::uint8_t next_delay = delay;
        next_delay = with_bit(next_delay, 0, ripple(bit(delay, 0), {cclk_fell, dc0r, n.delay_clear0}));
        next_delay = with_bit(next_delay, 1,
                              ripple(bit(delay, 1), {fell_bit(was.delay, now.delay, 0), dc0r, n.delay_clear0}));
        next_delay = with_bit(next_delay, 2,
                              ripple(bit(delay, 2), {rose_bit(was.delay, now.delay, 1), dc0r, n.delay_clear0}));
        next_delay = with_bit(next_delay, 3,
                              ripple(bit(delay, 3), {fell_bit(was.delay, now.delay, 2), dc1r, n.delay_clear1}));

        bool next_vsync_seen = vsync_seen;
        bool next_vsync_o_seen = vsync_o_seen;
        if (cclk_fell) {
            next_vsync_seen = in.vsync;
            next_vsync_o_seen = n.vsync_o;
        }

        // INT: on the fall of bit 5 of the counter (the 52nd line), cleared by
        // the Z80 or by the acknowledge.
        bool next_int_n = int_n;
        if (rose(was.int_clear, now.int_clear) || fell_bit(was.ints, now.ints, 5)) {
            next_int_n = n.int_clear;
        }

        bool next_m1_n_seen = m1_n_seen;
        if (rose(was.phi_n, now.phi_n)) {
            next_m1_n_seen = in.m1_n;
        }
        bool next_cpu_cas_enabled = cpu_cas_enabled;
        if (rose(was.mreq_n, now.mreq_n) || fell(was.reset_n, now.reset_n) ||
            fell(was.m1_n_rise, now.m1_n_rise)) {
            next_cpu_cas_enabled = !in.reset_n || n.m1_n_rise;
        }

        bool next_dispen_latched = dispen_latched;
        std::uint8_t next_video_byte = video_byte;
        if (rose(was.video_latch, now.video_latch)) {
            next_dispen_latched = in.dispen;
            next_video_byte = in.d;
        }

        if (rose(was.mode_sync, now.mode_sync)) {
            mode0 = mode == 0;
            mode1 = mode == 1;
            mode2 = mode == 2;
        }
        if (rose(was.force_blank, now.force_blank)) {
            red_oe_n = red = green_oe_n = green = blue_oe_n = blue = false;
        }

        ints = next_ints;
        lines = next_lines;
        delay = next_delay;
        vsync_seen = next_vsync_seen;
        vsync_o_seen = next_vsync_o_seen;
        int_n = next_int_n;
        m1_n_seen = next_m1_n_seen;
        cpu_cas_enabled = next_cpu_cas_enabled;
        dispen_latched = next_dispen_latched;
        video_byte = next_video_byte;
    }
}

// The rising edge of the 16 MHz clock that ends the tick: every clocked
// register takes its next value from the levels of the tick.
void Reference::clock_edge() noexcept {
    const Nets n = nets();
    const bool s0 = bit(s, 0);
    const bool s1 = bit(s, 1);
    const bool s2 = bit(s, 2);
    const bool s3 = bit(s, 3);
    const bool s4 = bit(s, 4);
    const bool s5 = bit(s, 5);
    const bool s6 = bit(s, 6);
    const bool s7 = bit(s, 7);

    // u204: the sequencer is forced forward from an invalid state.
    const bool fill = (!in.reset_n && !in.m1_n && !in.iorq_n && !in.rd_n) || (s6 && !s7);
    const std::uint8_t next_s = sequencer_next(s, fill);
    const bool next_phi_n = (s1 != s3) || (s5 != s7);
    const bool next_ras_n = (s6 || !s2) && s0;
    const bool next_video_cas1 = (!s4 && s5) || (!s3 && s1) || (s1 && s7);

    // Registers written by the Z80: bits 7-6 of the byte choose the pen
    // (00), its colour (01) or the control register (10).
    const bool d7 = bit(in.d, 7);
    const bool d6 = bit(in.d, 6);
    const auto low5 = static_cast<std::uint8_t>(in.d & 0x1FU);
    std::uint8_t next_pen = pen;
    std::uint8_t next_border = border;
    std::array<std::uint8_t, 16> next_ink = ink;
    std::uint8_t next_mode = mode;
    bool next_lower_rom_off = lower_rom_off;
    bool next_upper_rom_off = upper_rom_off;
    if (n.reg_select && !d7 && !d6) {
        next_pen = low5;
    }
    if (n.reg_select && !d7 && d6) {
        if (bit(pen, 4)) {
            next_border = low5;
        } else {
            next_ink[pen & 0x0FU] = low5;
        }
    }
    if (n.reg_select && d7 && !d6) {
        next_mode = static_cast<std::uint8_t>(in.d & 0x03U);
        next_lower_rom_off = bit(in.d, 2);
        next_upper_rom_off = bit(in.d, 3);
    }
    if (!in.reset_n) {
        next_border = 0x10;
        next_mode = 0;
        next_lower_rom_off = false;
        next_upper_rom_off = false;
    }

    // Video: the shift register is loaded in k7 and k15, shifted one bit
    // every tick (mode 2), every second tick (mode 1) or every fourth
    // (mode 0); the colour is taken from the pen of the bits it shows.
    const bool dispen_now = load ? dispen_latched : dispen_kept;
    const bool shifting = mode2 || (phi_seen && pixel_clock) || (mode1 && pixel_clock);
    const bool load_phase = s5 != s6;
    const bool sample = pixel_clock || mode2;
    const unsigned reg = shift_reg;
    const auto next_shift_reg = static_cast<std::uint8_t>((shift ? (reg << 1U) & 0xFEU : 0U) |
                                                          (load ? unsigned{video_byte} : 0U) |
                                                          (keep ? reg : 0U));
    const unsigned pen_shown = (bit(shift_reg, 7) ? 1U : 0U) |
                               (bit(shift_reg, 3) && !mode2 ? 2U : 0U) |
                               (bit(shift_reg, 5) && mode0 ? 4U : 0U) |
                               (bit(shift_reg, 1) && mode0 ? 8U : 0U);
    const auto next_colour = static_cast<std::uint8_t>((colour_keep ? colour : 0U) |
                                                       (border_select ? border : 0U) |
                                                       (ink_select ? ink[pen_shown] : 0U));
    const ColourPins pins = n.force_blank ? ColourPins{} : colour_pins(colour);
    const bool next_phi_seen = !phi_n;
    const bool next_pixel_clock = load || !pixel_clock;

    s = next_s;
    phi_n = next_phi_n;
    casad_n = ras_n;
    ras_n = next_ras_n;
    video_cas2 = video_cas1;
    video_cas1 = next_video_cas1;
    pen = next_pen;
    border = next_border;
    ink = next_ink;
    mode = next_mode;
    lower_rom_off = next_lower_rom_off;
    upper_rom_off = next_upper_rom_off;
    load = load_phase;
    phi_seen = next_phi_seen;
    dispen_kept = dispen_now;
    pixel_clock = next_pixel_clock;
    colour_keep = !sample;
    ink_select = sample && dispen_now;
    border_select = sample && !dispen_now;
    shift = shifting && !load_phase;
    keep = !shifting;
    shift_reg = next_shift_reg;
    colour = next_colour;
    red_oe_n = pins.red_oe_n;
    red = pins.red;
    green_oe_n = pins.green_oe_n;
    green = pins.green;
    blue_oe_n = pins.blue_oe_n;
    blue = pins.blue;
}

Outputs Reference::outputs() noexcept {
    const Nets n = nets();
    Outputs out;
    out.sequence = s;
    out.cclk = n.cclk;
    out.phi_n = phi_n;
    out.ready = ready;
    out.cas_n = n.cas_n;
    out.ras_n = ras_n;
    out.casad_n = casad_n;
    out.cpu_n = n.cpu_n;
    out.mwe_n = n.mwe_n;
    out.e244_n = n.e244_n;
    out.romen_n = !n.rom || in.mreq_n || in.rd_n;
    out.ramrd_n = n.rom || in.mreq_n || in.rd_n;
    out.rom = n.rom;
    out.mode = mode;
    out.hsync_o = n.hsync_o;
    out.vsync_o = n.vsync_o;
    out.int_n = int_n;
    out.hcntlt28 = n.hcntlt28;
    out.red_oe_n = red_oe_n;
    out.red = red;
    out.green_oe_n = green_oe_n;
    out.green = green;
    out.blue_oe_n = blue_oe_n;
    out.blue = blue;
    out.lines = lines;
    out.ints = ints;
    out.delay = delay;
    out.mode_decoded = static_cast<std::uint8_t>((mode0 ? 1U : 0U) | (mode1 ? 2U : 0U) | (mode2 ? 4U : 0U));
    out.video_byte = video_byte;
    out.dispen_latched = dispen_latched;
    out.shift_reg = shift_reg;
    out.colour = colour;
    return out;
}

Outputs Reference::step(const Inputs& next) noexcept {
    in = next;
    settle();
    const Outputs out = outputs();
    clock_edge();
    settle();
    return out;
}

}  // namespace emucpc::chips::ga
