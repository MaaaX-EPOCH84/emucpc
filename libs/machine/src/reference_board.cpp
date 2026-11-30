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

// The reference board: see reference_board.hpp.
#include <emucpc/machine/reference_board.hpp>

#include <emucpc/z80/step.hpp>

namespace emucpc::machine {

namespace {

constexpr bool bit(unsigned value, unsigned n) noexcept { return ((value >> n) & 1U) != 0; }

// The address of a video byte: MA13-12, RA2-0, MA9-0, then CCLK as bit 0
// (the even byte while CCLK is low, k12-k13; the odd one while it is high,
// k0-k2).
constexpr std::uint16_t video_address(const chips::crtc::Outputs& o, bool cclk) noexcept {
    const unsigned ma = o.ma;
    const unsigned ra = o.ra;
    return static_cast<std::uint16_t>((((ma >> 12U) & 3U) << 14U) | ((ra & 7U) << 11U) | ((ma & 0x3FFU) << 1U) |
                                      (cclk ? 1U : 0U));
}

// What one tick did to the RAM and the data bus.
struct TickResult {
    bool write = false;  // a write strobe
    std::uint16_t write_address = 0;
    std::uint8_t write_value = 0;
    bool cpu_cas = false;  // a CAS fell with the Z80 address on the multiplexer
    std::uint16_t cpu_address = 0;
};

// One tick of the gate array and the CRTC. `driven` is the byte the Z80
// puts on its data bus, if it drives it.
TickResult step_tick(VideoDomain& v, const Ram& ram, const z80::Pins& p, std::optional<std::uint8_t> driven,
                     Faults& faults) noexcept {
    const std::uint8_t z80_bus = driven.value_or(open_bus);
    const bool reset_n = v.next >= power_on_reset_ticks;
    const bool cclk = v.ga.cclk_level();
    const bool cpu_n = v.ga.cpu_n_level();
    const bool e244_n = v.ga.e244_n_level(!p.iorq);

    chips::crtc::Inputs ci;
    ci.reset_n = reset_n;
    ci.cclk = cclk;
    ci.e = p.iorq && (p.rd || p.wr);
    ci.cs_n = bit(p.address, 14);
    ci.rs = bit(p.address, 8);
    ci.r_w = bit(p.address, 9);
    ci.d = z80_bus;
    v.crtc_out = v.crtc.step(ci);

    // The RAM outputs: valid from the tick after CAS fell to the tick it rises.
    const std::uint8_t ram_bus = v.cas_n ? open_bus : ram[v.ram_address];

    chips::ga::Inputs gi;
    gi.reset_n = reset_n;
    gi.a15 = bit(p.address, 15);
    gi.a14 = bit(p.address, 14);
    gi.d = e244_n ? ram_bus : z80_bus;
    gi.mreq_n = !p.mreq;
    gi.m1_n = !p.m1;
    gi.rd_n = !p.rd;
    gi.iorq_n = !p.iorq;
    gi.hsync = v.crtc_out.hsync;
    gi.vsync = v.crtc_out.vsync;
    gi.dispen = v.crtc_out.dispen;
    v.ga_out = v.ga.step(gi);
    if (v.ga_out.cclk != cclk || v.ga_out.cpu_n != cpu_n || v.ga_out.e244_n != e244_n) {
        ++faults.prediction_mismatches;
    }

    TickResult r;
    const std::uint16_t multiplexed = cpu_n ? video_address(v.crtc_out, cclk) : p.address;
    const bool cas_fell = v.cas_n && !v.ga_out.cas_n;
    if (cas_fell) {
        v.ram_address = multiplexed;
        r.cpu_cas = !cpu_n;
        r.cpu_address = multiplexed;
    }
    if (!v.ga_out.cas_n && !v.ga_out.mwe_n && (cas_fell || v.mwe_n)) {
        r.write = true;
        r.write_address = v.ram_address;
        r.write_value = z80_bus;
    }
    v.cas_n = v.ga_out.cas_n;
    v.mwe_n = v.ga_out.mwe_n;
    ++v.next;
    return r;
}

}  // namespace

void ReferenceBoard::step(const z80::Pins& pins, std::optional<std::uint8_t> driven, Access* access) noexcept {
    const bool z80_writes = driven.has_value() && pins.mreq;
    const TickResult r = step_tick(video, ram, pins, driven, faults);
    if (r.write) {
        if (!z80_writes) {
            ++faults.stray_writes;
        }
        ram[r.write_address] = r.write_value;
    }
    if (access != nullptr) {
        if (r.cpu_cas && !r.write) {
            access->cas = true;
            access->byte = ram[r.cpu_address];
        }
        if (!video.ga_out.romen_n) {
            access->rom = true;
        }
    }
    int_history_ = (int_history_ << 1U) | (video.ga_out.int_n ? 0U : 1U);

    // Answers of ready() about the edge that ends this tick.
    std::uint8_t kept = 0;
    for (std::uint8_t i = 0; i < answer_count_; ++i) {
        const Answer a = answers_[i];
        if (a.tick == video.next) {
            if (a.ready != video.ga_out.ready) {
                ++faults.ready_mismatches;
            }
        } else if (a.tick < video.next) {
            ++faults.unchecked_answers;
        } else {
            answers_[kept++] = a;
        }
    }
    answer_count_ = kept;
    ahead_valid_ = false;
}

void ReferenceBoard::run_idle(z80::Tick to) noexcept {
    z80::Pins idle;
    idle.address = held;
    while (video.next < to.value) {
        step(idle, std::nullopt, nullptr);
    }
}

ReferenceBoard::Access ReferenceBoard::run(const z80::Cycle& c, std::optional<std::uint8_t> driven) noexcept {
    run_idle(c.t1);
    Access access;
    for (std::uint64_t t = c.t1.value; t < c.end.value; ++t) {
        const bool clock_was_low = video.ga_out.phi_n;
        step(z80::pins_at(c, z80::Tick{t}), driven, &access);
        if (t == c.t1.value && !(clock_was_low && !video.ga_out.phi_n)) {
            ++faults.clock_mismatches;
        }
    }
    held = z80::held_address(c);
    faults.unchecked_answers += answer_count_;
    answer_count_ = 0;
    return access;
}

std::uint8_t ReferenceBoard::memory_read(const z80::Cycle& c) noexcept {
    const Access a = run(c, std::nullopt);
    if (a.rom) {
        return open_bus;  // no ROM fitted
    }
    if (!a.cas) {
        ++faults.reads_without_cas;
        return open_bus;
    }
    return a.byte;
}

bool ReferenceBoard::ready(z80::Tick t) noexcept {
    // WAIT is sampled on an edge: the level of READY in the tick before it.
    if (t.value <= video.next) {
        ++faults.late_queries;
        return true;
    }
    if (!ahead_valid_ || ahead_.next > t.value) {
        ahead_ = video;
        ahead_valid_ = true;
    }
    z80::Pins idle;
    idle.address = held;
    Faults ignored;
    while (ahead_.next < t.value) {
        static_cast<void>(step_tick(ahead_, ram, idle, std::nullopt, ignored));
    }
    const bool level = ahead_.ga_out.ready;
    if (answer_count_ < answers_.size()) {
        answers_[answer_count_++] = Answer{t.value, level};
    } else {
        ++faults.unchecked_answers;
    }
    return level;
}

std::uint8_t ReferenceBoard::fetch(const z80::Cycle& c, std::uint16_t) noexcept { return memory_read(c); }

std::uint8_t ReferenceBoard::read(const z80::Cycle& c, std::uint16_t) noexcept { return memory_read(c); }

void ReferenceBoard::write(const z80::Cycle& c, std::uint16_t, std::uint8_t value) noexcept {
    static_cast<void>(run(c, value));
}

std::uint8_t ReferenceBoard::io_read(const z80::Cycle& c, std::uint16_t) noexcept {
    static_cast<void>(run(c, std::nullopt));
    return open_bus;  // no chip of this board answers a read
}

void ReferenceBoard::io_write(const z80::Cycle& c, std::uint16_t, std::uint8_t value) noexcept {
    static_cast<void>(run(c, value));
}

std::uint8_t ReferenceBoard::int_ack(const z80::Cycle& c) noexcept {
    static_cast<void>(run(c, std::nullopt));
    ++int_acks;
    last_int_ack = c.t1;
    return open_bus;
}

bool ReferenceBoard::int_line(z80::Tick t) noexcept {
    // Sampled on the rising edge that starts tick t: the level in tick t - 1.
    run_idle(t);
    const std::uint64_t age = video.next - t.value;
    if (t.value == 0 || age >= 64) {
        ++faults.late_queries;
        return false;
    }
    return ((int_history_ >> age) & 1U) != 0;
}

void ReferenceMachine::step() noexcept { cpu.step(board); }

}  // namespace emucpc::machine

namespace emucpc::z80 {

template void Cpu::step<machine::ReferenceBoard>(machine::ReferenceBoard&) noexcept;

}  // namespace emucpc::z80
