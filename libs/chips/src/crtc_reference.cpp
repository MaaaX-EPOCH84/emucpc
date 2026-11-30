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
// Reference CRTC, type 1: see reference.hpp. Each rule cites the page of
// the Compendium (French edition, v1.11) it comes from. Left for step E9:
// interlace (R8), cursor, light pen, register reads and the status
// register, the R.F.D. (p. 89), R6 = 0 on the last row of a frame
// (p. 190), R5 set to 0 during the adjustment (p. 87), R3 set to 0 during
// HSYNC, the reload of VMA during the adjustment when R4 = 0 (p. 85, 184),
// R0 taken early by OUTI (p. 115), and the sub-µs edges of HSYNC
// (p. 143-144).
#include <emucpc/chips/crtc/reference.hpp>

namespace emucpc::chips::crtc {

namespace {

enum Reg : std::uint8_t { r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13 };

constexpr std::uint16_t vma_mask = 0x3FFF;

}  // namespace

void Reference::write(bool rs, std::uint8_t value) noexcept {
    if (!rs) {
        address = static_cast<std::uint8_t>(value & 0x1FU);
        return;
    }
    if (address < register_count) {
        regs[address] = static_cast<std::uint8_t>(value & register_masks[address]);
    }
}

// End of a line, when C0 goes back to 0.
void Reference::end_of_line() noexcept {
    const auto& r = seen;

    // VSYNC lasts 16 lines on a type 1, R3h being ignored (p. 132-133); the
    // line where it starts counts whole, whatever C0 was then (p. 171).
    if (vsync) {
        c3h = static_cast<std::uint8_t>((c3h + 1U) & 0x0FU);
        if (c3h == 0) {
            vsync = false;
        }
    }

    bool new_frame = false;
    if (adjust) {
        // Vertical adjustment: C5 counts the R5 lines; C9 still counts up to
        // R9 and, when it wraps, increments C4 whatever R4 (p. 81, 85-87).
        const auto next_c5 = static_cast<std::uint8_t>((c5 + 1U) & 0x1FU);
        if (r[r5] != 0 && next_c5 == r[r5]) {
            new_frame = true;
        } else {
            c5 = next_c5;
            if (c9 == r[r9]) {
                c9 = 0;
                c4 = static_cast<std::uint8_t>((c4 + 1U) & 0x7FU);
            } else {
                c9 = static_cast<std::uint8_t>((c9 + 1U) & 0x1FU);
            }
        }
    } else if (c9 == r[r9]) {
        // Last line of a row (p. 77, 96): C4 wraps on R4, or enters the
        // adjustment as R4 + 1 when R5 > 0 (p. 81). C9 and C4 are compared
        // for equality only, so a register set below its counter lets the
        // counter run to its limit (31, 127) and wrap.
        c9 = 0;
        if (c4 == r[r4]) {
            if (r[r5] != 0) {
                adjust = true;
                c5 = 0;
                c4 = static_cast<std::uint8_t>((c4 + 1U) & 0x7FU);
            } else {
                new_frame = true;
            }
        } else {
            c4 = static_cast<std::uint8_t>((c4 + 1U) & 0x7FU);
        }
    } else {
        c9 = static_cast<std::uint8_t>((c9 + 1U) & 0x1FU);
    }

    if (new_frame) {
        adjust = false;
        c4 = 0;
        c5 = 0;
        c9 = 0;
        border_r6 = false;  // the border of R6 lasts until C4 = C9 = C0 = 0 (p. 189)
    }
}

// One character: the falling edge of CCLK.
void Reference::character() noexcept {
    const auto& r = seen;

    // End of the character that was being output. HSYNC ends when C3l
    // reaches R3l, at the start of a character (p. 132).
    if (hsync) {
        c3l = static_cast<std::uint8_t>((c3l + 1U) & 0x0FU);
        if (c3l == (r[r3] & 0x0FU)) {
            hsync = false;
        }
    }
    if (c0 == r[r0]) {
        c0 = 0;
        end_of_line();
    } else {
        c0 = static_cast<std::uint8_t>(c0 + 1U);
    }

    // The character that starts. VMA: on a type 1, R12/R13 at each line
    // start while C4 = 0, whatever C9 (p. 184, 242); VMA' otherwise.
    if (c0 == 0) {
        h_display = true;
        vma = (c4 == 0) ? static_cast<std::uint16_t>(((r[r12] << 8U) | r[r13]) & vma_mask) : vma_row;
    } else {
        vma = static_cast<std::uint16_t>((vma + 1U) & vma_mask);
    }
    // C0 = R1: border, and VMA' takes VMA on the last line of a row
    // (p. 177-178). R1 = 0 gives no character; R1 > R0 never ends the line.
    if (c0 == r[r1]) {
        h_display = false;
        if (c9 == r[r9]) {
            vma_row = vma;
        }
    }
    // HSYNC starts on C0 = R2, not again during an HSYNC (p. 148); R3l = 0
    // gives none on a type 1 (p. 143).
    if (!hsync && c0 == r[r2] && (r[r3] & 0x0FU) != 0) {
        hsync = true;
        c3l = 0;
    }
    // VSYNC on C4 = R7, at any C0, at once if R7 is set to C4 (p. 171).
    // It cannot start during a VSYNC, nor again before the equality has been
    // lost (p. 169).
    const bool at_r7 = c4 == r[r7];
    if (at_r7 && vsync_armed && !vsync) {
        vsync = true;
        c3h = 0;
        vsync_armed = false;
    }
    if (!at_r7) {
        vsync_armed = true;
    }
    // Border of R6: C4 = R6, at any C0, until the next frame (p. 190).
    if (c4 == r[r6]) {
        border_r6 = true;
    }
}

Outputs Reference::outputs() const noexcept {
    Outputs out;
    out.ma = vma;
    out.ra = c9;
    out.hsync = hsync;
    out.vsync = vsync;
    // R6 = 0 gives the border for as long as it is 0, on a type 1 (p. 190,
    // 192).
    out.dispen = h_display && !border_r6 && seen[r6] != 0;
    return out;
}

Outputs Reference::step(const Inputs& in) noexcept {
    if (!in.reset_n) {
        // RESET holds the counters at 0 and the outputs low; the registers
        // are kept.
        c0 = c9 = c4 = c5 = c3l = c3h = 0;
        adjust = false;
        vma = vma_row = 0;
        hsync = vsync = false;
        vsync_armed = true;
        h_display = false;
        border_r6 = false;
        cclk = in.cclk;
        return Outputs{};
    }
    if (in.e && !in.cs_n && !in.r_w) {
        write(in.rs, in.d);
    }
    if (in.cclk && !cclk) {
        seen = regs;
    }
    if (!in.cclk && cclk) {
        character();
    }
    cclk = in.cclk;
    return outputs();
}

}  // namespace emucpc::chips::crtc
