# ---------------------------------------------------------------------------
# Tests. Labels:
#   regression  whole-application runs whose output is checked
#   abort       runs that must stop with a message naming the input
# Every test runs in its own directory under <build>/Tests/run/<name>, so
# tests can run in parallel and nothing is written into the source tree.
# Tests/run_case.py makes the directory, runs the executable and then the
# check; the test fails if either fails.
# ---------------------------------------------------------------------------

set(DENSEGAS_TEST_RUN_DIR ${CMAKE_BINARY_DIR}/Tests/run)
set(DENSEGAS_RUN_CASE ${CMAKE_CURRENT_SOURCE_DIR}/run_case.py)

# Passed to every run. Linux traps invalid floating-point operations; new
# arrays are filled with signalling NaNs, so a value that was never set is not
# read as zero; the arena starts empty, as in the GPU CI of the sibling codes.
set(DENSEGAS_TEST_ARGS amrex.fpe_trap_invalid=1 amrex.init_snan=1 fab.do_initval=1
                       amrex.the_arena_init_size=0)

# The launcher, as one ;-separated list: empty without MPI.
function(densegas_launcher out nprocs)
    if(DENSEGAS_MPI)
        separate_arguments(preflags NATIVE_COMMAND "${DENSEGAS_MPIEXEC_PREFLAGS}")
        separate_arguments(cmake_preflags NATIVE_COMMAND "${MPIEXEC_PREFLAGS}")
        set(${out} ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} ${nprocs}
                   ${preflags} ${cmake_preflags} PARENT_SCOPE)
        # MPIEXEC_POSTFLAGS is not used.
    else()
        set(${out} "" PARENT_SCOPE)
    endif()
endfunction()

# densegas_add_regtest(<name> NPROCS <n> INPUTS <file> [ARGS <key=value>...]
#                   CHECK <command and arguments, run in the test directory>)
# Without MPI only the NPROCS 1 tests are registered.
function(densegas_add_regtest name)
    cmake_parse_arguments(T "" "NPROCS;INPUTS" "ARGS;CHECK" ${ARGN})
    if(NOT T_NPROCS OR NOT T_INPUTS OR NOT T_CHECK)
        message(FATAL_ERROR "densegas_add_regtest(${name}): NPROCS, INPUTS and CHECK are required")
    endif()
    if(NOT DENSEGAS_MPI AND NOT T_NPROCS EQUAL 1)
        return()
    endif()
    densegas_launcher(launcher ${T_NPROCS})
    add_test(NAME ${name}
        COMMAND ${Python3_EXECUTABLE} ${DENSEGAS_RUN_CASE}
                --dir ${DENSEGAS_TEST_RUN_DIR}/${name}
                --run ${launcher} $<TARGET_FILE:densegas> ${T_INPUTS} ${T_ARGS} ${DENSEGAS_TEST_ARGS}
                --check ${T_CHECK})
    set_tests_properties(${name} PROPERTIES LABELS "regression" PROCESSORS ${T_NPROCS} TIMEOUT 120)
endfunction()

# densegas_add_abort_test(<name> EXPECT <regular expression> ARGS <key=value>...)
# The run must end with a non-zero exit code and print the expression. The
# keys come from the command line only, so each test states its whole deck.
# The backtrace is not resolved to source lines (amrex.call_addr2line=0),
# which takes seconds per abort.
function(densegas_add_abort_test name)
    cmake_parse_arguments(T "" "EXPECT" "ARGS" ${ARGN})
    if(NOT T_EXPECT OR NOT T_ARGS)
        message(FATAL_ERROR "densegas_add_abort_test(${name}): EXPECT and ARGS are required")
    endif()
    densegas_launcher(launcher 1)
    add_test(NAME ${name}
        COMMAND ${Python3_EXECUTABLE} ${DENSEGAS_RUN_CASE}
                --dir ${DENSEGAS_TEST_RUN_DIR}/${name}
                --expect-abort ${T_EXPECT}
                --run ${launcher} $<TARGET_FILE:densegas> ${T_ARGS} ${DENSEGAS_TEST_ARGS}
                      amrex.call_addr2line=0)
    set_tests_properties(${name} PROPERTIES LABELS "abort" TIMEOUT 120)
endfunction()

if(DENSEGAS_MPI)
    find_package(MPI REQUIRED COMPONENTS CXX)
    if(NOT MPIEXEC_EXECUTABLE)
        message(FATAL_ERROR "The tests need an MPI launcher: set MPIEXEC_EXECUTABLE, "
                            "or configure with -DDENSEGAS_ENABLE_TESTS=OFF")
    endif()
endif()

# --- Skeleton: the grid and the plotfile ------------------------------------
# 48 x 32 cells on [-10, 86] x [5, 69] m, boxes of at most 16 cells: 6 boxes of
# 2 m cells, in a plotfile named skel00000. The check reads the plotfile
# headers and pins these numbers; the depth must be zero in every box. Run on
# 1, 2 and 4 ranks: each rank that owns a box writes one data file, so the
# number of data files shows that the run used the ranks it was given.
set(check_plotfile ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/check_plotfile.py)
foreach(np 1 2 4)
    densegas_add_regtest(skeleton_np${np} NPROCS ${np}
        INPUTS ${CMAKE_CURRENT_SOURCE_DIR}/Skeleton/inputs
        CHECK ${check_plotfile} skel00000
              --n-cell 48 32 --prob-lo -10 5 --prob-hi 86 69 --dx 2 2
              --max-grid-size 16 --n-boxes 6 --n-files ${np} --var depth --value 0)
endforeach()

# Defaults: prob_lo = 0 0, max_grid_size = 64 (128 x 65 cells: 4 boxes; any
# other default gives another number), plot_file = plt.
densegas_add_regtest(skeleton_defaults NPROCS 1
    INPUTS ${CMAKE_CURRENT_SOURCE_DIR}/Skeleton/inputs_defaults
    CHECK ${check_plotfile} plt00000
          --n-cell 128 65 --prob-lo 0 0 --prob-hi 320 162.5 --dx 2.5 2.5
          --max-grid-size 64 --n-boxes 4 --n-files 1 --var depth --value 0)

# AMReX keys that must not stop the run. amrex.parmparse.verbose is the key
# used to list the inputs a run reads; AMReX reads it late, and main() reads it
# early so that it does not count as unused. amrex.abort_on_unused_inputs = 0
# lets a run with a key nothing reads finish.
set(check_skel ${check_plotfile} skel00000
    --n-cell 48 32 --prob-lo -10 5 --prob-hi 86 69 --dx 2 2
    --max-grid-size 16 --n-boxes 6 --n-files 1 --var depth --value 0)
densegas_add_regtest(skeleton_parmparse_verbose NPROCS 1
    INPUTS ${CMAKE_CURRENT_SOURCE_DIR}/Skeleton/inputs
    ARGS amrex.parmparse.verbose=1
    CHECK ${check_skel})
densegas_add_regtest(skeleton_unused_allowed NPROCS 1
    INPUTS ${CMAKE_CURRENT_SOURCE_DIR}/Skeleton/inputs
    ARGS densgas.n_cell=8\ 8 amrex.abort_on_unused_inputs=0
    CHECK ${check_skel})

# --- Inputs that must abort ---------------------------------------------------
# One test per check in Source/DG_Inputs.cpp.
set(ok densegas.n_cell=8\ 8 densegas.prob_hi=8\ 8 densegas.gas_density=1.87)
densegas_add_abort_test(abort_n_cell_missing   EXPECT "densegas\\.n_cell is required"
    ARGS densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_n_cell_zero      EXPECT "densegas\\.n_cell must be >= 1 and <= 536870912 in x and y; it is 0"
    ARGS densegas.n_cell=8\ 0 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_n_cell_negative  EXPECT "densegas\\.n_cell must be >= 1 and <= 536870912 in x and y; it is -8"
    ARGS densegas.n_cell=-8\ 8 densegas.prob_hi=8\ 8)
# 2^29 + 1, and 2^32 + 8, which an int would wrap to 8.
densegas_add_abort_test(abort_n_cell_above_max EXPECT "densegas\\.n_cell must be .* it is 536870913"
    ARGS densegas.n_cell=8\ 536870913 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_n_cell_wraps     EXPECT "densegas\\.n_cell must be .* it is 4294967304"
    ARGS densegas.n_cell=4294967304\ 8 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_n_cell_three     EXPECT "densegas\\.n_cell needs exactly 2 values \\(x and y\\); it has 3"
    ARGS densegas.n_cell=8\ 8\ 1 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_prob_lo_one      EXPECT "densegas\\.prob_lo needs exactly 2 values \\(x and y\\); it has 1"
    ARGS ${ok} densegas.prob_lo=0)
densegas_add_abort_test(abort_prob_lo_nan      EXPECT "densegas\\.prob_lo must be finite"
    ARGS ${ok} densegas.prob_lo=nan\ 0)
densegas_add_abort_test(abort_prob_hi_missing  EXPECT "densegas\\.prob_hi is required"
    ARGS densegas.n_cell=8\ 8)
densegas_add_abort_test(abort_prob_hi_one      EXPECT "densegas\\.prob_hi needs exactly 2 values \\(x and y\\); it has 1"
    ARGS densegas.n_cell=8\ 8 densegas.prob_hi=8)
densegas_add_abort_test(abort_prob_hi_inf      EXPECT "densegas\\.prob_hi must be finite"
    ARGS densegas.n_cell=8\ 8 densegas.prob_hi=inf\ 8)
densegas_add_abort_test(abort_prob_hi_equal    EXPECT "densegas\\.prob_hi must be greater than densegas\\.prob_lo"
    ARGS densegas.n_cell=8\ 8 densegas.prob_lo=0\ 8 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_prob_hi_below    EXPECT "densegas\\.prob_hi must be greater than densegas\\.prob_lo"
    ARGS densegas.n_cell=8\ 8 densegas.prob_lo=9\ 0 densegas.prob_hi=8\ 8)
# A domain one floating-point step wide in y, and a coordinate above the
# largest the build allows: the numbers depend on the precision.
if(DENSEGAS_PRECISION STREQUAL "SINGLE")
    set(one_step 1.0000001)
    set(too_big 1e38)
    # Corners 1 m apart at 1e8 m are the same single-precision number, and
    # 1e39 is finite as typed but not once stored.
    densegas_add_abort_test(abort_prob_same_when_stored
        EXPECT "densegas\\.prob_lo and densegas\\.prob_hi are the same number in x in this build"
        ARGS densegas.n_cell=8\ 8 densegas.prob_lo=1e8\ 0 densegas.prob_hi=100000001\ 8)
    densegas_add_abort_test(abort_prob_hi_inf_when_stored EXPECT "densegas\\.prob_hi must be finite"
        ARGS densegas.n_cell=8\ 8 densegas.prob_hi=1e39\ 8)
    # A depth whose sqrt(g' h)^3 h is above the largest number / 1024
    # (g' = 3.38 m/s2): the largest allowed is 7.8e13 m, and 6.0e121 m in double.
    set(too_deep 1e14)
else()
    set(one_step 1.0000000000000002)
    set(too_big 1e308)
    set(too_deep 1e122)
endif()
densegas_add_abort_test(abort_cell_size_unresolved
    EXPECT "densegas\\.prob_lo, densegas\\.prob_hi and densegas\\.n_cell give a cell size in y that .* cannot resolve"
    ARGS densegas.n_cell=8\ 8 densegas.prob_lo=0\ 1 densegas.prob_hi=8\ ${one_step})
densegas_add_abort_test(abort_prob_too_large
    EXPECT "densegas\\.prob_lo and densegas\\.prob_hi must be at most .* in magnitude"
    ARGS densegas.n_cell=8\ 8 densegas.prob_lo=-${too_big}\ 0 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_max_grid_size_zero  EXPECT "densegas\\.max_grid_size must be >= 1 and <= 2147483647; it is 0"
    ARGS ${ok} densegas.max_grid_size=0)
# 2^32 + 1, which an int would wrap to 1.
densegas_add_abort_test(abort_max_grid_size_wraps EXPECT "densegas\\.max_grid_size must be .* it is 4294967297"
    ARGS ${ok} densegas.max_grid_size=4294967297)
densegas_add_abort_test(abort_max_grid_size_two   EXPECT "densegas\\.max_grid_size needs exactly 1 value; it has 2"
    ARGS ${ok} densegas.max_grid_size=4\ 2)
# 2^22 x 2^22 cells of 1 m in boxes of one cell: 2^44 boxes. The run stops
# before any array is made.
densegas_add_abort_test(abort_too_many_boxes
    EXPECT "densegas\\.n_cell and densegas\\.max_grid_size give 17592186044416 boxes; the most allowed is 2147483647"
    ARGS densegas.n_cell=4194304\ 4194304 densegas.prob_hi=4194304\ 4194304 densegas.max_grid_size=1
         densegas.gas_density=1.87)
densegas_add_abort_test(abort_plot_file_empty  EXPECT "densegas\\.plot_file must not be empty"
    ARGS ${ok} densegas.plot_file=\"\")
densegas_add_abort_test(abort_plot_file_two    EXPECT "densegas\\.plot_file needs exactly 1 value; it has 2"
    ARGS ${ok} densegas.plot_file=a\ b)
densegas_add_abort_test(abort_unknown_key      EXPECT "Unknown key\\(s\\) in the densegas namespace:[^a-z]*densegas\\.n_cel "
    ARGS ${ok} densegas.n_cel=8\ 8)
# A key outside the densegas namespace that nothing reads: named when the run
# ends, also with amrex.verbose = 0, which silences AMReX's own list.
densegas_add_abort_test(abort_unused_key_other_namespace
    EXPECT "Key\\(s\\) that nothing read [^:]*:[^a-z]*densgas\\.n_cell "
    ARGS ${ok} densgas.n_cell=8\ 8)
densegas_add_abort_test(abort_unused_key_quiet
    EXPECT "Key\\(s\\) that nothing read [^:]*:[^a-z]*geometry\\.prob_lo "
    ARGS ${ok} geometry.prob_lo=0\ 0\ 0 amrex.verbose=0)

# --- Dam break of a heavy gas -------------------------------------------------
# Tests/DamBreak/inputs: a layer at rest, 2 m and 1 m deep, of a gas twice as
# dense as the air: g' = g (2.45 - 1.225) / 2.45 = 4.905 m/s2. The state at 7 s
# is compared with the exact solution of the shallow-water dam break with g'
# in place of g (FLUME's check_dam_break.py, which states it): hm = 1.4538 m,
# um = 0.9233 m/s, shock speed 2.9579 m/s. With g itself the shock would be at
# 79.3 m, 34 cells from its place. The bounds are FLUME's for the same case in
# water: L1 error 2 %, constant state 0.5 %, shock within 1 cell. The check
# also sums the depth: the volume of gas is conserved to round-off. 7 boxes
# on 2 and on 4 ranks give the ranks unequal numbers of boxes.
set(check_dam_break ${Python3_EXECUTABLE}
    ${PROJECT_SOURCE_DIR}/Submodules/FLUME/Tests/check_dam_break.py)
set(dam_inputs ${CMAKE_CURRENT_SOURCE_DIR}/DamBreak/inputs)
set(wet_bounds --l1-max 0.02 --plateau-rtol 0.005 --shock-cells 1)
foreach(np 1 2 4)
    densegas_add_regtest(dam_break_x_np${np} NPROCS ${np}
        INPUTS ${dam_inputs}
        CHECK ${check_dam_break} dam --time 7 --direction x --position 50
              --surface-lo 2 --surface-hi 1 --gravity 4.905 ${wet_bounds})
endforeach()
# The same cells on 2 and on 4 ranks as on 1: every value of both plotfiles,
# the time and the step are identical (FLUME's compare_plotfiles.py). The
# three runs above are set up first if these tests are selected alone.
if(DENSEGAS_MPI)
    set_tests_properties(dam_break_x_np1 dam_break_x_np2 dam_break_x_np4
                         PROPERTIES FIXTURES_SETUP dam_break_x_runs)
    foreach(np 2 4)
        add_test(NAME dam_break_x_np${np}_same_as_np1
            COMMAND ${CMAKE_COMMAND} -E chdir ${DENSEGAS_TEST_RUN_DIR}/dam_break_x_np${np}
                    ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/Submodules/FLUME/Tests/compare_plotfiles.py
                    dam ${DENSEGAS_TEST_RUN_DIR}/dam_break_x_np1 --cells)
        set_tests_properties(dam_break_x_np${np}_same_as_np1 PROPERTIES
            LABELS "regression" FIXTURES_REQUIRED dam_break_x_runs TIMEOUT 120)
    endforeach()
endif()
# Along y, with the deep gas on the high side: the shock runs towards low y.
# On 1 rank too, so that the builds without MPI (single precision in CI) run it.
foreach(np 1 2)
    if(np EQUAL 1)
        set(suffix _np1)
    else()
        set(suffix "")
    endif()
    densegas_add_regtest(dam_break_y${suffix} NPROCS ${np}
        INPUTS ${dam_inputs}
        ARGS densegas.n_cell=4\ 400 densegas.prob_hi=1\ 100 densegas.init.dam_direction=y
             densegas.init.depth=1 densegas.init.dam_depth=2
        CHECK ${check_dam_break} dam --time 7 --direction y --position 50
              --surface-lo 1 --surface-hi 2 --gravity 4.905 ${wet_bounds})
endforeach()
# Second order: L1 error 0.24 % of the depth step and 0.49 % of the discharge,
# against 0.80 % and 1.58 % at first order. The bound, 0.7 %, is one the first
# order does not meet, so the test fails if densegas.order is not used.
foreach(np 1 2)
    if(np EQUAL 1)
        set(suffix _np1)
    else()
        set(suffix "")
    endif()
    densegas_add_regtest(dam_break_x_second_order${suffix} NPROCS ${np}
        INPUTS ${dam_inputs}
        ARGS densegas.order=2
        CHECK ${check_dam_break} dam --time 7 --direction x --position 50
              --surface-lo 2 --surface-hi 1 --gravity 4.905
              --l1-max 0.007 --plateau-rtol 0.005 --shock-cells 1)
endforeach()
# No gas beyond the dam: Ritter's solution, whose front is at 93.8 m at 7 s.
# The depth beyond the exact front is zero and no depth is negative.
densegas_add_regtest(dam_break_dry_x NPROCS 2
    INPUTS ${dam_inputs}
    ARGS densegas.init.dam_depth=0
    CHECK ${check_dam_break} dam --time 7 --direction x --position 50
          --surface-lo 2 --surface-hi 0 --gravity 4.905 --l1-max 0.01 --front-max 0)
# With densegas.dry_depth = 0 the scheme carries a trace of gas one cell per
# step ahead of the front: above zero and below 1e-11 of 2 m. With the default
# dry depth there is none, so the test fails if the key is not used.
densegas_add_regtest(dam_break_dry_x_no_tolerance NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.init.dam_depth=0 densegas.dry_depth=0
    CHECK ${check_dam_break} dam --time 7 --direction x --position 50
          --surface-lo 2 --surface-hi 0 --gravity 4.905 --l1-max 0.01 --front-max 1e-11
          --front-min 1e-30)
# The three keys of the reduced gravity, none at its default, and a gas 4
# times as dense as the air: g' = 13.08 (4.8 - 1.2) / 4.8 = 9.81 m/s2, so the
# state at 5 s is that of water under gravity (hm = 1.4538 m, shock at 70.9 m).
# At this ratio the forms g (gas - air) / air (39.24 m/s2) and g air / gas
# (3.27 m/s2) differ from the one used; at the ratio 2 of the deck they do not.
densegas_add_regtest(dam_break_x_gravity_keys NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.gravity=13.08 densegas.ambient_density=1.2 densegas.gas_density=4.8
         densegas.stop_time=5
    CHECK ${check_dam_break} dam --time 5 --direction x --position 50
          --surface-lo 2 --surface-hi 1 --gravity 9.81 ${wet_bounds})
# A cfl that is not the default: half the step, so twice the steps. The check
# pins the first step, from the dry-side dam break (FLUME's check): the time
# after one step is cfl / (c1 / dx + c1 / dy), c1 = sqrt(g' h1).
densegas_add_regtest(dam_break_first_step_cfl NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.init.dam_depth=0 densegas.cfl=0.25 densegas.max_step=1 densegas.dry_depth=0
    CHECK ${check_dam_break} dam --direction x --position 50
          --surface-lo 2 --surface-hi 0 --gravity 4.905 --first-step-cfl 0.25)
# The largest cfl, 1, is accepted: the same check of the first step.
densegas_add_regtest(dam_break_first_step_cfl_one NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.init.dam_depth=0 densegas.cfl=1 densegas.max_step=1 densegas.dry_depth=0
    CHECK ${check_dam_break} dam --direction x --position 50
          --surface-lo 2 --surface-hi 0 --gravity 4.905 --first-step-cfl 1)

# --- Time control and output ---------------------------------------------------
set(check_files ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/check_files.py)
# max_step = 3 with plot_int = 2: plotfiles of steps 0, 2 and 3 (the last).
densegas_add_regtest(steps_max_step_plot_int NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.max_step=3 densegas.plot_int=2
    CHECK ${check_files} dam --steps 0 2 3)
# A dam at the centre of the last cell, 99.875 m, is allowed: that cell alone
# is on the high side.
densegas_add_regtest(steps_dam_at_last_centre NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.init.dam_position=99.875 densegas.max_step=0
    CHECK ${check_dam_break} dam --direction x --position 99.875
          --surface-lo 2 --surface-hi 1 --initial-only)
# No gas: nothing limits the step, so one step lands on stop_time.
densegas_add_regtest(steps_no_gas NPROCS 1
    INPUTS ${CMAKE_CURRENT_SOURCE_DIR}/Skeleton/inputs
    ARGS densegas.stop_time=2.5
    CHECK ${check_files} skel --steps 0 1 --last-time 2.5)
# max_step = 0 and stop_time = 0: no step, and one plotfile.
densegas_add_regtest(steps_max_step_zero NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.max_step=0
    CHECK ${check_files} dam --steps 0)
densegas_add_regtest(steps_stop_time_zero NPROCS 1
    INPUTS ${dam_inputs}
    ARGS densegas.stop_time=0
    CHECK ${check_files} dam --steps 0)

# --- Inputs of the layer that must abort ----------------------------------------
# One test per check of these keys in Source/DG_Inputs.cpp.
densegas_add_abort_test(abort_gas_density_missing EXPECT "densegas\\.gas_density is required"
    ARGS densegas.n_cell=8\ 8 densegas.prob_hi=8\ 8)
densegas_add_abort_test(abort_gas_density_equal
    EXPECT "densegas\\.gas_density must be greater than densegas\\.ambient_density \\(1\\.225 kg/m3\\).*it is 1\\.225"
    ARGS densegas.n_cell=8\ 8 densegas.prob_hi=8\ 8 densegas.gas_density=1.225)
densegas_add_abort_test(abort_gas_density_below
    EXPECT "densegas\\.gas_density must be greater than densegas\\.ambient_density \\(2 kg/m3\\).*it is 1\\.87"
    ARGS ${ok} densegas.ambient_density=2)
densegas_add_abort_test(abort_gas_density_nan EXPECT "densegas\\.gas_density must be finite"
    ARGS densegas.n_cell=8\ 8 densegas.prob_hi=8\ 8 densegas.gas_density=nan)
densegas_add_abort_test(abort_gas_density_two EXPECT "densegas\\.gas_density needs exactly 1 value; it has 2"
    ARGS densegas.n_cell=8\ 8 densegas.prob_hi=8\ 8 densegas.gas_density=2\ 3)
densegas_add_abort_test(abort_ambient_density_zero EXPECT "densegas\\.ambient_density must be > 0; it is 0"
    ARGS ${ok} densegas.ambient_density=0)
densegas_add_abort_test(abort_ambient_density_inf EXPECT "densegas\\.ambient_density must be finite"
    ARGS ${ok} densegas.ambient_density=inf)
densegas_add_abort_test(abort_gravity_zero EXPECT "densegas\\.gravity must be > 0; it is 0"
    ARGS ${ok} densegas.gravity=0)
densegas_add_abort_test(abort_gravity_negative EXPECT "densegas\\.gravity must be > 0; it is -9\\.81"
    ARGS ${ok} densegas.gravity=-9.81)
densegas_add_abort_test(abort_gravity_nan EXPECT "densegas\\.gravity must be finite"
    ARGS ${ok} densegas.gravity=nan)
# A reduced gravity below the smallest normal number of either precision.
densegas_add_abort_test(abort_reduced_gravity_too_small
    EXPECT "densegas\\.gravity, densegas\\.gas_density and densegas\\.ambient_density give a reduced gravity"
    ARGS ${ok} densegas.gravity=1e-305 densegas.ambient_density=1.8699999)
densegas_add_abort_test(abort_stop_time_negative EXPECT "densegas\\.stop_time must be >= 0; it is -1"
    ARGS ${ok} densegas.stop_time=-1)
densegas_add_abort_test(abort_stop_time_inf EXPECT "densegas\\.stop_time must be finite"
    ARGS ${ok} densegas.stop_time=inf)
densegas_add_abort_test(abort_max_step_negative EXPECT "densegas\\.max_step must be >= 0 and <= 2147483647; it is -1"
    ARGS ${ok} densegas.max_step=-1)
densegas_add_abort_test(abort_max_step_wraps EXPECT "densegas\\.max_step must be .* it is 4294967297"
    ARGS ${ok} densegas.max_step=4294967297)
densegas_add_abort_test(abort_plot_int_negative EXPECT "densegas\\.plot_int must be >= 0 and <= 2147483647; it is -2"
    ARGS ${ok} densegas.plot_int=-2)
densegas_add_abort_test(abort_cfl_zero EXPECT "densegas\\.cfl must be > 0 and <= 1; it is 0"
    ARGS ${ok} densegas.cfl=0)
densegas_add_abort_test(abort_cfl_above_one EXPECT "densegas\\.cfl must be > 0 and <= 1; it is 1\\.01"
    ARGS ${ok} densegas.cfl=1.01)
densegas_add_abort_test(abort_cfl_nan EXPECT "densegas\\.cfl must be finite"
    ARGS ${ok} densegas.cfl=nan)
densegas_add_abort_test(abort_cfl_second_order EXPECT "densegas\\.cfl must be <= 0\\.5 with densegas\\.order = 2; it is 0\\.75"
    ARGS ${ok} densegas.cfl=0.75 densegas.order=2)
# 0.50000001 is 0.5 once stored in single precision; the check is on the value as typed.
densegas_add_abort_test(abort_cfl_second_order_as_typed EXPECT "densegas\\.cfl must be <= 0\\.5 with densegas\\.order = 2; it is 0\\.50000001"
    ARGS ${ok} densegas.cfl=0.50000001 densegas.order=2)
# Steps without a stop time and without gas above the dry depth: nothing would
# set the time step.
densegas_add_abort_test(abort_max_step_no_gas
    EXPECT "densegas\\.max_step without densegas\\.stop_time needs gas to set the time step.*densegas\\.dry_depth \\(1e-06 m\\)"
    ARGS ${ok} densegas.max_step=3)
densegas_add_abort_test(abort_max_step_gas_at_dry_depth
    EXPECT "densegas\\.max_step without densegas\\.stop_time needs gas to set the time step.*densegas\\.dry_depth \\(2 m\\)"
    ARGS ${ok} densegas.max_step=1 densegas.init.depth=1 densegas.init.dam_position=4
         densegas.init.dam_depth=2 densegas.dry_depth=2)
# A depth whose flux would overflow in the first step.
densegas_add_abort_test(abort_init_depth_too_large
    EXPECT "densegas\\.init\\.depth is too large for this build's floating-point precision"
    ARGS ${ok} densegas.init.depth=${too_deep})
densegas_add_abort_test(abort_dam_depth_too_large
    EXPECT "densegas\\.init\\.dam_depth is too large for this build's floating-point precision"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_position=4 densegas.init.dam_depth=${too_deep})
if(DENSEGAS_PRECISION STREQUAL "SINGLE")
    # Finite as typed, not once stored; and a cfl that is 0 once stored.
    densegas_add_abort_test(abort_reduced_gravity_inf_when_stored
        EXPECT "densegas\\.gravity, densegas\\.gas_density and densegas\\.ambient_density give a reduced gravity"
        ARGS ${ok} densegas.gravity=1e39)
    densegas_add_abort_test(abort_init_depth_inf_when_stored EXPECT "densegas\\.init\\.depth must be finite; it is 1e\\+39"
        ARGS ${ok} densegas.init.depth=1e39)
    densegas_add_abort_test(abort_stop_time_inf_when_stored EXPECT "densegas\\.stop_time must be finite; it is 1e\\+39"
        ARGS ${ok} densegas.stop_time=1e39)
    densegas_add_abort_test(abort_cfl_zero_when_stored
        EXPECT "densegas\\.cfl must be > 0 once stored in this build's floating-point precision, where it is 0; it is 1e-50"
        ARGS ${ok} densegas.cfl=1e-50)
endif()
densegas_add_abort_test(abort_order_zero EXPECT "densegas\\.order must be >= 1 and <= 2; it is 0"
    ARGS ${ok} densegas.order=0)
densegas_add_abort_test(abort_order_three EXPECT "densegas\\.order must be >= 1 and <= 2; it is 3"
    ARGS ${ok} densegas.order=3)
densegas_add_abort_test(abort_dry_depth_negative EXPECT "densegas\\.dry_depth must be >= 0; it is -1e-06"
    ARGS ${ok} densegas.dry_depth=-1e-6)
densegas_add_abort_test(abort_dry_depth_inf EXPECT "densegas\\.dry_depth must be finite"
    ARGS ${ok} densegas.dry_depth=inf)
densegas_add_abort_test(abort_init_depth_negative EXPECT "densegas\\.init\\.depth must be >= 0; it is -1"
    ARGS ${ok} densegas.init.depth=-1)
densegas_add_abort_test(abort_init_depth_nan EXPECT "densegas\\.init\\.depth must be finite"
    ARGS ${ok} densegas.init.depth=nan)
set(dam ${ok} densegas.init.depth=2 densegas.init.dam_position=4 densegas.init.dam_depth=1)
densegas_add_abort_test(abort_dam_depth_negative EXPECT "densegas\\.init\\.dam_depth must be >= 0; it is -1"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_position=4 densegas.init.dam_depth=-1)
densegas_add_abort_test(abort_dam_depth_alone EXPECT "densegas\\.init\\.dam_depth needs densegas\\.init\\.dam_position"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_depth=1)
densegas_add_abort_test(abort_dam_direction_alone EXPECT "densegas\\.init\\.dam_direction needs densegas\\.init\\.dam_position"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_direction=y)
densegas_add_abort_test(abort_dam_direction_z EXPECT "densegas\\.init\\.dam_direction must be x or y; it is z"
    ARGS ${dam} densegas.init.dam_direction=z)
densegas_add_abort_test(abort_dam_without_depth EXPECT "densegas\\.init\\.dam_position needs densegas\\.init\\.depth"
    ARGS ${ok} densegas.init.dam_position=4 densegas.init.dam_depth=1)
densegas_add_abort_test(abort_dam_without_dam_depth EXPECT "densegas\\.init\\.dam_position needs densegas\\.init\\.dam_depth"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_position=4)
densegas_add_abort_test(abort_dam_position_nan EXPECT "densegas\\.init\\.dam_position must be finite"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_position=nan densegas.init.dam_depth=1)
# 8 cells of 1 m: centres at 0.5 to 7.5 m. A dam at 0.5 m has no cell below
# it, and one at 7.6 m none at or above it; 7.5 m is allowed (steps_dam_at_last_centre).
densegas_add_abort_test(abort_dam_position_low
    EXPECT "densegas\\.init\\.dam_position must leave a cell centre on each side of the dam: it must be > 0\\.5 and <= 7\\.5 in x; it is 0\\.5"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_position=0.5 densegas.init.dam_depth=1)
densegas_add_abort_test(abort_dam_position_high
    EXPECT "densegas\\.init\\.dam_position must leave a cell centre on each side of the dam: it must be > 0\\.5 and <= 7\\.5 in y; it is 7\\.6"
    ARGS ${ok} densegas.init.depth=2 densegas.init.dam_position=7.6 densegas.init.dam_depth=1
         densegas.init.dam_direction=y)
