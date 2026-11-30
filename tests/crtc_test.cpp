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
// Reference CRTC, type 1, alone: the bus and the tick at which a write is
// taken, then the counting rules of the Compendium (French edition, v1.11,
// pages cited per case), observed one character at a time. CCLK follows the
// phases of the 40010: high from k14 to k2, falling at the start of k3.
#include <emucpc/chips/crtc/reference.hpp>

#include <doctest/doctest.h>

#include <cstdint>
#include <initializer_list>
#include <utility>

namespace {

namespace crtc = emucpc::chips::crtc;

constexpr bool cclk_at(unsigned k) { return k >= 14 || k <= 2; }

struct Bench {
    crtc::Reference chip;
    std::uint64_t tick = 0;
    crtc::Inputs bus{};  // levels held on the bus, CCLK aside
    crtc::Outputs last{};  // outputs of the last tick

    [[nodiscard]] unsigned phase() const { return static_cast<unsigned>(tick & 15U); }

    crtc::Outputs step() {
        crtc::Inputs in = bus;
        in.cclk = cclk_at(phase());
        ++tick;
        last = chip.step(in);
        return last;
    }
    // Runs up to and including the next tick k3 (fall of CCLK): one
    // character; returns the outputs of that tick.
    crtc::Outputs character() {
        crtc::Outputs out;
        do {
            out = step();
        } while (((tick - 1) & 15U) != 3);
        return out;
    }
    void run(unsigned characters) {
        for (unsigned i = 0; i < characters; ++i) {
            character();
        }
    }
    // Registers as the Z80 would leave them; the counters take them on the
    // next rise of CCLK.
    void set(std::initializer_list<std::pair<unsigned, unsigned>> values) {
        for (const auto& [reg, value] : values) {
            chip.regs.at(reg) = static_cast<std::uint8_t>(value & crtc::register_masks.at(reg));
        }
    }
    // Characters up to the next first character of a frame (C4 = C9 = C0 = 0).
    unsigned to_frame() {
        for (unsigned n = 1; n < 1'000'000; ++n) {
            character();
            if (chip.c0 == 0 && chip.c9 == 0 && chip.c4 == 0 && !chip.adjust) {
                return n;
            }
        }
        FAIL("no frame start");
        return 0;
    }
    // Characters up to C4/C9/C0 given.
    void to(unsigned c4, unsigned c9, unsigned c0) {
        for (unsigned n = 0; n < 1'000'000; ++n) {
            if (chip.c4 == c4 && chip.c9 == c9 && chip.c0 == c0) {
                return;
            }
            character();
        }
        FAIL("position not reached");
    }
    // Ticks up to phase k (the next tick to run has phase k).
    void to_phase(unsigned k) {
        while (phase() != k) {
            step();
        }
    }
    // A bus cycle seen by the CRTC: E high from phase `from` for `ticks`.
    void io(bool rs, std::uint8_t value, unsigned from, unsigned ticks) {
        to_phase(from);
        bus.e = true;
        bus.cs_n = false;
        bus.r_w = false;
        bus.rs = rs;
        bus.d = value;
        for (unsigned i = 0; i < ticks; ++i) {
            step();
        }
        bus = crtc::Inputs{};
    }
};

// The registers of a standard screen (p. 35): 64 µs × 312 lines.
void standard(Bench& b) {
    b.set({{0, 63}, {1, 40}, {2, 46}, {3, 0x8E}, {4, 38}, {5, 0}, {6, 25}, {7, 30}, {9, 7}, {12, 0x30}, {13, 0}});
}

}  // namespace

TEST_CASE("CRTC bus: address and data registers") {
    Bench b;
    b.io(false, 0x25, 4, 4);  // address on 5 bits
    CHECK(b.chip.address == 5);
    b.io(true, 0xFF, 4, 4);
    CHECK(b.chip.regs[5] == 0x1F);  // R5 keeps 5 bits
    b.io(false, 12, 4, 4);
    b.io(true, 0xFF, 4, 4);
    CHECK(b.chip.regs[12] == 0x3F);

    // No write without E, with /CS high, or with R/W high (A9 = 1: &BE00,
    // &BF00).
    crtc::Reference before = b.chip;
    b.to_phase(4);
    b.bus = crtc::Inputs{};
    b.bus.cs_n = false;
    b.bus.r_w = false;
    b.bus.rs = true;
    b.bus.d = 0;
    b.step();  // E low
    b.bus.e = true;
    b.bus.cs_n = true;
    b.step();  // /CS high
    b.bus.cs_n = false;
    b.bus.r_w = true;
    b.step();  // read
    b.bus = crtc::Inputs{};
    CHECK(b.chip.regs == before.regs);

    // R16-R31 take nothing.
    b.io(false, 20, 4, 2);
    b.io(true, 0x55, 4, 2);
    CHECK(b.chip.regs == before.regs);
    b.io(false, 16, 4, 2);
    b.io(true, 0x55, 4, 2);
    CHECK(b.chip.regs[16] == 0);
}

TEST_CASE("CRTC bus: the counters take a write on the rise of CCLK") {
    // R1 written during the character C0 = 10, to end the display on C0 = 11.
    // E high before the rise (k14): taken by the fall that starts C0 = 11.
    // E high only after it: taken one µs later, too late for C0 = 11, and the
    // line has no border at all.
    struct Case {
        unsigned from;
        unsigned ticks;
        bool border_at_11;
    };
    for (const Case c : {Case{12, 2, true}, Case{5, 9, true}, Case{14, 1, true}, Case{15, 3, false}, Case{0, 3, false}}) {
        CAPTURE(c.from);
        CAPTURE(c.ticks);
        Bench b;
        standard(b);
        b.to_frame();
        b.to(1, 0, 9);
        b.io(false, 1, 5, 4);  // R1 selected during C0 = 9
        b.to(1, 0, 10);
        b.io(true, 11, c.from, c.ticks);
        const crtc::Outputs at11 = b.character();
        REQUIRE(b.chip.c0 == 11);
        CHECK(at11.dispen == !c.border_at_11);
        bool border_seen = !at11.dispen;
        for (unsigned i = 12; i <= 63; ++i) {
            border_seen = border_seen || !b.character().dispen;
        }
        CHECK(border_seen == c.border_at_11);
    }
}

TEST_CASE("CRTC standard frame: 64 µs × 312 lines (p. 35-36)") {
    Bench b;
    standard(b);
    b.to_frame();
    unsigned hsync = 0;
    unsigned vsync = 0;
    unsigned display = 0;
    unsigned characters = 0;
    bool first_vsync_ok = false;
    for (unsigned line = 0; line < 312; ++line) {
        const unsigned row = line / 8;
        for (unsigned c0 = 0; c0 < 64; ++c0) {
            const crtc::Outputs out = characters == 0 ? b.last : b.character();
            ++characters;
            REQUIRE(b.chip.c0 == c0);
            REQUIRE(b.chip.c9 == line % 8);
            REQUIRE(b.chip.c4 == row);
            CHECK(out.ra == line % 8);
            CHECK(out.ma == 0x3000 + 40 * row + c0);
            CHECK(out.hsync == (c0 >= 46 && c0 < 46 + 14));
            CHECK(out.dispen == (c0 < 40 && row < 25));
            hsync += out.hsync ? 1U : 0U;
            vsync += out.vsync ? 1U : 0U;
            display += out.dispen ? 1U : 0U;
            if (line == 30 * 8 && c0 == 0) {
                first_vsync_ok = out.vsync;
            }
            // 16 lines of VSYNC from row 30: R3h = 8 is ignored on a type 1
            // (p. 133).
            CHECK(out.vsync == (line >= 240 && line < 256));
        }
    }
    CHECK(first_vsync_ok);
    CHECK(hsync == 312 * 14);
    CHECK(vsync == 16 * 64);
    CHECK(display == 40 * 200);
    b.character();
    CHECK(b.chip.c0 == 0);
    CHECK(b.chip.c4 == 0);
    CHECK(b.chip.c9 == 0);
    // The formula of p. 35: (R0 + 1) × ((R4 + 1) × (R9 + 1) + R5) = 19968 µs.
    CHECK(b.to_frame() == 19968);
}

TEST_CASE("CRTC vertical adjustment on a type 1 (p. 82, 84-87)") {
    Bench b;
    b.set({{0, 63}, {1, 40}, {2, 50}, {3, 0x0E}, {4, 10}, {5, 16}, {6, 127}, {7, 127}, {9, 3}, {12, 0}, {13, 0}});
    b.to_frame();
    b.to(10, 3, 0);
    // The 16 lines of the table: C4 from 11, C9 0-3, C5 0-15, the pointer
    // moving on by R1 at each row.
    for (unsigned n = 0; n < 16; ++n) {
        b.run(64);
        CAPTURE(n);
        REQUIRE(b.chip.c0 == 0);
        CHECK(b.chip.adjust);
        CHECK(b.chip.c4 == 11 + n / 4);
        CHECK(b.chip.c9 == n % 4);
        CHECK(b.chip.c5 == n);
        CHECK(b.chip.vma == 40 * (11 + n / 4));
    }
    b.run(64);
    CHECK(!b.chip.adjust);
    CHECK(b.chip.c4 == 0);
    CHECK(b.chip.c9 == 0);
    CHECK(b.chip.vma == 0);
    // (R0 + 1) × ((R4 + 1) × (R9 + 1) + R5)
    CHECK(b.to_frame() == 64 * (11 * 4 + 16));
}

TEST_CASE("CRTC R9 and R4: equality only, overflow below the counter (p. 77, 96)") {
    SUBCASE("R9 set to C9: the row ends on this line") {
        Bench b;
        standard(b);
        b.to_frame();
        b.to(1, 3, 10);
        b.set({{9, 3}});
        b.run(64);
        CHECK(b.chip.c4 == 2);
        CHECK(b.chip.c9 == 0);
    }
    SUBCASE("R9 set below C9: C9 runs to 31 and wraps") {
        Bench b;
        standard(b);
        b.to_frame();
        b.to(1, 3, 10);
        b.set({{9, 1}});
        for (unsigned c9 = 4; c9 <= 31; ++c9) {
            b.run(64);
            REQUIRE(b.chip.c9 == c9);
            REQUIRE(b.chip.c4 == 1);
        }
        b.run(64);
        CHECK(b.chip.c9 == 0);
        CHECK(b.chip.c4 == 1);
        b.run(64);
        CHECK(b.chip.c9 == 1);
        b.run(64);
        CHECK(b.chip.c9 == 0);
        CHECK(b.chip.c4 == 2);
    }
    SUBCASE("R4 set below C4: C4 runs to 127 and wraps") {
        Bench b;
        standard(b);
        b.set({{9, 0}, {7, 127}});
        b.to_frame();
        b.to(5, 0, 10);
        b.set({{4, 2}});
        for (unsigned c4 = 6; c4 <= 127; ++c4) {
            b.run(64);
            REQUIRE(b.chip.c4 == c4);
        }
        b.run(64);
        CHECK(b.chip.c4 == 0);
        b.run(64 * 2);
        CHECK(b.chip.c4 == 2);
        b.run(64);
        CHECK(b.chip.c4 == 0);
    }
    SUBCASE("R4 = R9 = 0 on a first row: every line is a frame (p. 96)") {
        Bench b;
        standard(b);
        b.to_frame();
        b.set({{4, 0}, {9, 0}});
        for (unsigned line = 0; line < 4; ++line) {
            b.run(64);
            CHECK(b.chip.c4 == 0);
            CHECK(b.chip.c9 == 0);
        }
    }
}

TEST_CASE("CRTC R0: any value, R0 = 0 makes 1 µs lines (p. 115)") {
    Bench b;
    standard(b);
    b.set({{0, 0}, {9, 0}, {4, 3}});
    b.to_frame();
    for (unsigned n = 1; n <= 8; ++n) {
        b.character();
        CHECK(b.chip.c0 == 0);
        CHECK(b.chip.c4 == n % 4);
    }
}

TEST_CASE("CRTC HSYNC (p. 132, 143, 148, 152)") {
    SUBCASE("R3l = 0: no HSYNC on a type 1") {
        Bench b;
        standard(b);
        b.set({{3, 0x80}});
        b.to_frame();
        bool any = false;
        for (unsigned i = 0; i < 64 * 4; ++i) {
            any = any || b.character().hsync;
        }
        CHECK(!any);
    }
    SUBCASE("R3l = 1: one character") {
        Bench b;
        standard(b);
        b.set({{3, 1}});
        b.to_frame();
        unsigned n = 0;
        for (unsigned i = 0; i < 64; ++i) {
            const crtc::Outputs out = b.character();
            if (out.hsync) {
                ++n;
                CHECK(b.chip.c0 == 46);
            }
        }
        CHECK(n == 1);
    }
    SUBCASE("HSYNC over the end of the line") {
        Bench b;
        standard(b);
        b.set({{2, 60}, {3, 8}});
        b.to_frame();
        b.to(1, 0, 59);
        CHECK(!b.last.hsync);
        for (unsigned i = 0; i < 8; ++i) {  // C0 = 60-63, 0-3
            CHECK(b.character().hsync);
        }
        CHECK(b.chip.c0 == 3);
        CHECK(!b.character().hsync);
    }
    SUBCASE("R2 moved to C0 = R2 + R3l during HSYNC: C3l starts again") {
        Bench b;
        b.set({{0, 63}, {1, 40}, {2, 11}, {3, 10}, {4, 38}, {6, 25}, {7, 30}, {9, 7}});
        b.to_frame();
        b.to(1, 0, 14);
        CHECK(b.chip.hsync);
        b.set({{2, 21}});
        b.to(1, 0, 21);
        CHECK(b.chip.hsync);
        CHECK(b.chip.c3l == 0);
        b.to(1, 0, 30);
        CHECK(b.chip.hsync);
        b.character();
        CHECK(!b.chip.hsync);
    }
    SUBCASE("no new HSYNC while one runs") {
        Bench b;
        standard(b);
        b.set({{2, 10}, {3, 15}});
        b.to_frame();
        b.to(1, 0, 12);
        b.set({{2, 14}});
        b.to(1, 0, 14);
        CHECK(b.chip.c3l == 4);
    }
}

TEST_CASE("CRTC VSYNC (p. 169, 171)") {
    SUBCASE("R7 set to C4 in the line: VSYNC at once, 16 lines counted from this one") {
        Bench b;
        standard(b);
        b.set({{7, 127}});
        b.to_frame();
        b.to(3, 0, 0x36);
        b.set({{7, 3}});
        CHECK(b.character().vsync);
        CHECK(b.chip.c0 == 0x37);
        b.run(63 - 0x37);
        CHECK(b.chip.vsync);
        // 15 more lines.
        b.run(64 * 15);
        CHECK(b.chip.c0 == 63);
        CHECK(b.chip.vsync);
        b.character();
        CHECK(!b.chip.vsync);
    }
    SUBCASE("R4 = 0, R7 = 0: one VSYNC only, the equality never lost") {
        Bench b;
        standard(b);
        b.set({{4, 0}, {7, 0}});
        b.to_frame();
        unsigned starts = 0;
        bool was = b.chip.vsync;
        for (unsigned i = 0; i < 64 * 8 * 10; ++i) {
            const bool now = b.character().vsync;
            starts += (now && !was) ? 1U : 0U;
            was = now;
        }
        CHECK(starts <= 1);
        CHECK(!b.chip.vsync);
    }
    SUBCASE("R4 = 1, R7 = 0, R9 = 7: VSYNC again at once (endless)") {
        Bench b;
        standard(b);
        b.set({{4, 1}, {7, 0}});
        b.to_frame();
        // The first VSYNC may have started before the first frame was seen.
        b.run(64 * 16);
        unsigned low = 0;
        for (unsigned i = 0; i < 64 * 16 * 4; ++i) {
            low += b.character().vsync ? 0U : 1U;
        }
        CHECK(low == 0);
    }
    SUBCASE("R7 changed during VSYNC: no new VSYNC, none cut short") {
        Bench b;
        standard(b);
        b.to_frame();
        b.to(30, 2, 0);
        CHECK(b.chip.vsync);
        b.set({{7, 31}});
        b.to(31, 0, 0);
        CHECK(b.chip.vsync);
        CHECK(b.chip.c3h == 8);
        b.run(64 * 8 - 1);
        CHECK(b.chip.vsync);
        b.character();
        CHECK(!b.chip.vsync);
    }
}

TEST_CASE("CRTC display: R1 and R6 (p. 177-178, 184, 187, 189-192)") {
    SUBCASE("R1 = 0: no character") {
        Bench b;
        standard(b);
        b.set({{1, 0}});
        b.to_frame();
        bool any = false;
        for (unsigned i = 0; i < 64 * 16; ++i) {
            any = any || b.character().dispen;
        }
        CHECK(!any);
    }
    SUBCASE("R1 = R0: 1 µs of border on the last character") {
        Bench b;
        standard(b);
        b.set({{1, 63}});
        b.to_frame();
        for (unsigned c0 = 1; c0 < 64; ++c0) {
            CHECK(b.character().dispen == (c0 != 63));
        }
    }
    SUBCASE("R1 > R0: the first row from R12/R13, the others repeat VMA'") {
        Bench b;
        standard(b);
        b.to_frame();
        b.to(38, 7, 50);  // VMA' taken on C0 = R1 of the last line
        b.set({{1, 64}});
        b.to_frame();
        CHECK(b.chip.vma == 0x3000);
        b.to(1, 0, 0);
        const std::uint16_t row1 = b.chip.vma;
        CHECK(row1 == static_cast<std::uint16_t>(0x3000 + 40 * 38 + 40));
        for (unsigned row = 2; row < 6; ++row) {
            b.to(row, 0, 0);
            CHECK(b.chip.vma == row1);
        }
        CHECK(b.character().dispen);  // never ended by R1
    }
    SUBCASE("R6 set to C4 in the line: border at once, until the next frame") {
        Bench b;
        standard(b);
        b.to_frame();
        b.to(10, 3, 20);
        b.set({{6, 10}});
        CHECK(!b.character().dispen);
        b.set({{6, 25}});
        b.to(20, 0, 5);
        CHECK(!b.character().dispen);
        b.to_frame();
        CHECK(b.character().dispen);
    }
    SUBCASE("R6 = 0: border while it is 0, then R6 > 0 and != C4 lifts it") {
        Bench b;
        standard(b);
        b.to_frame();
        b.to(5, 0, 10);
        b.set({{6, 0}});
        CHECK(!b.character().dispen);
        b.set({{6, 25}});
        CHECK(b.character().dispen);
    }
}

TEST_CASE("CRTC type 1: R12/R13 taken at each line while C4 = 0 (p. 242)") {
    Bench b;
    standard(b);
    b.to_frame();
    b.to(0, 3, 30);
    b.set({{12, 0x10}, {13, 0x80}});
    b.to(0, 4, 0);
    CHECK(b.chip.vma == 0x1080);
    // On C4 = 1 the row comes from VMA' (taken at C0 = R1, C9 = R9).
    b.to(0, 7, 50);
    b.set({{12, 0x20}});
    b.to(1, 0, 0);
    CHECK(b.chip.vma == 0x1080 + 40);
    b.to(1, 1, 0);
    CHECK(b.chip.vma == 0x1080 + 40);
}

TEST_CASE("CRTC RESET holds the counters, keeps the registers") {
    Bench b;
    standard(b);
    b.to_frame();
    b.to(3, 2, 20);
    b.bus.reset_n = false;
    b.run(3);
    CHECK(b.chip.c0 == 0);
    CHECK(b.chip.c4 == 0);
    CHECK(b.chip.c9 == 0);
    CHECK(b.chip.regs[0] == 63);
    b.bus.reset_n = true;
    b.character();
    CHECK(b.chip.c0 == 1);
}
