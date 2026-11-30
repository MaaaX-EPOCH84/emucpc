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

// The reference board: the Z80, the reference 40010 gate array, the
// reference CRTC and 64 KB of RAM, wired as on the CPC 6128 schematic
// (service manual, "CPC6128 CPU circuit diagram"), with no ROM fitted and
// no other chip. The gate array and the CRTC are stepped once per tick,
// with the levels of the Z80 pins rebuilt from its machine cycles
// (<emucpc/z80/pins.hpp>); it is the board the fast model is checked
// against (step E3).
//
// Wiring, tick by tick:
// - Z80 clock and WAIT: the Z80 runs on the gate array's clock (a T state
//   starts on phases k1, k5, k9, k13) and samples READY on its WAIT pin.
// - CRTC: CLK = CCLK, E = NAND(/IORD, /IOWR), /CS = A14, RS = A8,
//   R/W = A9, D = the Z80 data bus. Its HSYNC, VSYNC and DISPEN reach the
//   gate array in the same tick (they change on the fall of CCLK, at the
//   start of k3).
// - RAM: 4164 DRAMs. Address multiplexer: the Z80 address while CPU_N is
//   low, else the video address MA13-12, RA2-0, MA9-0 and CCLK as bit 0.
//   The column is latched when CAS falls; a write is strobed when CAS and
//   MWE are both low (the later of the two edges); MWE goes straight to /WE
//   and the data inputs are the Z80 data bus. The data outputs drive the
//   RAM data bus from the tick after CAS falls to the tick where it rises
//   (access time, then hold), and float otherwise.
// - Gate array data inputs: the RAM data bus, onto which the 74LS244
//   buffer puts the Z80 data bus while 244EN is low.
// - A bus that nobody drives reads open_bus (FFh): a read of the gate
//   array or of a port with no chip, the CRTC on an IN with A9 = 0, the
//   byte of an interrupt acknowledge, a read of a ROM that is not fitted.
//
// How the board follows the Z80, which hands it whole machine cycles:
// - At each WAIT sampling edge, ready(t) steps a copy of the gate array
//   and the CRTC up to the edge with the bus idle, since the kind, the
//   address and the data of the cycle are not known yet; READY depends on
//   the sequencer only. The answer is kept.
// - At the access (fetch, read, write, io_read, io_write, int_ack), the
//   cycle is known: the real gate array and CRTC are stepped from the last
//   tick stepped to the end of the cycle, with the true pins and data, and
//   every answer given by ready() is checked against the real READY.
// - Internal T states are stepped with the bus idle, the address held.
//
// Every disagreement found by these checks is counted in `faults`, which
// stays at zero on a sound board.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include <emucpc/chips/crtc/reference.hpp>
#include <emucpc/chips/ga/reference.hpp>
#include <emucpc/z80/cpu.hpp>
#include <emucpc/z80/pins.hpp>

namespace emucpc::machine {

// The level a data bus that nobody drives reads.
inline constexpr std::uint8_t open_bus = 0xFF;

// Power-on: RESET is held low for the first 4 µs (on the machine it lasts
// milliseconds; what matters here is that it ends on a known phase). It
// sets the latches the gate array needs to give the Z80 a CAS (u708) and
// to clock it. The sequencer starts in k0 and keeps counting; the first T1
// is the next rise of the Z80 clock, at the start of k1.
inline constexpr std::uint64_t power_on_reset_ticks = std::uint64_t{4} * 16;
inline constexpr std::uint64_t first_t1 = power_on_reset_ticks + 1;

using Ram = std::array<std::uint8_t, 0x10000>;

// The chips stepped once per tick, and the RAM's view of its strobes.
struct VideoDomain {
    chips::ga::Reference ga;
    chips::crtc::Reference crtc;
    chips::ga::Outputs ga_out{};  // levels at the end of the last tick stepped
    chips::crtc::Outputs crtc_out{};
    std::uint64_t next = 0;        // the tick stepped next
    std::uint16_t ram_address = 0;  // latched by the RAM when CAS last fell
    bool cas_n = true;  // CAS and MWE in the last tick stepped
    bool mwe_n = true;

    friend bool operator==(const VideoDomain&, const VideoDomain&) = default;
};

// What the board finds wrong while it runs; all zero on a sound board.
struct Faults {
    std::uint64_t ready_mismatches = 0;    // an answer of ready() that the real READY contradicts
    std::uint64_t unchecked_answers = 0;   // an answer never checked (no room, or no cycle came)
    std::uint64_t late_queries = 0;        // ready() or int_line() asked about a tick already stepped
    std::uint64_t clock_mismatches = 0;    // a cycle that does not start on a rising edge of the Z80 clock
    std::uint64_t prediction_mismatches = 0;  // CCLK, CPU_N or 244EN not as read before the step
    std::uint64_t stray_writes = 0;        // a RAM write strobe outside a Z80 memory write
    std::uint64_t reads_without_cas = 0;   // a Z80 memory read that got no CAS of its own

    [[nodiscard]] constexpr std::uint64_t total() const noexcept {
        return ready_mismatches + unchecked_answers + late_queries + clock_mismatches + prediction_mismatches +
               stray_writes + reads_without_cas;
    }

    friend constexpr bool operator==(const Faults&, const Faults&) = default;
};

class ReferenceBoard {
public:
    Ram ram{};
    VideoDomain video;
    std::uint16_t held = 0;  // address left on the Z80 bus between cycles
    Faults faults;
    std::uint64_t int_acks = 0;
    z80::Tick last_int_ack{};  // T1 of the last interrupt acknowledge

    // The Bus concept of the Z80.
    bool ready(z80::Tick t) noexcept;
    std::uint8_t fetch(const z80::Cycle& c, std::uint16_t address) noexcept;
    std::uint8_t read(const z80::Cycle& c, std::uint16_t address) noexcept;
    void write(const z80::Cycle& c, std::uint16_t address, std::uint8_t value) noexcept;
    std::uint8_t io_read(const z80::Cycle& c, std::uint16_t port) noexcept;
    void io_write(const z80::Cycle& c, std::uint16_t port, std::uint8_t value) noexcept;
    std::uint8_t int_ack(const z80::Cycle& c) noexcept;
    bool int_line(z80::Tick t) noexcept;
    bool nmi_edge(z80::Tick) noexcept { return false; }

    // Steps the board with the Z80 bus idle (no cycle in flight) until
    // `to` is the next tick.
    void run_idle(z80::Tick to) noexcept;

    friend bool operator==(const ReferenceBoard&, const ReferenceBoard&) = default;

private:
    struct Answer {
        std::uint64_t tick = 0;
        bool ready = false;

        friend constexpr bool operator==(const Answer&, const Answer&) = default;
    };

    // What a memory read cycle saw: its CAS, and the byte the RAM gave.
    struct Access {
        bool cas = false;
        bool rom = false;
        std::uint8_t byte = open_bus;

        friend constexpr bool operator==(const Access&, const Access&) = default;
    };

    VideoDomain ahead_;  // the copy stepped by ready()
    bool ahead_valid_ = false;
    std::array<Answer, 8> answers_{};
    std::uint8_t answer_count_ = 0;
    std::uint64_t int_history_ = 0;  // INT active, bit n for the tick next - 1 - n

    void step(const z80::Pins& pins, std::optional<std::uint8_t> driven, Access* access) noexcept;
    Access run(const z80::Cycle& c, std::optional<std::uint8_t> driven) noexcept;
    std::uint8_t memory_read(const z80::Cycle& c) noexcept;
};

// The CPU and the board, at power-on.
struct ReferenceMachine {
    z80::Cpu cpu;
    ReferenceBoard board;

    ReferenceMachine() noexcept { cpu.now = z80::Tick{first_t1}; }

    // One instruction, or one interrupt response, or one M1 of HALT.
    void step() noexcept;

    friend bool operator==(const ReferenceMachine&, const ReferenceMachine&) = default;
};

}  // namespace emucpc::machine

namespace emucpc::z80 {

// Instantiated once, in the library.
extern template void Cpu::step<machine::ReferenceBoard>(machine::ReferenceBoard&) noexcept;

}  // namespace emucpc::z80
