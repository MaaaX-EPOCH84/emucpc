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

// emucpc-ga-hdl: compares the reference 40010 (emucpc::chips::ga::Reference)
// tick by tick with the HDL of the MiSTer Amstrad core, simulated by Icarus
// Verilog (ga40010_tb.v). Both receive the same inputs: a fixed warm-up that
// brings the HDL out of its undefined power-on levels, then the pins of a
// Z80 running random code (with planted writes to the gate array, EI, IM 1),
// CRTC-like HSYNC, VSYNC and DISPEN of random geometry, a few resets and
// stretches of random noise on every pin. The seed is printed: a run can be
// replayed.
//
// Usage: emucpc-ga-hdl --hdl <rtl/GA40010 dir> --tb <ga40010_tb.v>
//            --iverilog <path> --vvp <path> --work <dir>
//            [--seed N] [--ticks N] [--report N]
// Exit status: 0 same levels, 1 differences, 2 usage, 77 HDL, simulator or
// test bench missing (ctest: skipped).
#include <emucpc/chips/ga/reference.hpp>
#include <emucpc/z80/cpu.hpp>
#include <emucpc/z80/pins.hpp>
#include <emucpc/z80/step.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

namespace fs = std::filesystem;
namespace ga = emucpc::chips::ga;
namespace z80 = emucpc::z80;

constexpr std::uint64_t warm_up_ticks = 256;

struct Options {
    fs::path hdl, tb, iverilog, vvp, work;
    std::uint64_t seed = 1;
    std::uint64_t ticks = 1'000'000;
    int report = 10;
};

// A bus for the Z80 that records every machine cycle, with the byte it
// drives in a write.
struct Recorded {
    z80::Cycle cycle;
    std::uint8_t value;
};

struct RecordingBus {
    std::array<std::uint8_t, 0x10000> memory{};
    std::vector<Recorded> cycles;
    std::mt19937_64* rng = nullptr;
    std::uint64_t int_period = 4096;  // INT active for 64 ticks every period

    bool ready(z80::Tick) noexcept { return true; }
    std::uint8_t fetch(const z80::Cycle& c, std::uint16_t a) { return keep(c, memory[a]); }
    std::uint8_t read(const z80::Cycle& c, std::uint16_t a) { return keep(c, memory[a]); }
    void write(const z80::Cycle& c, std::uint16_t a, std::uint8_t v) {
        memory[a] = v;
        keep(c, v);
    }
    std::uint8_t io_read(const z80::Cycle& c, std::uint16_t) {
        return keep(c, static_cast<std::uint8_t>((*rng)()));
    }
    void io_write(const z80::Cycle& c, std::uint16_t, std::uint8_t v) { keep(c, v); }
    std::uint8_t int_ack(const z80::Cycle& c) { return keep(c, 0xFF); }
    bool int_line(z80::Tick t) noexcept { return t.value % int_period < 64; }
    bool nmi_edge(z80::Tick) noexcept { return false; }

    std::uint8_t keep(const z80::Cycle& c, std::uint8_t v) {
        cycles.push_back({c, v});
        return v;
    }
};

// Random code with planted gate array writes (LD BC,7Fxx; OUT (C),C), EI
// and IM 1, so that the registers, the modes and the interrupts are used.
void fill_program(RecordingBus& bus, std::mt19937_64& rng) {
    for (auto& b : bus.memory) {
        b = static_cast<std::uint8_t>(rng());
    }
    for (std::size_t a = 0; a + 8 < bus.memory.size(); a += 24 + rng() % 40) {
        const auto value = static_cast<std::uint8_t>(rng());
        const std::array<std::uint8_t, 8> snippet{0x01, value, 0x7F, 0xED, 0x49, 0xFB, 0xED, 0x56};
        std::copy(snippet.begin(), snippet.end(), bus.memory.begin() + static_cast<std::ptrdiff_t>(a));
    }
}

// Pins of the Z80 for every tick, from its recorded cycles.
std::vector<ga::Inputs> z80_pins(std::uint64_t ticks, std::uint64_t offset, std::mt19937_64& rng) {
    RecordingBus bus;
    bus.rng = &rng;
    bus.int_period = 2048 + rng() % 8192;
    fill_program(bus, rng);
    z80::Cpu cpu;
    cpu.now = z80::Tick{offset};
    while (cpu.now.value < ticks + offset) {
        cpu.step(bus);
    }
    std::vector<ga::Inputs> pins(ticks);
    std::uint16_t held = 0;
    std::uint64_t t = 0;
    const auto put = [&](std::uint64_t tick, const z80::Pins& p, std::optional<std::uint8_t> byte) {
        if (tick < offset || tick - offset >= ticks) {
            return;
        }
        ga::Inputs& in = pins[tick - offset];
        in.a15 = (p.address & 0x8000U) != 0;
        in.a14 = (p.address & 0x4000U) != 0;
        in.mreq_n = !p.mreq;
        in.m1_n = !p.m1;
        in.rd_n = !p.rd;
        in.iorq_n = !p.iorq;
        in.d = byte ? *byte : static_cast<std::uint8_t>(rng());
    };
    for (const Recorded& r : bus.cycles) {
        const z80::Cycle& c = r.cycle;
        for (; t < c.t1.value; ++t) {  // internal T states: address held
            z80::Pins idle;
            idle.address = held;
            put(t, idle, std::nullopt);
        }
        const bool drives = c.kind == z80::CycleKind::write || c.kind == z80::CycleKind::io_write;
        for (; t < c.end.value; ++t) {
            put(t, z80::pins_at(c, z80::Tick{t}), drives ? std::optional<std::uint8_t>{r.value} : std::nullopt);
        }
        held = z80::held_address(c);
    }
    return pins;
}

// HSYNC, VSYNC and DISPEN of a CRTC of random geometry, changed at the
// start of k3 (falling edge of CCLK), sometimes at any phase.
void crtc_signals(std::vector<ga::Inputs>& pins, std::mt19937_64& rng) {
    std::uint64_t t = warm_up_ticks;
    while (t < pins.size()) {
        const std::uint64_t line_us = 8 + rng() % 57;
        const std::uint64_t hsync_at = 4 + rng() % (line_us - 4);
        const std::uint64_t hsync_us = rng() % 16;  // 0: no HSYNC on these lines
        const std::uint64_t disp_us = rng() % hsync_at;
        const std::uint64_t lines = 40 + rng() % 300;
        const std::uint64_t vsync_lines = 1 + rng() % 16;
        const bool jitter = rng() % 20 == 0;
        for (std::uint64_t line = 0; line < lines && t < pins.size(); ++line) {
            for (std::uint64_t us = 0; us < line_us && t < pins.size(); ++us) {
                const std::uint64_t shift = jitter ? rng() % 16 : 3;
                for (std::uint64_t k = 0; k < 16 && t < pins.size(); ++k, ++t) {
                    // The levels of µs `us` start at phase `shift` of it.
                    const std::uint64_t u = k >= shift ? us : (us + line_us - 1) % line_us;
                    const std::uint64_t l = k >= shift || us > 0 ? line : (line + lines - 1) % lines;
                    ga::Inputs& in = pins[t];
                    in.hsync = u >= hsync_at && u < hsync_at + hsync_us;
                    in.vsync = l < vsync_lines;
                    in.dispen = u < disp_us && l >= vsync_lines;
                }
            }
        }
    }
}

// Resets, and stretches of noise: one pin (or the data bus) changes at a
// time. Two pins that change in the same tick have no defined order in an
// asynchronous circuit (the simulator picks one, the silicon its gate
// delays): real signals from different chips do not switch at the same
// instant, so the noise does not make them.
void disturbances(std::vector<ga::Inputs>& pins, std::mt19937_64& rng) {
    // A RESET edge never falls in a tick where HSYNC or VSYNC changes.
    const auto crtc_changes = [&](std::uint64_t i) {
        return i >= pins.size() || pins[i].hsync != pins[i - 1].hsync || pins[i].vsync != pins[i - 1].vsync;
    };
    for (std::uint64_t t = warm_up_ticks + 64; t < pins.size(); t += 20'000 + rng() % 200'000) {
        std::uint64_t begin = t;
        while (crtc_changes(begin) && begin < pins.size()) {
            ++begin;
        }
        std::uint64_t end = begin + 16 + rng() % 48;
        while (end < pins.size() && crtc_changes(end)) {
            ++end;
        }
        for (std::uint64_t i = begin; i < end && i < pins.size(); ++i) {
            pins[i].reset_n = false;
        }
    }
    for (std::uint64_t t = warm_up_ticks + 64; t < pins.size(); t += 50'000 + rng() % 250'000) {
        const std::uint64_t length = 64 + rng() % 448;
        ga::Inputs noise = pins[t];
        // RESET with M1, IORQ and RD all low makes u204 move the sequencer
        // by several states: the Z80 of the stimulus, whose clock does not
        // follow, would then switch its pins at even phases. No Z80 drives
        // that combination (an acknowledge has no RD, a fetch no IORQ): the
        // noise does not either.
        const auto fills = [](const ga::Inputs& in) { return !in.reset_n && !in.m1_n && !in.iorq_n && !in.rd_n; };
        for (std::uint64_t i = t; i < t + length && i < pins.size(); ++i) {
            const ga::Inputs before = noise;
            if (rng() % 3 == 0) {
                switch (rng() % 11) {
                case 0: noise.a15 = !noise.a15; break;
                case 1: noise.a14 = !noise.a14; break;
                case 2: noise.mreq_n = !noise.mreq_n; break;
                case 3: noise.m1_n = !noise.m1_n; break;
                case 4: noise.rd_n = !noise.rd_n; break;
                case 5: noise.iorq_n = !noise.iorq_n; break;
                case 6: noise.hsync = !noise.hsync; break;
                case 7: noise.vsync = !noise.vsync; break;
                case 8: noise.dispen = !noise.dispen; break;
                case 9: noise.reset_n = rng() % 4 != 0 || !noise.reset_n; break;
                default: noise.d = static_cast<std::uint8_t>(rng()); break;
                }
            }
            if (fills(noise)) {
                noise = before;
            }
            pins[i] = noise;
        }
        // Back to the other signals one pin per tick too.
        for (std::uint64_t i = t + length; i < pins.size(); ++i) {
            const ga::Inputs& want = pins[i];
            // M1 and IORQ before RD, so that no step makes all three low.
            bool* const fields[] = {&noise.reset_n, &noise.a15, &noise.a14, &noise.mreq_n, &noise.m1_n,
                                    &noise.iorq_n, &noise.rd_n, &noise.hsync, &noise.vsync, &noise.dispen};
            const bool goals[] = {want.reset_n, want.a15, want.a14, want.mreq_n, want.m1_n,
                                  want.iorq_n, want.rd_n, want.hsync, want.vsync, want.dispen};
            bool changed = false;
            for (std::size_t f = 0; f < std::size(goals) && !changed; ++f) {
                if (*fields[f] != goals[f]) {
                    *fields[f] = goals[f];
                    changed = true;
                }
            }
            noise.d = want.d;
            if (!changed && noise == want) {
                break;
            }
            pins[i] = noise;
        }
    }
}

// Shapes of the gate array accesses and of the interrupt acknowledge, as
// the Z80 drives them: LD BC,7F00h; OUT (C),C; IN A,(C); IM 1; EI; NOP
// with INT held active.
struct Shapes {
    z80::Cycle out, in, ack;
};

Shapes shapes() {
    RecordingBus bus;
    std::mt19937_64 rng(0);
    bus.rng = &rng;
    bus.int_period = 1;  // INT always active
    const std::array<std::uint8_t, 12> code{0x01, 0x00, 0x7F, 0xED, 0x49, 0xED, 0x78, 0xED, 0x56, 0xFB, 0x00, 0x00};
    std::copy(code.begin(), code.end(), bus.memory.begin());
    z80::Cpu cpu;
    for (int i = 0; i < 8; ++i) {
        cpu.step(bus);
    }
    Shapes found{};
    for (const Recorded& r : bus.cycles) {
        if (r.cycle.kind == z80::CycleKind::io_write) {
            found.out = r.cycle;
        } else if (r.cycle.kind == z80::CycleKind::io_read) {
            found.in = r.cycle;
        } else if (r.cycle.kind == z80::CycleKind::int_ack) {
            found.ack = r.cycle;
        }
    }
    return found;
}

z80::Cycle moved(z80::Cycle c, std::uint64_t t1, std::uint16_t address) {
    const auto shift = [&](z80::Tick t) { return t == z80::never ? t : z80::Tick{t.value - c.t1.value + t1}; };
    c.mreq = shift(c.mreq);
    c.iorq = shift(c.iorq);
    c.rd = shift(c.rd);
    c.wr = shift(c.wr);
    c.end = shift(c.end);
    c.t1 = z80::Tick{t1};
    c.address = address;
    return c;
}

// Over the Z80 code: gate array writes (pen, colour or border, control
// register with any mode, the interrupt counter reset now and then), a few
// reads of port 7Fxx (they write too), and an acknowledge after each INT,
// placed by a model of the gate array that runs along.
struct Placed {
    std::uint64_t writes = 0, reads = 0, acks = 0;
};

Placed place_accesses(std::vector<ga::Inputs>& pins, std::uint64_t offset, std::mt19937_64& rng) {
    const Shapes shape = shapes();
    Placed placed;
    ga::Reference planner;
    std::uint64_t busy_until = 0;
    std::uint64_t next_write = warm_up_ticks + 64;
    std::uint64_t ack_at = z80::never.value;
    for (std::uint64_t t = 0; t < pins.size(); ++t) {
        if (t >= warm_up_ticks && t >= busy_until && (t + 4 - offset % 4) % 4 == 0) {
            std::optional<z80::Cycle> c;
            std::uint8_t value = 0xFF;
            if (t >= ack_at) {
                c = moved(shape.ack, t, 0);
                ack_at = z80::never.value;
                ++placed.acks;
            } else if (t >= next_write) {
                const auto r = rng();
                const auto kind = r % 10;
                if (kind < 4) {
                    value = static_cast<std::uint8_t>((r >> 8U) % 0x11U);  // pen 0-15 or border
                } else if (kind < 8) {
                    value = static_cast<std::uint8_t>(0x40U | ((r >> 8U) & 0x1FU));
                } else {
                    const bool irq = (r >> 16U) % 20 == 0;
                    value = static_cast<std::uint8_t>(0x80U | ((r >> 8U) & 0x0FU) | (irq ? 0x10U : 0U));
                }
                const bool read = (r >> 24U) % 10 == 0;
                c = moved(read ? shape.in : shape.out, t, static_cast<std::uint16_t>(0x7F00U | ((r >> 32U) & 0xFFU)));
                next_write = t + 200 + rng() % 3000;
                ++(read ? placed.reads : placed.writes);
            }
            if (c) {
                for (std::uint64_t i = c->t1.value; i < c->end.value && i < pins.size(); ++i) {
                    const z80::Pins p = z80::pins_at(*c, z80::Tick{i});
                    ga::Inputs& in = pins[i];
                    in.a15 = (p.address & 0x8000U) != 0;
                    in.a14 = (p.address & 0x4000U) != 0;
                    in.mreq_n = !p.mreq;
                    in.m1_n = !p.m1;
                    in.rd_n = !p.rd;
                    in.iorq_n = !p.iorq;
                    in.d = value;
                }
                busy_until = c->end.value + 4;
            }
        }
        const ga::Outputs o = planner.step(pins[t]);
        if (!o.int_n && ack_at == z80::never.value && t >= busy_until) {
            ack_at = t + 16 + rng() % 400;
        }
    }
    return placed;
}

// Brings every flip-flop of the HDL to a known level: reset, HSYNC high
// (u816 latch defined), a VSYNC (line counter), a 4 µs HSYNC (delay counter,
// mode latch), then a write of the control register with bit 4 (interrupt
// counter).
void warm_up(std::vector<ga::Inputs>& pins) {
    for (std::uint64_t t = 0; t < warm_up_ticks; ++t) {
        ga::Inputs in;
        in.d = 0;
        in.reset_n = t >= 32;
        in.hsync = t < 16 || (t >= 96 && t < 160);
        in.vsync = t >= 48 && t < 80;
        if (t >= 192 && t < 208) {
            in.iorq_n = false;
            in.a14 = true;
            in.d = 0x90;
        }
        pins[t] = in;
    }
}

// The data bus does not change in the tick where the gate array latches
// its registers (k8) while IORQ is low: its decoder (the interrupt counter
// reset among them) is a combinational AND of data bits, where several bits
// changing at once is a hazard of the circuit, silicon and simulator alike.
void hold_data_in_k8(std::vector<ga::Inputs>& pins) {
    ga::Reference sequencer;  // S does not depend on the data bus
    for (std::uint64_t t = 0; t < pins.size(); ++t) {
        const ga::Outputs o = sequencer.step(pins[t]);
        if (t > 0 && o.sequence == 0xFF && !pins[t].iorq_n) {
            pins[t].d = pins[t - 1].d;
        }
    }
}

struct Levels {
    std::uint64_t tick = 0;
    std::vector<std::string> fields;  // as written by the test bench
};

constexpr std::array<std::string_view, 28> field_names{
    "S",     "CCLK",  "PHI_N", "READY",   "CAS_N",   "RAS_N",   "CASAD_N",  "CPU_N",
    "MWE_N", "E244_N", "ROMEN_N", "RAMRD_N", "ROM",   "MODE",    "HSYNC_O",  "VSYNC_O",
    "INT_N", "HCNTLT28", "RGB",  "hcnt",    "intcnt", "hdelay", "mode_is", "video_buf",
    "dispen_buf", "shift_reg", "colour", "(sync)"};

std::vector<std::string> model_fields(const ga::Outputs& o) {
    const auto hex = [](unsigned v) {
        char h[4];
        std::snprintf(h, sizeof h, "%02x", v);
        return std::string(h);
    };
    const auto b = [](bool v) { return std::string(v ? "1" : "0"); };
    char s[3];
    std::snprintf(s, sizeof s, "%02x", o.sequence);
    std::string rgb = b(o.red_oe_n) + b(o.red) + b(o.green_oe_n) + b(o.green) + b(o.blue_oe_n) + b(o.blue);
    return {s,         b(o.cclk),    b(o.phi_n),   b(o.ready),    b(o.cas_n),    b(o.ras_n),   b(o.casad_n),
            b(o.cpu_n), b(o.mwe_n),  b(o.e244_n),  b(o.romen_n),  b(o.ramrd_n),  b(o.rom),     std::to_string(o.mode),
            b(o.hsync_o), b(o.vsync_o), b(o.int_n), b(o.hcntlt28), rgb, hex(o.lines), hex(o.ints),
            hex(o.delay).substr(1), b(o.mode_decoded & 1U) + b(o.mode_decoded & 2U) + b(o.mode_decoded & 4U),
            hex(o.video_byte), b(o.dispen_latched), hex(o.shift_reg), hex(o.colour)};
}

// Phase k of a sequencer state, 16 if the state is not one of the 16.
int phase_of(std::uint8_t s) {
    constexpr std::array<std::uint8_t, 16> states{0x00, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F,
                                                  0xFF, 0xFE, 0xFC, 0xF8, 0xF0, 0xE0, 0xC0, 0x80};
    const auto* it = std::find(states.begin(), states.end(), s);
    return static_cast<int>(it - states.begin());
}

// What the run went through, so that a pass on an idle chip is visible.
struct Coverage {
    std::uint64_t ints = 0, acks_or_resets = 0, hsyncs = 0, vsyncs = 0, waits = 0, cpu_cas = 0, rom = 0;
    std::uint64_t ink_pixels = 0, border_pixels = 0, invalid_states = 0;
    std::array<std::uint64_t, 4> modes{};
    ga::Outputs last;

    void add(const ga::Outputs& o, const ga::Reference& m) {
        ints += (last.int_n && !o.int_n) ? 1U : 0U;
        acks_or_resets += (!last.int_n && o.int_n) ? 1U : 0U;
        hsyncs += (!last.hsync_o && o.hsync_o) ? 1U : 0U;
        vsyncs += (!last.vsync_o && o.vsync_o) ? 1U : 0U;
        waits += o.ready ? 0 : 1;
        cpu_cas += m.cpu_cas ? 1U : 0U;
        rom += (!o.romen_n) ? 1U : 0U;
        ink_pixels += m.ink_select && m.colour != 0 ? 1U : 0U;
        border_pixels += m.border_select ? 1U : 0U;
        invalid_states += phase_of(o.sequence) == 16 ? 1U : 0U;
        if (m.mode0 || m.mode1 || m.mode2) {
            ++modes[m.mode0 ? 0 : m.mode1 ? 1 : 2];
        } else {
            ++modes[3];
        }
        last = o;
    }
    void print() const {
        std::cout << "  seen: " << ints << " INT, " << acks_or_resets << " INT cleared, " << hsyncs << " HSYNC_O, "
                  << vsyncs << " VSYNC_O, " << cpu_cas << " ticks of Z80 CAS, " << rom << " of ROM read, "
                  << ink_pixels << " of ink, " << border_pixels << " of border, " << invalid_states
                  << " in an invalid sequencer state; ticks per mode 0/1/2/3: " << modes[0] << '/' << modes[1]
                  << '/' << modes[2] << '/' << modes[3] << '\n';
    }
};

int run(const Options& opt) {
    const std::array<std::string_view, 7> hdl_files{"ga40010.sv", "rslatch.v",       "casgen.v", "casgen_sync.v",
                                                    "syncgen.v",  "syncgen_sync.v", "video.sv"};
    for (const auto& f : hdl_files) {
        if (!fs::exists(opt.hdl / f)) {
            std::cout << "emucpc-ga-hdl: " << (opt.hdl / f).string() << " missing, skipped\n";
            return 77;
        }
    }
    if (!fs::exists(opt.tb) || !fs::exists(opt.iverilog) || !fs::exists(opt.vvp)) {
        std::cout << "emucpc-ga-hdl: test bench, iverilog or vvp missing, skipped\n";
        return 77;
    }
    fs::create_directories(opt.work);
    const fs::path vvp_file = opt.work / "ga40010_tb.vvp";
    const fs::path in_file = opt.work / "inputs.txt";
    const fs::path out_file = opt.work / "outputs.txt";

    std::string compile = "\"" + opt.iverilog.string() + "\" -g2012 -DVERILATOR -s ga40010_tb -o \"" +
                          vvp_file.string() + "\" \"" + opt.tb.string() + "\"";
    for (const auto& f : hdl_files) {
        compile += " \"" + (opt.hdl / f).string() + "\"";
    }
    // Icarus warns that a force evaluates its right side once (the test
    // bench forces again on each change): its messages go to a log.
    compile += " > \"" + (opt.work / "iverilog.log").string() + "\" 2>&1";
    if (std::system(compile.c_str()) != 0) {
        std::cerr << "emucpc-ga-hdl: iverilog failed, see " << (opt.work / "iverilog.log").string() << '\n';
        return 1;
    }

    std::mt19937_64 rng(opt.seed);
    // The Z80 clock rises at the end of k0, k4, k8 and k12 (§ 3.1): a T
    // state starts at k1, k5, k9 or k13, and the Z80 pins change at the
    // start of odd phases only. Another alignment would put edges of M1
    // and IORQ in k8, where the gate array latches its registers, which no
    // machine does.
    constexpr std::uint64_t offset = 1;
    std::vector<ga::Inputs> pins = z80_pins(opt.ticks, offset, rng);
    crtc_signals(pins, rng);
    disturbances(pins, rng);
    warm_up(pins);
    const Placed placed = place_accesses(pins, offset, rng);
    hold_data_in_k8(pins);
    {
        std::ofstream f(in_file);
        char line[64];
        for (const ga::Inputs& in : pins) {
            std::snprintf(line, sizeof line, "%d %d %d %02x %d %d %d %d %d %d %d\n", in.reset_n, in.a15, in.a14,
                          in.d, in.mreq_n, in.m1_n, in.rd_n, in.iorq_n, in.hsync, in.vsync, in.dispen);
            f << line;
        }
    }
    const std::string simulate = "\"" + opt.vvp.string() + "\" -n \"" + vvp_file.string() + "\" +in=\"" +
                                 in_file.string() + "\" +out=\"" + out_file.string() + "\" > \"" +
                                 (opt.work / "vvp.log").string() + "\"";
    if (std::system(simulate.c_str()) != 0) {
        std::cerr << "emucpc-ga-hdl: vvp failed: " << simulate << '\n';
        return 1;
    }

    std::ifstream f(out_file);
    ga::Reference model;
    std::array<std::uint64_t, field_names.size()> faults{};
    std::uint64_t compared = 0;
    std::uint64_t lines_read = 0;
    int reported = 0;
    Coverage seen;
    std::uint8_t last_sequence = 0;
    std::uint64_t jump_until = 0;
    std::uint64_t after_jump = 0;
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream words(line);
        std::uint64_t tick = 0;
        words >> tick;
        std::vector<std::string> hdl;
        std::string w;
        while (words >> w && w != "|") {
            hdl.push_back(w);
        }
        std::vector<std::string> sync;
        while (words >> w) {
            sync.push_back(w);
        }
        if (tick != lines_read || tick >= pins.size()) {
            std::cerr << "emucpc-ga-hdl: output line " << lines_read << " out of order\n";
            return 1;
        }
        ++lines_read;
        const ga::Outputs out = model.step(pins[tick]);
        if (tick < warm_up_ticks) {
            continue;
        }
        ++compared;
        seen.add(out, model);
        const std::vector<std::string> ours = model_fields(out);
        // Resynchronised variant against the asynchronous one: noted, not a
        // fault of the model (READY CAS_N HSYNC_O VSYNC_O INT_N VBLANK RGB).
        const std::array<std::size_t, 7> sync_of{3, 4, 14, 15, 16, 17, 18};
        bool sync_differs = sync.size() != sync_of.size();
        for (std::size_t i = 0; !sync_differs && i < sync_of.size(); ++i) {
            sync_differs = sync_of[i] >= hdl.size() || sync[i] != hdl[sync_of[i]];
        }
        if (sync_differs) {
            ++faults.back();
        }
        if (hdl.size() != ours.size()) {
            std::cerr << "emucpc-ga-hdl: tick " << tick << ": " << hdl.size() << " fields read\n";
            return 1;
        }
        // u204 can move several bits of S in one edge (RESET with M1, IORQ
        // and RD, or an invalid state): the HDL writes each bit of S in a
        // statement of its own, so its gate latches (READY, the CAS latch
        // u712) see the intermediate states for a delta, which the silicon
        // would not show in any defined way. Their differences in the µs that
        // follows are noted apart.
        if (std::popcount(static_cast<unsigned>(out.sequence ^ last_sequence)) > 1) {
            jump_until = tick + 16;
        }
        last_sequence = out.sequence;
        bool differs = false;
        for (std::size_t i = 0; i < ours.size(); ++i) {
            if (hdl[i] != ours[i] || hdl[i].find_first_of("xz") != std::string::npos) {
                if (tick < jump_until && (i == 3 || i == 4)) {
                    ++after_jump;
                    continue;
                }
                ++faults[i];
                differs = true;
            }
        }
        if (differs && reported < opt.report) {
            ++reported;
            std::cout << "tick " << tick << " (k" << phase_of(out.sequence) << "): fields";
            for (const auto& name : field_names) {
                std::cout << ' ' << name;
            }
            std::cout << "\n  hdl  ";
            for (const auto& v : hdl) {
                std::cout << ' ' << v;
            }
            std::cout << "\n  model";
            for (const auto& v : ours) {
                std::cout << ' ' << v;
            }
            const ga::Inputs& in = pins[tick];
            std::cout << "\n  inputs reset_n " << in.reset_n << " a15 " << in.a15 << " a14 " << in.a14 << " d "
                      << int{in.d} << " mreq_n " << in.mreq_n << " m1_n " << in.m1_n << " rd_n " << in.rd_n
                      << " iorq_n " << in.iorq_n << " hsync " << in.hsync << " vsync " << in.vsync << " dispen "
                      << in.dispen << '\n';
        }
    }
    if (lines_read != pins.size()) {
        std::cerr << "emucpc-ga-hdl: " << lines_read << " output lines for " << pins.size() << " ticks\n";
        return 1;
    }
    std::uint64_t total = 0;
    for (std::size_t i = 0; i + 1 < faults.size(); ++i) {
        total += faults[i];
    }
    std::cout << "emucpc-ga-hdl: seed " << opt.seed << ", " << compared << " ticks compared, Z80 offset "
              << offset << '\n';
    for (std::size_t i = 0; i < faults.size(); ++i) {
        if (faults[i] != 0) {
            std::cout << "  " << field_names[i] << ": " << faults[i] << " tick(s) differ"
                      << (i + 1 == faults.size() ? " (resynchronised HDL against asynchronous HDL, noted)" : "")
                      << '\n';
        }
    }
    if (after_jump != 0) {
        std::cout << "  READY, CAS_N: " << after_jump
                  << " tick(s) differ after a jump of the sequencer (bits of S written apart by the HDL, noted)\n";
    }
    std::cout << "  placed: " << placed.writes << " gate array writes, " << placed.reads << " reads of 7Fxx, "
              << placed.acks << " acknowledges\n";
    seen.print();
    std::cout << (total == 0 ? "emucpc-ga-hdl: same levels as the HDL\n" : "emucpc-ga-hdl: DIFFERENT\n");
    return total == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    const std::vector<std::string> args(argv + 1, argv + argc);
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        const bool has_value = i + 1 < args.size();
        if (!has_value) {
            std::cerr << "emucpc-ga-hdl: " << a << ": value missing\n";
            return 2;
        }
        const std::string& v = args[++i];
        if (a == "--hdl") {
            opt.hdl = v;
        } else if (a == "--tb") {
            opt.tb = v;
        } else if (a == "--iverilog") {
            opt.iverilog = v;
        } else if (a == "--vvp") {
            opt.vvp = v;
        } else if (a == "--work") {
            opt.work = v;
        } else if (a == "--seed") {
            opt.seed = std::stoull(v);
        } else if (a == "--ticks") {
            opt.ticks = std::stoull(v);
        } else if (a == "--report") {
            opt.report = std::stoi(v);
        } else {
            std::cerr << "emucpc-ga-hdl: unknown option " << a << '\n';
            return 2;
        }
    }
    if (opt.hdl.empty() || opt.tb.empty() || opt.work.empty()) {
        std::cerr << "usage: emucpc-ga-hdl --hdl <dir> --tb <file> --iverilog <path> --vvp <path> --work <dir>"
                     " [--seed N] [--ticks N] [--report N]\n";
        return 2;
    }
    if (opt.ticks < warm_up_ticks) {
        opt.ticks = warm_up_ticks;
    }
    return run(opt);
}
