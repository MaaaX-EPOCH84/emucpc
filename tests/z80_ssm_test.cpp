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

// Z80: detection of the SSM codes (ScreenShot Management v1.2, Longshot),
// ED LL ED HH, on a flat bus that listens.

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include <doctest/doctest.h>

#include <emucpc/z80/flat_bus.hpp>
#include <emucpc/z80/step.hpp>

namespace {

using emucpc::z80::Cpu;
using emucpc::z80::FlatBus;
using emucpc::z80::SsmListener;
using emucpc::z80::SsmMatch;
using emucpc::z80::Tick;
using emucpc::z80::ticks_per_t;

struct Code {
    std::uint16_t code = 0;
    Tick at;

    friend bool operator==(const Code&, const Code&) = default;
};

struct ListeningBus : FlatBus {
    std::vector<Code> codes;

    void ssm(std::uint16_t code, Tick at) { codes.push_back(Code{code, at}); }
};

static_assert(SsmListener<ListeningBus>);
static_assert(!SsmListener<FlatBus>);

template <class B>
struct Machine {
    Cpu cpu;
    B bus;

    void load(std::uint16_t address, std::initializer_list<std::uint8_t> bytes) {
        for (const std::uint8_t b : bytes) {
            bus.memory[address++] = b;
        }
    }

    void steps(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            cpu.step(bus);
        }
    }
};

// The codes heard while running `code` from 0 for `n` steps.
std::vector<std::uint16_t> heard(std::initializer_list<std::uint8_t> code, unsigned n,
                                 SsmMatch match = SsmMatch::strict) {
    Machine<ListeningBus> m;
    m.cpu.ssm_match = match;
    m.load(0, code);
    m.steps(n);
    std::vector<std::uint16_t> out;
    for (const Code& c : m.bus.codes) {
        out.push_back(c.code);
    }
    return out;
}

bool ssm_byte(unsigned b) {
    return b <= 0x3F || (b >= 0x7F && b <= 0x9F) || (b >= 0xA4 && b <= 0xA7) ||
           (b >= 0xAC && b <= 0xAF) || (b >= 0xB4 && b <= 0xB7) || (b >= 0xBC && b <= 0xBF) ||
           b >= 0xC0;
}

using Codes = std::vector<std::uint16_t>;

}  // namespace

TEST_CASE("SSM: ED LL ED HH gives HH*256+LL at the end of ED HH") {
    Machine<ListeningBus> m;
    m.load(0, {0xED, 0x01, 0xED, 0x02});
    m.steps(2);
    REQUIRE(m.bus.codes.size() == 1);
    CHECK(m.bus.codes[0] == Code{0x0201, Tick{16 * ticks_per_t}});
    CHECK(m.cpu.now == Tick{16 * ticks_per_t});
    CHECK_FALSE(m.cpu.ssm_armed);
}

TEST_CASE("SSM: example of the standard, another opcode between the halves, no overlap") {
    // ED 3F 00 ED 3E ED 3D: the 00 breaks the first attempt.
    CHECK(heard({0xED, 0x3F, 0x00, 0xED, 0x3E, 0xED, 0x3D}, 4) == Codes{0x3D3E});
    CHECK(heard({0xED, 0x01, 0x00, 0xED, 0x02}, 3).empty());
    CHECK(heard({0xED, 0x01, 0xED, 0x02, 0xED, 0x03, 0xED, 0x04}, 4) == Codes{0x0201, 0x0403});
    CHECK(heard({0xED, 0x01, 0xED, 0x02, 0xED, 0x03}, 3) == Codes{0x0201});
    // ED 77 is no SSM byte: ED 01 ED 77 ED 02 ED 03 gives 0302 only.
    CHECK(heard({0xED, 0x01, 0xED, 0x77, 0xED, 0x02, 0xED, 0x03}, 4) == Codes{0x0302});
    // The reserved codes are emitted as they are.
    CHECK(heard({0xED, 0xFE, 0xED, 0xFF, 0xED, 0x00, 0xED, 0x00}, 4) == Codes{0xFFFE, 0x0000});
}

TEST_CASE("SSM: the 177 bytes accepted as LL and as HH, ED 77 refused") {
    std::size_t as_low = 0;
    std::size_t as_high = 0;
    for (unsigned b = 0; b < 256; ++b) {
        const auto v = static_cast<std::uint8_t>(b);
        // BC = 1 ends the repeated block instructions; other side effects do
        // not matter, the codes heard do.
        Machine<ListeningBus> lo;
        lo.cpu.set_bc(1);
        lo.load(0, {0xED, v, 0xED, 0x01});
        lo.steps(2);
        Machine<ListeningBus> hi;
        hi.cpu.set_bc(1);
        hi.load(0, {0xED, 0x01, 0xED, v});
        hi.steps(2);
        CAPTURE(b);
        CHECK((lo.bus.codes == std::vector<Code>{Code{static_cast<std::uint16_t>(0x0100 | b), Tick{64}}}) ==
              ssm_byte(b));
        CHECK((hi.bus.codes == std::vector<Code>{Code{static_cast<std::uint16_t>((b << 8) | 0x01), Tick{64}}}) ==
              ssm_byte(b));
        as_low += lo.bus.codes.size();
        as_high += hi.bus.codes.size();
    }
    CHECK(as_low == 177);
    CHECK(as_high == 177);
    CHECK_FALSE(ssm_byte(0x77));
}

TEST_CASE("SSM: prefixes") {
    // DD before the first half: the four bytes stay consecutive.
    CHECK(heard({0xDD, 0xED, 0x01, 0xED, 0x02}, 2) == Codes{0x0201});
    CHECK(heard({0xFD, 0xED, 0x01, 0xED, 0x02}, 2) == Codes{0x0201});
    // DD between the halves breaks the sequence; ED 02 becomes a new LL.
    CHECK(heard({0xED, 0x01, 0xDD, 0xED, 0x02, 0xED, 0x03}, 3) == Codes{0x0302});
}

TEST_CASE("SSM: an interrupt between the halves breaks the code, unless matching by address") {
    // IM 1, INT active at the end of ED 01 only; the routine at 0038h is
    // EI; RET, and returns to ED 02.
    for (const SsmMatch match : {SsmMatch::strict, SsmMatch::address}) {
        Machine<ListeningBus> m;
        m.cpu.ssm_match = match;
        m.cpu.im = 1;
        m.cpu.iff1 = m.cpu.iff2 = true;
        m.cpu.sp = 0x8000;
        m.bus.int_from = Tick{0};
        m.bus.int_until = Tick{8 * ticks_per_t};  // sampled at tick 28, not after
        m.load(0, {0xED, 0x01, 0xED, 0x02, 0xED, 0x03, 0xED, 0x04});
        m.load(0x38, {0xFB, 0xC9});
        m.steps(4);  // ED 01, interrupt, EI, RET
        CHECK(m.cpu.pc == 2);
        m.steps(3);
        std::vector<std::uint16_t> codes;
        for (const Code& c : m.bus.codes) {
            codes.push_back(c.code);
        }
        CAPTURE(static_cast<int>(match));
        if (match == SsmMatch::strict) {
            CHECK(codes == Codes{0x0302});
        } else {
            CHECK(codes == Codes{0x0201, 0x0403});
        }
    }
}

TEST_CASE("SSM: detection changes neither the cycles nor the CPU, and reset forgets a pending half") {
    const std::initializer_list<std::uint8_t> code = {0xED, 0x01, 0xED, 0x02, 0xED, 0x7F, 0x00,
                                                      0xED, 0xFE, 0xED, 0xFF, 0xED, 0x10};
    Machine<FlatBus> plain;
    Machine<ListeningBus> heard_by;
    plain.bus.record_cycles = heard_by.bus.record_cycles = true;
    plain.bus.wait_from = heard_by.bus.wait_from = Tick{20};
    plain.bus.wait_until = heard_by.bus.wait_until = Tick{60};
    plain.load(0, code);
    heard_by.load(0, code);
    plain.steps(7);
    heard_by.steps(7);
    CHECK(heard_by.bus.codes.size() == 2);
    REQUIRE(plain.bus.cycles.size() == heard_by.bus.cycles.size());
    for (std::size_t k = 0; k < plain.bus.cycles.size(); ++k) {
        CHECK(plain.bus.cycles[k] == heard_by.bus.cycles[k]);
    }
    // Same CPU, SSM state aside.
    Cpu a = plain.cpu;
    Cpu b = heard_by.cpu;
    CHECK(b.ssm_armed);  // ED 10 waits for its HH
    b.ssm_armed = false;
    b.ssm_low = 0;
    b.ssm_next = 0;
    b.ssm_end = Tick{};
    CHECK(a == b);

    heard_by.cpu.ssm_match = SsmMatch::address;
    heard_by.cpu.reset();
    CHECK_FALSE(heard_by.cpu.ssm_armed);
    CHECK(heard_by.cpu.ssm_match == SsmMatch::address);
}
