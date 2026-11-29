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
// Reference 40010, phase by phase, against the table of § 3.2 of
// docs/architecture.md (read from the HDL of the MiSTer Amstrad core); the
// tick-by-tick comparison with that HDL itself is devtools/emucpc-ga-hdl.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <emucpc/chips/ga/reference.hpp>

#include <doctest/doctest.h>

#include <algorithm>

#include <array>
#include <cstdint>
#include <vector>

namespace {

namespace ga = emucpc::chips::ga;

constexpr std::array<std::uint8_t, 16> states{0x00, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F,
                                              0xFF, 0xFE, 0xFC, 0xF8, 0xF0, 0xE0, 0xC0, 0x80};

// Drives the reference tick by tick; with no reset, the phase of the next
// tick is tick & 15.
struct Bench {
    ga::Reference chip;
    std::uint64_t tick = 0;

    ga::Outputs step(const ga::Inputs& in = {}) {
        ++tick;
        return chip.step(in);
    }
    [[nodiscard]] unsigned phase() const { return static_cast<unsigned>(tick & 15U); }
    void to_phase(unsigned k) {
        while (phase() != k) {
            step();
        }
    }
    // An I/O write to 7Fxx held for one whole µs, from k0.
    void write(std::uint8_t value) {
        to_phase(0);
        ga::Inputs w;
        w.iorq_n = false;
        w.a14 = true;
        w.d = value;
        for (int i = 0; i < 16; ++i) {
            step(w);
        }
    }
    // One line of `us` µs, HSYNC for `hsync_us` from its start (k3, the fall
    // of CCLK, when the CRTC changes its outputs).
    std::vector<ga::Outputs> line(unsigned us = 64, unsigned hsync_us = 4, bool vsync = false, bool dispen = false) {
        to_phase(3);
        std::vector<ga::Outputs> out;
        for (unsigned u = 0; u < us; ++u) {
            for (unsigned k = 0; k < 16; ++k) {
                ga::Inputs in;
                in.hsync = u < hsync_us;
                in.vsync = vsync;
                in.dispen = dispen && u >= hsync_us + 4;
                out.push_back(step(in));
            }
        }
        return out;
    }
    // Past the 28 lines that follow a VSYNC (the line counter starts there at
    // power-on): no more blanking, interrupt counter cleared.
    void past_blanking() {
        for (int i = 0; i < 30; ++i) {
            line(16, 4);
        }
        write(0x90);
    }
};

bool any_int(const std::vector<ga::Outputs>& v) {
    for (const auto& o : v) {
        if (!o.int_n) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST_CASE("sequencer: 16 states per µs, phase k = tick & 15 from power-on") {
    Bench b;
    for (int i = 0; i < 64; ++i) {
        const unsigned k = b.phase();
        CHECK(b.step().sequence == states[k]);
    }
}

TEST_CASE("u204: RESET with M1, IORQ and RD forces the sequencer forward; an invalid state resynchronises") {
    Bench b;
    b.to_phase(0);
    ga::Inputs fill;
    fill.reset_n = false;
    fill.m1_n = false;
    fill.iorq_n = false;
    fill.rd_n = false;
    CHECK(b.step(fill).sequence == 0x00);
    CHECK(b.step().sequence == 0x7F);  // bits 1-6 forced to 1
    CHECK(b.step().sequence == 0xFF);

    b.chip.s = 0x40;  // not one of the 16 states: S6 without S7
    CHECK(b.step().sequence == 0x40);
    CHECK(b.step().sequence == 0xFF);  // back in the cycle, at k8
    CHECK(b.step().sequence == 0xFE);
}

TEST_CASE("decoded phases: CPU_N, CCLK, Z80 clock, READY (§ 3.2)") {
    Bench b;
    b.step();  // PHI_N, RAS_N, CASAD_N start at 0: steady from the second µs
    b.to_phase(0);
    for (int us = 0; us < 3; ++us) {
        for (unsigned k = 0; k < 16; ++k) {
            const ga::Outputs o = b.step();
            CAPTURE(k);
            CHECK(o.cpu_n == !(k >= 2 && k <= 7));       // Z80 address to the RAM in k2-k7
            CHECK(o.cclk == (k >= 14 || k <= 2));        // CCLK high k14-k2, falls at the start of k3
            CHECK(!o.phi_n == ((k & 3U) == 1 || (k & 3U) == 2));  // rises after k0, k4…, falls after k2…
            CHECK(o.ready == (k >= 4 && k <= 8));        // READY k4-k8 on an idle bus
        }
    }
}

TEST_CASE("the shift register is loaded in k7 and k15") {
    Bench b;
    b.to_phase(0);
    for (unsigned k = 0; k < 32; ++k) {
        CAPTURE(k);
        CHECK(b.chip.load == ((k & 15U) == 7 || (k & 15U) == 15));  // level during this tick
        b.step();
    }
}

TEST_CASE("the two video bytes are taken at the end of k13 and of k2") {
    Bench b;
    b.to_phase(0);
    for (unsigned k = 0; k < 32; ++k) {
        ga::Inputs in;
        in.d = static_cast<std::uint8_t>(k + 1);
        b.step(in);
        CAPTURE(k);
        if ((k & 15U) == 13 || (k & 15U) == 2) {
            CHECK(b.chip.video_byte == k + 1);
        } else if (k > 2) {
            CHECK(b.chip.video_byte != k + 1);
        }
    }
}

TEST_CASE("registers are written at the end of k8, by any I/O cycle with A15 = 0 and A14 = 1") {
    Bench b;
    b.write(0x10);  // select the border (0 at power-on)
    b.to_phase(9);
    ga::Inputs w;
    w.iorq_n = false;
    w.a14 = true;
    w.d = 0x40 | 0x0B;
    for (int i = 0; i < 15; ++i) {  // k9 to k7: misses k8
        b.step(w);
    }
    CHECK(b.chip.border == 0);
    b.step(w);  // k8 alone
    CHECK(b.chip.border == 0x0B);

    w.a15 = true;  // A15 = 1: not the gate array
    w.d = 0x40 | 0x14;
    b.to_phase(8);
    b.step(w);
    CHECK(b.chip.border == 0x0B);

    w.a15 = false;
    w.m1_n = false;  // an acknowledge is not a write
    b.to_phase(8);
    b.step(w);
    CHECK(b.chip.border == 0x0B);

    w.m1_n = true;
    w.rd_n = false;  // an IN from 7Fxx writes too
    b.to_phase(8);
    b.step(w);
    CHECK(b.chip.border == 0x14);
}

TEST_CASE("pen, colour and control registers; reset") {
    Bench b;
    b.write(0x05);
    b.write(0x40 | 0x1A);
    CHECK(b.chip.pen == 5);
    CHECK(b.chip.ink[5] == 0x1A);
    b.write(0x80 | 0x0E);
    CHECK(b.chip.mode == 2);
    CHECK(b.chip.lower_rom_off);
    CHECK(b.chip.upper_rom_off);

    ga::Inputs r;
    r.reset_n = false;
    for (int i = 0; i < 16; ++i) {
        b.step(r);
    }
    CHECK(b.chip.border == 0x10);
    CHECK(b.chip.mode == 0);
    CHECK(!b.chip.lower_rom_off);
    CHECK(!b.chip.upper_rom_off);
    CHECK(b.chip.ink[5] == 0x1A);  // not reset
}

TEST_CASE("CAS: video in k0-k2 and k12-k13; the Z80's in k6-k8, not for the refresh after an M1") {
    const auto cas_of_one_us = [](bool m1_before) {
        Bench b;
        for (int i = 0; i < 64; ++i) {
            b.step();
        }
        ga::Inputs mreq;
        mreq.mreq_n = false;
        for (int i = 0; i < 4; ++i) {  // an MREQ that rises: the Z80 may have a CAS
            b.step(mreq);
        }
        b.step();
        if (m1_before) {  // an M1, then its refresh: no CAS for it
            ga::Inputs m1;
            m1.m1_n = false;
            m1.mreq_n = false;
            m1.rd_n = false;
            for (int i = 0; i < 8; ++i) {
                b.step(m1);
            }
        }
        b.to_phase(0);
        std::vector<bool> cas;
        for (unsigned k = 0; k < 16; ++k) {
            ga::Inputs in;
            in.mreq_n = !(k >= 3 && k <= 10);
            cas.push_back(!b.step(in).cas_n);
        }
        return cas;
    };
    const std::vector<bool> plain = cas_of_one_us(false);
    const std::vector<bool> refresh = cas_of_one_us(true);
    for (unsigned k = 0; k < 16; ++k) {
        CAPTURE(k);
        const bool video = k <= 2 || k == 12 || k == 13;
        CHECK(plain[k] == (video || (k >= 6 && k <= 8)));
        CHECK(refresh[k] == video);
    }
}

TEST_CASE("ROM enables: lower ROM at 0000-3FFF, upper ROM at C000-FFFF") {
    Bench b;
    ga::Inputs rd;
    rd.mreq_n = false;
    rd.rd_n = false;
    ga::Outputs o = b.step(rd);
    CHECK(!o.romen_n);
    CHECK(o.ramrd_n);
    rd.a15 = rd.a14 = true;
    o = b.step(rd);
    CHECK(!o.romen_n);
    rd.a14 = false;
    o = b.step(rd);
    CHECK(o.romen_n);
    CHECK(!o.ramrd_n);

    b.write(0x80 | 0x0C);  // both off
    rd.a15 = false;
    o = b.step(rd);
    CHECK(o.romen_n);
    CHECK(!o.ramrd_n);
    rd.a15 = rd.a14 = true;
    o = b.step(rd);
    CHECK(o.romen_n);

    rd.mreq_n = true;  // no MREQ: neither
    o = b.step(rd);
    CHECK(o.romen_n);
    CHECK(o.ramrd_n);
}

TEST_CASE("HSYNC_O: from the 2nd µs of the HSYNC of the CRTC to min(width, 6) µs") {
    for (unsigned w = 0; w <= 10; ++w) {
        Bench b;
        b.past_blanking();
        const std::vector<ga::Outputs> line = b.line(16, w);
        std::size_t first = line.size();
        std::size_t count = 0;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i].hsync_o) {
                first = std::min(first, i);
                ++count;
            }
        }
        CAPTURE(w);
        const unsigned end = std::min(w, 6U);
        CHECK(count == (end > 2 ? 16 * (end - 2) : 0));
        if (count != 0) {
            CHECK(first == 32);
        }
    }
}

TEST_CASE("the mode changes at the end of HSYNC_O") {
    Bench b;
    b.past_blanking();
    b.write(0x80 | 0x01);
    CHECK(b.chip.mode == 1);
    CHECK(b.chip.mode0);  // still mode 0
    b.to_phase(3);
    for (unsigned i = 0; i < 16 * 6; ++i) {
        ga::Inputs in;
        in.hsync = true;
        const bool mode0_during = b.chip.mode0;  // the level during this tick
        const ga::Outputs o = b.step(in);
        if (o.hsync_o) {
            CHECK(mode0_during);
        }
    }
    b.step();
    CHECK(b.chip.mode1);
}

TEST_CASE("INT on the 52nd end of HSYNC; cleared by bit 4 of the control register") {
    Bench b;
    b.past_blanking();
    for (int n = 1; n <= 51; ++n) {
        CAPTURE(n);
        REQUIRE(!any_int(b.line()));
    }
    const std::vector<ga::Outputs> line = b.line();
    REQUIRE(any_int(line));
    std::size_t first = 0;
    while (line[first].int_n) {
        ++first;
    }
    CHECK(first == 64);  // the tick HSYNC ends (4 µs from k3)
    CHECK(b.chip.ints == 0);
    b.write(0x90);
    CHECK(b.step().int_n);
}

TEST_CASE("acknowledge: INT cleared, and bit 5 of the counter when it is late") {
    Bench b;
    b.past_blanking();
    for (int n = 0; n < 52; ++n) {
        b.line();
    }
    REQUIRE(!b.chip.int_n);
    for (int n = 0; n < 40; ++n) {  // acknowledged 40 lines late: counter at 40
        b.line();
    }
    CHECK(b.chip.ints == 40);
    ga::Inputs ack;
    ack.m1_n = false;
    ack.iorq_n = false;
    for (int i = 0; i < 8; ++i) {
        b.step(ack);
    }
    CHECK(b.chip.int_n);
    CHECK(b.chip.ints == 8);  // 40 - 32
    b.step();
    int lines = 0;
    while (!any_int(b.line())) {
        ++lines;
    }
    CHECK(lines + 1 == 44);  // 52 - 8
}

TEST_CASE("VSYNC: VSYNC_O for 4 lines from the 2nd HSYNC, 26 lines of blanking, counter cleared") {
    for (const int before : {40, 20}) {
        Bench b;
        b.past_blanking();
        for (int n = 0; n < before; ++n) {
            b.line();
        }
        std::vector<int> vsync_lines;
        std::vector<int> blank_lines;
        bool interrupt = false;
        for (int n = 0; n < 32; ++n) {
            const std::vector<ga::Outputs> line = b.line(64, 4, n < 8);
            bool v = false;
            bool blank = false;
            for (const auto& o : line) {
                v = v || o.vsync_o;
                blank = blank || o.hcntlt28;
            }
            if (v) {
                vsync_lines.push_back(n);
            }
            if (blank) {
                blank_lines.push_back(n);
            }
            if (n < 3) {
                interrupt = interrupt || any_int(line);
            }
        }
        CAPTURE(before);
        CHECK(vsync_lines == std::vector<int>{1, 2, 3, 4, 5});  // from the end of the 2nd HSYNC to the 6th
        CHECK(blank_lines.size() == 26);
        CHECK(interrupt == (before >= 32));  // counter >= 32 when VSYNC_O starts: INT
    }
}

TEST_CASE("the 32 hardware colours: gun levels of chips' table (am40010.h, _am40010_cpc_colors)") {
    // Levels read from the measured RGB values of chips (floooh/chips,
    // chips/am40010.h, commit 7ef8776): below 30h = 0, below C0h = 1, else 2.
    constexpr std::array<std::array<int, 3>, 32> levels{{
        {1, 1, 1}, {1, 1, 1}, {0, 2, 1}, {2, 2, 1}, {0, 0, 1}, {2, 0, 1}, {0, 1, 1}, {2, 1, 1},
        {2, 0, 1}, {2, 2, 1}, {2, 2, 0}, {2, 2, 2}, {2, 0, 0}, {2, 0, 2}, {2, 1, 0}, {2, 1, 2},
        {0, 0, 1}, {0, 2, 1}, {0, 2, 0}, {0, 2, 2}, {0, 0, 0}, {0, 0, 2}, {0, 1, 0}, {0, 1, 2},
        {1, 0, 1}, {1, 2, 1}, {1, 2, 0}, {1, 2, 2}, {1, 0, 0}, {1, 0, 2}, {1, 1, 0}, {1, 1, 2},
    }};
    Bench b;
    b.past_blanking();
    b.write(0x10);
    for (unsigned c = 0; c < 32; ++c) {
        b.write(static_cast<std::uint8_t>(0x40U | c));
        ga::Outputs o;
        for (int i = 0; i < 32; ++i) {
            o = b.step();
        }
        CAPTURE(c);
        CHECK(ga::gun_level(o.red_oe_n, o.red) == levels[c][0]);
        CHECK(ga::gun_level(o.green_oe_n, o.green) == levels[c][1]);
        CHECK(ga::gun_level(o.blue_oe_n, o.blue) == levels[c][2]);
    }
}

TEST_CASE("pixels: mode 2 one bit per tick, mode 1 two ticks per pixel, mode 0 four") {
    // Pens 0-15 get distinct colours; DISPEN high; the bytes taken in k13 and
    // in k2 differ, so that their order shows.
    constexpr std::array<std::uint8_t, 16> colours{0x14, 0x04, 0x15, 0x1C, 0x18, 0x1D, 0x0C, 0x05,
                                                   0x0D, 0x16, 0x06, 0x17, 0x1E, 0x00, 0x1F, 0x0E};
    const auto pen_of = [&](std::uint8_t c) {
        for (unsigned p = 0; p < 16; ++p) {
            if (colours[p] == c) {
                return static_cast<int>(p);
            }
        }
        return -1;
    };
    // Pens of the 16 pixel slots of a byte pair, as the modes lay them out.
    const auto expected = [](unsigned mode, std::uint8_t first, std::uint8_t second) {
        std::vector<int> pens;
        for (const std::uint8_t byte : {first, second}) {
            const auto b = [&](unsigned i) { return (byte >> i) & 1U; };
            for (unsigned px = 0; px < 8; ++px) {
                if (mode == 2) {
                    pens.push_back(static_cast<int>(b(7 - px)));
                } else if (mode == 1) {
                    const unsigned p = px / 2;
                    pens.push_back(static_cast<int>(b(7 - p) | (b(3 - p) << 1U)));
                } else {
                    const unsigned p = px / 4;
                    pens.push_back(static_cast<int>(b(7 - p) | (b(3 - p) << 1U) | (b(5 - p) << 2U) |
                                                    (b(1 - p) << 3U)));
                }
            }
        }
        return pens;
    };
    for (const unsigned mode : {2U, 1U, 0U}) {
        Bench b;
        b.past_blanking();
        for (unsigned p = 0; p < 16; ++p) {
            b.write(static_cast<std::uint8_t>(p));
            b.write(static_cast<std::uint8_t>(0x40U | colours[p]));
        }
        b.write(static_cast<std::uint8_t>(0x80U | 0x0CU | mode));
        b.line(16, 4);  // the mode is taken at the end of HSYNC_O
        const std::uint8_t first = 0xB4;
        const std::uint8_t second = 0x6D;
        std::vector<int> seen;
        b.to_phase(0);
        for (unsigned t = 0; t < 16 * 8; ++t) {
            ga::Inputs in;
            in.dispen = true;
            in.d = b.phase() == 13 ? first : b.phase() == 2 ? second : 0x00;
            b.step(in);
            // The colour register, back to its pen.
            seen.push_back(pen_of(b.chip.colour));
        }
        // The colour register lags the shift register by a fixed number of
        // ticks: find it once, then every µs must match.
        const std::vector<int> want = expected(mode, first, second);
        bool found = false;
        for (std::size_t lag = 0; lag < 32 && !found; ++lag) {
            bool all = true;
            for (std::size_t us = 2; us < 7 && all; ++us) {
                for (std::size_t i = 0; i < 16 && all; ++i) {
                    all = seen[us * 16 + lag + i - 16] == want[i];
                }
            }
            found = all;
        }
        CAPTURE(mode);
        CHECK(found);
    }
}
