# ================================================================
#     ______                 __________  ______
#    / ____/___ ___  __  __/ ____/ __ \/ ____/
#   / __/ / __ `__ \/ / / / /   / /_/ / /
#  / /___/ / / / / / /_/ / /___/ ____/ /___
# /_____/_/ /_/ /_/\__,_/\____/_/    \____/
#
# EmuCPC — Amstrad CPC, CPC Plus and GX4000, down to the 1/16 µs
# ================================================================
# Author: Maxime MARCONATO (MaaaX^^, aka EPOCH84)
# ================================================================
# License: GNU General Public License v3.0 or later — see LICENSE.
# SPDX-License-Identifier: GPL-3.0-or-later
# ================================================================

# emucpc-ga-hdl: the reference 40010 against the HDL of the MiSTer Amstrad
# core simulated by Icarus Verilog. The HDL stays outside the repository;
# without it or without Icarus, the test is skipped (status 77).
add_executable(emucpc-ga-hdl main.cpp)
target_link_libraries(emucpc-ga-hdl PRIVATE emucpc::settings emucpc::chips emucpc::z80)

find_program(EMUCPC_IVERILOG iverilog)
find_program(EMUCPC_VVP vvp)
# Cross-compiled (MinGW, tests under Wine): the simulator found is the
# host's, which the target cannot start; the tests are then skipped.
set(ga_iverilog "${EMUCPC_IVERILOG}")
set(ga_vvp "${EMUCPC_VVP}")
if(CMAKE_CROSSCOMPILING)
    set(ga_iverilog "")
    set(ga_vvp "")
endif()
set(EMUCPC_GA_HDL_DIR "$ENV{HOME}/dev/emucpc-refs/amstrad_mister/rtl/GA40010"
    CACHE PATH "rtl/GA40010 of the MiSTer Amstrad core")

set(ga_hdl_args
    --hdl "${EMUCPC_GA_HDL_DIR}"
    --tb "${CMAKE_CURRENT_SOURCE_DIR}/ga40010_tb.v"
    --iverilog "${ga_iverilog}"
    --vvp "${ga_vvp}")
# Icarus runs about 11,000 ticks per second: 100,000 ticks (6 ms of the
# machine) in the fast tests, four seeds of 2,000,000 on demand.
add_test(NAME ga_hdl_sample COMMAND emucpc-ga-hdl ${ga_hdl_args}
    --work "${CMAKE_CURRENT_BINARY_DIR}/work/sample" --seed 1 --ticks 100000 --report 3)
set_tests_properties(ga_hdl_sample PROPERTIES LABELS "fast;local" SKIP_RETURN_CODE 77)
foreach(seed 1 2 3 4)
    add_test(NAME ga_hdl_full_${seed} COMMAND emucpc-ga-hdl ${ga_hdl_args}
        --work "${CMAKE_CURRENT_BINARY_DIR}/work/full_${seed}" --seed ${seed} --ticks 2000000 --report 3)
    set_tests_properties(ga_hdl_full_${seed} PROPERTIES LABELS "full;local" SKIP_RETURN_CODE 77)
endforeach()
