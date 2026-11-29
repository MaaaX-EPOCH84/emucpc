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

// Test bench of emucpc-ga-hdl: drives the 40010 of the MiSTer Amstrad core
// (rtl/GA40010, compiled with VERILATOR defined, so that its asynchronous
// variant runs beside the resynchronised one) one tick at a time, from a
// file of inputs, and writes the levels it reads at the end of each tick.
// The HDL itself is never part of this repository.
//
// Time: one tick is 10 time units. Inputs of tick k are applied at 10k+1,
// outputs read at 10k+8, the 16 MHz clock rises at 10k+9: the edge that
// ends tick k sees the inputs of tick k. Every register starts at 0, INT_N
// at 1, as in emucpc::chips::ga::Reference. The asynchronous video block is
// driven by the asynchronous sync generator (see the force below).
//
// Input line: reset_n a15 a14 d mreq_n m1_n rd_n iorq_n hsync vsync dispen
// (hexadecimal). Output line: see the $fwrite below (pins, then the
// counters of the sync generator and the state of the video block, then
// the resynchronised outputs).
//
// Usage: vvp ga40010_tb.vvp +in=<inputs> +out=<outputs>

`timescale 1ns/1ns

module ga40010_tb;

reg clk = 0;
reg reset_n = 1, a15 = 0, a14 = 0, mreq_n = 1, m1_n = 1, rd_n = 1, iorq_n = 1;
reg hsync = 0, vsync = 0, dispen = 0;
reg [7:0] d = 0;

wire cclk, cclk_en_p, cclk_en_n, phi_n, phi_en_n, phi_en_p, ras_n, cas_n, ready, casad_n;
wire cpu_n, mwe_n, e244_n, romen_n, ramrd_n, rom, hsync_o, vsync_o, sync_n, int_n, vblank;
wire [1:0] mode;
wire boe_n, b, goe_n, g, roe_n, r;

ga40010 dut(
    .clk(clk), .cen_16(1'b1), .fast(1'b0), .clk_16(clk),
    .RESET_N(reset_n), .A({a15, a14}), .D(d),
    .MREQ_N(mreq_n), .M1_N(m1_n), .RD_N(rd_n), .IORQ_N(iorq_n),
    .HSYNC_I(hsync), .VSYNC_I(vsync), .DISPEN(dispen),
    .CCLK(cclk), .CCLK_EN_P(cclk_en_p), .CCLK_EN_N(cclk_en_n),
    .PHI_N(phi_n), .PHI_EN_N(phi_en_n), .PHI_EN_P(phi_en_p),
    .RAS_N(ras_n), .CAS_N(cas_n), .READY(ready), .CASAD_N(casad_n),
    .CPU_N(cpu_n), .MWE_N(mwe_n), .E244_N(e244_n), .ROMEN_N(romen_n),
    .RAMRD_N(ramrd_n), .ROM(rom), .MODE(mode),
    .HSYNC_O(hsync_o), .VSYNC_O(vsync_o), .SYNC_N(sync_n), .INT_N(int_n), .VBLANK(vblank),
    .BLUE_OE_N(boe_n), .BLUE(b), .GREEN_OE_N(goe_n), .GREEN(g), .RED_OE_N(roe_n), .RED(r),
    .SNA_LOAD(1'b0), .SNA_INKSEL(5'd0), .SNA_PALETTE(136'd0), .SNA_CONFIG(8'd0));

// Under VERILATOR, ga40010.sv feeds its asynchronous video block with the
// blanking and the end of HSYNC of the resynchronised sync generator
// (HCNTLT28, ~HSYNC_O), which lags the asynchronous one by a tick at times.
// The schematic has a single sync generator: the asynchronous one drives
// both here.
// (Icarus evaluates the right side of a force once: forced again on each
// change.)
always @(dut.HCNTLT28_a or hsync) force dut.video.FORCE_BLANK = dut.HCNTLT28_a | hsync;
always @(dut.HSYNC_O_a) force dut.video.MODE_SYNC = ~dut.HSYNC_O_a;

// Every register at 0 (INT_N at 1): the HDL leaves them undefined.
task clear_video_a;
    integer i;
    begin
        dut.video.mode_is_0 = 0; dut.video.mode_is_1 = 0; dut.video.mode_is_2 = 0;
        dut.video.load = 0; dut.video.u1007 = 0; dut.video.u1005 = 0; dut.video.u1013 = 0;
        dut.video.colour_keep = 0; dut.video.ink_sel = 0; dut.video.border_sel = 0;
        dut.video.shift = 0; dut.video.keep = 0; dut.video.shift_reg = 0;
        dut.video.BLUE_OE_N = 0; dut.video.BLUE = 0; dut.video.GREEN_OE_N = 0;
        dut.video.GREEN = 0; dut.video.RED_OE_N = 0; dut.video.RED = 0;
        dut.video.colour_mux[0].color_bit_mux.INK = 0;
        dut.video.colour_mux[1].color_bit_mux.INK = 0;
        dut.video.colour_mux[2].color_bit_mux.INK = 0;
        dut.video.colour_mux[3].color_bit_mux.INK = 0;
        dut.video.colour_mux[4].color_bit_mux.INK = 0;
    end
endtask

task clear_video_sync;
    begin
        dut.video_sync.mode_is_0 = 0; dut.video_sync.mode_is_1 = 0; dut.video_sync.mode_is_2 = 0;
        dut.video_sync.load = 0; dut.video_sync.u1007 = 0; dut.video_sync.u1005 = 0;
        dut.video_sync.u1013 = 0; dut.video_sync.colour_keep = 0; dut.video_sync.ink_sel = 0;
        dut.video_sync.border_sel = 0; dut.video_sync.shift = 0; dut.video_sync.keep = 0;
        dut.video_sync.shift_reg = 0;
        dut.video_sync.BLUE_OE_N = 0; dut.video_sync.BLUE = 0; dut.video_sync.GREEN_OE_N = 0;
        dut.video_sync.GREEN = 0; dut.video_sync.RED_OE_N = 0; dut.video_sync.RED = 0;
        dut.video_sync.colour_mux[0].color_bit_mux.INK = 0;
        dut.video_sync.colour_mux[1].color_bit_mux.INK = 0;
        dut.video_sync.colour_mux[2].color_bit_mux.INK = 0;
        dut.video_sync.colour_mux[3].color_bit_mux.INK = 0;
        dut.video_sync.colour_mux[4].color_bit_mux.INK = 0;
    end
endtask

integer i;
initial begin
    dut.S = 0; dut.S_a = 0;
    dut.PHI_N = 0; dut.RAS_N = 0; dut.CASAD_N = 0;
    dut.PHI_N_a = 0; dut.RAS_N_a = 0; dut.CASAD_N_a = 0;
    dut.inksel = 0; dut.border = 0; dut.hromen = 0; dut.lromen = 0; dut.mode1 = 0; dut.mode0 = 0;
    for (i = 0; i < 16; i = i + 1) dut.inkr[i] = 0;
    dut.DISPEN_BUF = 0; dut.VIDEO_BUF = 0; dut.DISPEN_BUF_a = 0; dut.VIDEO_BUF_a = 0;
    dut.ready_l.val_reg = 0;
    dut.casgen.M1_N_d = 0; dut.casgen.U708 = 0; dut.casgen.S_d1_a = 0; dut.casgen.S_d2_a = 0;
    dut.casgen_sync.U708 = 0; dut.casgen_sync.M1_N_d = 0; dut.casgen_sync.MREQ_N_d = 0;
    dut.casgen_sync.S_d1_a = 0; dut.casgen_sync.S_d2_a = 0; dut.casgen_sync.u712_l.val_reg = 0;
    dut.syncgen.intcnt = 0; dut.syncgen.hcnt = 0; dut.syncgen.hdelay = 0;
    dut.syncgen.vsync_d = 0; dut.syncgen.vsync_o_d = 0; dut.syncgen.INT_N = 1;
    dut.syncgen_sync.intcnt_reg = 0; dut.syncgen_sync.intcnt_next = 1;
    dut.syncgen_sync.hcnt_reg = 0; dut.syncgen_sync.hcnt_next = 1; dut.syncgen_sync.hdelay_reg = 0;
    dut.syncgen_sync.vsync_d = 0; dut.syncgen_sync.hsync_n_d = 1; dut.syncgen_sync.vsync_o_d = 0;
    dut.syncgen_sync.hdelay_res0_d = 1; dut.syncgen_sync.hdelay2d = 0; dut.syncgen_sync.INT_N = 1;
    dut.syncgen_sync.intcntclr_52_l.val_reg = 0; dut.syncgen_sync.irqack_rst_l.val_reg = 0;
    clear_video_a;
    clear_video_sync;
end

integer fin, fout, n, tick;
reg [8*256-1:0] in_name, out_name;
reg [31:0] v_reset_n, v_a15, v_a14, v_d, v_mreq_n, v_m1_n, v_rd_n, v_iorq_n, v_hs, v_vs, v_de;

initial begin
    if (!$value$plusargs("in=%s", in_name) || !$value$plusargs("out=%s", out_name)) begin
        $display("ga40010_tb: usage: vvp ga40010_tb.vvp +in=<inputs> +out=<outputs>");
        $finish(1);
    end
    fin = $fopen(in_name, "r");
    fout = $fopen(out_name, "w");
    if (fin == 0 || fout == 0) begin
        $display("ga40010_tb: cannot open the files");
        $finish(1);
    end
    tick = 0;
    forever begin
        #1;
        n = $fscanf(fin, "%h %h %h %h %h %h %h %h %h %h %h\n", v_reset_n, v_a15, v_a14, v_d,
                    v_mreq_n, v_m1_n, v_rd_n, v_iorq_n, v_hs, v_vs, v_de);
        if (n != 11) begin
            $fclose(fout);
            $finish(0);
        end
        // One assignment: every input changes in the same event (one by one,
        // the HDL would see intermediate levels, M1 and IORQ low together).
        {reset_n, a15, a14, d, mreq_n, m1_n, rd_n, iorq_n, hsync, vsync, dispen} =
            {v_reset_n[0], v_a15[0], v_a14[0], v_d[7:0], v_mreq_n[0], v_m1_n[0], v_rd_n[0],
             v_iorq_n[0], v_hs[0], v_vs[0], v_de[0]};
        #7;
        // Asynchronous variant first (what the reference follows), then the
        // resynchronised outputs of the module.
        $fwrite(fout, "%0d %h %b %b %b %b %b %b %b %b %b %b %b %b %h %b %b %b %b %b%b%b%b%b%b",
                tick, dut.S_a, cclk, dut.PHI_N_a, dut.READY_a, dut.CAS_N_a, dut.RAS_N_a,
                dut.CASAD_N_a, cpu_n, mwe_n, e244_n, romen_n, ramrd_n, rom, mode,
                dut.HSYNC_O_a, dut.VSYNC_O_a, dut.INT_N_a, dut.HCNTLT28_a,
                dut.video.RED_OE_N, dut.video.RED, dut.video.GREEN_OE_N, dut.video.GREEN,
                dut.video.BLUE_OE_N, dut.video.BLUE);
        // Internal counters of the asynchronous sync generator.
        $fwrite(fout, " %h %h %h", dut.syncgen.hcnt, dut.syncgen.intcnt, dut.syncgen.hdelay);
        // Internal state of the asynchronous video block.
        $fwrite(fout, " %b%b%b %h %b %h %h", dut.video.mode_is_0, dut.video.mode_is_1, dut.video.mode_is_2,
                dut.VIDEO_BUF_a, dut.DISPEN_BUF_a, dut.video.shift_reg,
                {dut.video.colour_mux[4].color_bit_mux.INK, dut.video.colour_mux[3].color_bit_mux.INK,
                 dut.video.colour_mux[2].color_bit_mux.INK, dut.video.colour_mux[1].color_bit_mux.INK,
                 dut.video.colour_mux[0].color_bit_mux.INK});
        $fwrite(fout, " | %b %b %b %b %b %b %b%b%b%b%b%b\n",
                ready, cas_n, hsync_o, vsync_o, int_n, vblank,
                roe_n, r, goe_n, g, boe_n, b);
        #1 clk = 1;
        #1 clk = 0;
        tick = tick + 1;
    end
end

endmodule
