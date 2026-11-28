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
set(ok densegas.n_cell=8\ 8 densegas.prob_hi=8\ 8)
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
else()
    set(one_step 1.0000000000000002)
    set(too_big 1e308)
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
    ARGS densegas.n_cell=4194304\ 4194304 densegas.prob_hi=4194304\ 4194304 densegas.max_grid_size=1)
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
