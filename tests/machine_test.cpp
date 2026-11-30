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

// The reference board: the Z80 coupled to the reference gate array and CRTC
// through READY, the RAM, the ports, the interrupt, the video fetch.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <emucpc/machine/reference_board.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

namespace machine = emucpc::machine;
namespace z80 = emucpc::z80;

static_assert(std::is_copy_constructible_v<machine::ReferenceMachine>);

constexpr std::uint64_t us = 16;  // ticks per µs

// Writes code into the RAM, from `at` on.
struct Code {
    machine::Ram& ram;
    std::uint16_t at;

    Code& operator()(std::initializer_list<std::uint8_t> bytes) {
        for (const std::uint8_t b : bytes) {
            ram[at++] = b;
        }
        return *this;
    }
    // LD BC,port; OUT (C),C
    Code& out(std::uint16_t port) {
        return (*this)({0x01, static_cast<std::uint8_t>(port), static_cast<std::uint8_t>(port >> 8U), 0xED, 0x49});
    }
    Code& crtc(std::uint8_t reg, std::uint8_t value) {
        out(static_cast<std::uint16_t>(0xBC00U | reg));
        return out(static_cast<std::uint16_t>(0xBD00U | value));
    }
};

// A standard frame: 64 µs × 312 lines, 40 characters, screen at C000h.
constexpr std::array<std::pair<std::uint8_t, std::uint8_t>, 12> standard_crtc{{
    {0, 63}, {1, 40}, {2, 46}, {3, 0x8E}, {4, 38}, {5, 0}, {6, 25}, {7, 30}, {8, 0}, {9, 7}, {12, 0x30}, {13, 0},
}};

// The machine with code at 4000h: the ROMs are switched off first (mode
// 0), since none is fitted and the gate array enables both at power-on.
struct Rig {
    machine::ReferenceMachine m;
    Code code{m.board.ram, 0x4000};

    Rig() {
        m.cpu.pc = 0x4000;
        code.out(0x7F8C);
    }
    void standard_frame() {
        for (const auto& [reg, value] : standard_crtc) {
            code.crtc(reg, value);
        }
    }
    // Runs until PC reaches `pc`.
    void run_to(std::uint16_t pc, int max_steps = 100000) {
        for (int i = 0; i < max_steps && m.cpu.pc != pc; ++i) {
            m.step();
        }
        REQUIRE(m.cpu.pc == pc);
    }
};

}  // namespace

TEST_CASE("the Z80 runs on the gate array's clock; a NOP lasts 1 µs, OUT (C),r 4 µs") {
    Rig r;
    const std::uint16_t nops = r.code.at;
    for (int i = 0; i < 32; ++i) {
        r.code({0x00});
    }
    r.code.out(0x7F10);  // LD BC,7F10h; OUT (C),C
    r.run_to(nops);
    r.m.step();  // the first NOP may wait for its µs
    for (int i = 1; i < 32; ++i) {
        const z80::Tick before = r.m.cpu.now;
        r.m.step();
        CHECK(r.m.cpu.now.value - before.value == us);
        CHECK(before.value % us == r.m.cpu.now.value % us);
    }
    r.m.step();  // LD BC,nn: 3 µs
    const z80::Tick before = r.m.cpu.now;
    r.m.step();
    CHECK(r.m.cpu.now.value - before.value == 4 * us);
    CHECK(r.m.cpu.now.value % 4 == machine::first_t1 % 4);
    CHECK(r.m.board.faults.total() == 0);
}

TEST_CASE("no ROM is fitted: under an enabled ROM the Z80 reads FFh, and the RAM once it is off") {
    machine::ReferenceMachine m;
    m.cpu.pc = 0x4000;
    m.board.ram[0x0000] = 0x12;
    m.board.ram[0xC000] = 0x34;
    Code c{m.board.ram, 0x4000};
    c({0x3A, 0x00, 0x00, 0x32, 0x00, 0x80});  // LD A,(0000h); LD (8000h),A
    c({0x3A, 0x00, 0xC0, 0x32, 0x01, 0x80});  // LD A,(C000h); LD (8001h),A
    c.out(0x7F8C);
    c({0x3A, 0x00, 0x00, 0x57});  // LD A,(0000h); LD D,A
    c({0x3A, 0x00, 0xC0, 0x5F});  // LD A,(C000h); LD E,A
    for (int i = 0; i < 10; ++i) {
        m.step();
    }
    CHECK(m.board.ram[0x8000] == 0xFF);
    CHECK(m.board.ram[0x8001] == 0xFF);
    CHECK(m.cpu.d == 0x12);
    CHECK(m.cpu.e == 0x34);
    CHECK(m.board.faults.total() == 0);
}

TEST_CASE("the Z80 writes the RAM through the strobes of the gate array, and reads it back") {
    Rig r;
    r.code({0x21, 0x00, 0x80});  // LD HL,8000h
    r.code({0x36, 0x5A});        // LD (HL),5Ah
    r.code({0x23, 0x77});        // INC HL; LD (HL),A
    r.code({0x2B, 0x7E});        // DEC HL; LD A,(HL)
    r.code({0xE5});              // PUSH HL
    const std::uint16_t end = r.code.at;
    r.m.cpu.a = 0xA5;
    r.m.cpu.sp = 0x9000;
    r.run_to(end);
    r.m.step();
    CHECK(r.m.board.ram[0x8000] == 0x5A);
    CHECK(r.m.board.ram[0x8001] == 0xA5);
    CHECK(r.m.cpu.a == 0x5A);
    CHECK(r.m.board.ram[0x8FFF] == 0x80);
    CHECK(r.m.board.ram[0x8FFE] == 0x00);
    CHECK(r.m.board.faults.total() == 0);
}

TEST_CASE("gate array registers: pen, colour, border, mode, by OUT to 7Fxx") {
    Rig r;
    r.code.out(0x7F03).out(0x7F55);  // pen 3, colour 15h
    r.code.out(0x7F10).out(0x7F4B);  // border, colour 0Bh
    r.code.out(0x7F8D);              // mode 1, ROMs off
    const std::uint16_t end = r.code.at;
    r.code({0x00});
    r.run_to(end);
    const auto& ga = r.m.board.video.ga;
    CHECK(ga.ink[3] == 0x15);
    CHECK(ga.border == 0x0B);
    CHECK(ga.mode == 1);
    CHECK(ga.lower_rom_off);
    CHECK(ga.upper_rom_off);
    CHECK(r.m.board.faults.total() == 0);
}

TEST_CASE("CRTC registers: written by OUT, and by IN with A9 = 0, which puts FFh on the floating bus") {
    Rig r;
    r.code.crtc(1, 0x28);
    r.code.out(0xBC02);
    r.code({0x3E, 0xBD, 0xDB, 0xFF});  // LD A,BDh; IN A,(FFh): port BDFFh, A9 = 0, RS = 1
    r.code({0x5F});                    // LD E,A
    r.code.out(0xBC03);
    r.code({0x01, 0x00, 0xBD, 0xED, 0x50});  // LD BC,BD00h; IN D,(C)
    const std::uint16_t end = r.code.at;
    r.code({0x00});
    r.run_to(end);
    const auto& crtc = r.m.board.video.crtc;
    CHECK(crtc.regs[1] == 0x28);
    CHECK(crtc.regs[2] == machine::open_bus);
    CHECK(crtc.regs[3] == machine::open_bus);
    CHECK(crtc.address == 3);
    CHECK(r.m.cpu.e == machine::open_bus);  // IN reads the floating bus
    CHECK(r.m.cpu.d == machine::open_bus);
    CHECK(r.m.board.faults.total() == 0);
}

TEST_CASE("interrupts: one every 52 lines, six per frame of 312 lines, acknowledged by the Z80") {
    Rig r;
    r.standard_frame();
    r.code({0xED, 0x56, 0xFB});  // IM 1; EI
    const std::uint16_t halt = r.code.at;
    r.code({0x76, 0x18, 0xFD});  // HALT; JR halt
    Code handler{r.m.board.ram, 0x0038};
    handler({0xFB, 0xC9});  // EI; RET
    r.run_to(halt);
    std::vector<std::uint64_t> acks;
    std::uint64_t seen = r.m.board.int_acks;
    while (acks.size() < 26 && r.m.cpu.now.value < 400 * 64 * 312 * us) {
        r.m.step();
        if (r.m.board.int_acks != seen) {
            seen = r.m.board.int_acks;
            acks.push_back(r.m.board.last_int_ack.value);
        }
    }
    REQUIRE(acks.size() == 26);
    // Past the first frame, the counter is in step with VSYNC.
    for (std::size_t i = 8; i + 1 < acks.size(); ++i) {
        CAPTURE(i);
        CHECK(acks[i + 1] - acks[i] == 52 * 64 * us);
    }
    for (std::size_t i = 8; i + 6 < acks.size(); ++i) {
        CHECK(acks[i + 6] - acks[i] == 312 * 64 * us);
    }
    CHECK(r.m.board.faults.total() == 0);
}

TEST_CASE("video: the gate array shows the RAM at the CRTC address, even byte then odd, bit 7 first in mode 2") {
    Rig r;
    r.standard_frame();
    r.code.out(0x7F00).out(0x7F54);  // pen 0: colour 14h
    r.code.out(0x7F01).out(0x7F4B);  // pen 1: colour 0Bh
    r.code.out(0x7F8E);              // mode 2, ROMs off
    const std::uint16_t end = r.code.at;
    r.code({0x18, 0xFE});  // JR $
    machine::Ram& ram = r.m.board.ram;
    for (unsigned i = 0; i < 0x4000; ++i) {
        ram[0xC000 + i] = static_cast<std::uint8_t>(i * 37U + 5U);
    }
    r.run_to(end);
    // The bus left idle from here: the video path does not depend on the Z80.
    machine::ReferenceBoard& b = r.m.board;
    b.run_idle(z80::Tick{b.video.next + 2 * 312 * 64 * us});  // past the blanking that follows power-on
    while (!(b.video.crtc_out.ma == 0x3000 && b.video.crtc_out.ra == 0 && b.video.crtc_out.dispen)) {
        b.run_idle(z80::Tick{b.video.next + 1});
    }
    std::vector<int> pixels;  // 1 for pen 1, 0 for pen 0, -1 otherwise
    for (std::uint64_t t = 0; t < 64 * us; ++t) {
        b.run_idle(z80::Tick{b.video.next + 1});
        const std::uint8_t c = b.video.ga_out.colour;
        pixels.push_back(c == 0x0B ? 1 : (c == 0x14 ? 0 : -1));
    }
    std::vector<int> expected;
    for (unsigned i = 0; i < 80; ++i) {
        const unsigned byte = ram[0xC000 + i];
        for (int bit = 7; bit >= 0; --bit) {
            expected.push_back(static_cast<int>((byte >> static_cast<unsigned>(bit)) & 1U));
        }
    }
    std::size_t found = pixels.size();
    for (std::size_t start = 0; start + expected.size() <= pixels.size() && found == pixels.size(); ++start) {
        if (std::equal(expected.begin(), expected.end(), pixels.begin() + static_cast<std::ptrdiff_t>(start))) {
            found = start;
        }
    }
    CHECK(found < 2 * us);  // the line starts within the first 2 µs after DISPEN is seen
    CHECK(b.faults.total() == 0);
}

TEST_CASE("random code: the board finds no fault, and a copy runs the same") {
    for (std::uint64_t seed = 1; seed <= 2; ++seed) {
        CAPTURE(seed);
        Rig r;
        r.standard_frame();
        std::mt19937_64 rng(seed);
        for (unsigned a = r.code.at; a < 0x10000; ++a) {
            r.m.board.ram[a] = static_cast<std::uint8_t>(rng());
        }
        for (unsigned a = 0; a < 0x4000; ++a) {
            r.m.board.ram[a] = static_cast<std::uint8_t>(rng());
        }
        machine::ReferenceMachine copy = r.m;
        for (int i = 0; i < 20000; ++i) {
            r.m.step();
            copy.step();
        }
        CHECK(r.m.board.faults.total() == 0);
        CHECK(r.m == copy);
    }
}
