# ---------------------------------------------------------------------------
# dense-gas -- top-level CMake build (stand-alone)
#
#   git submodule update --init Submodules/ERF
#   git -C Submodules/ERF submodule update --init --depth 1 Submodules/AMReX
#   git submodule update --init Submodules/FLUME
#   cmake -S . -B build-rel -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-rel -j 8
#   ctest --test-dir build-rel --output-on-failure
#
# AMReX is the one ERF pins: Submodules/ERF/Submodules/AMReX. dense-gas has no
# AMReX pin of its own. The stand-alone build compiles no ERF code.
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.25)   # required by the pinned AMReX

project(densegas
        VERSION 0.1.0
        DESCRIPTION "Two-dimensional shallow-layer solver for heavy gas clouds on AMReX"
        LANGUAGES C CXX)

# AMReX at the pinned commit uses C++20 in its headers.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

option(DENSEGAS_MPI          "Build with MPI"                                       ON)
option(DENSEGAS_TESTING      "AMReX_TESTING + assertions (SNaN fills, as GPU CI)"   OFF)
option(DENSEGAS_ENABLE_TESTS "Register the tests"                                   ON)
option(DENSEGAS_WERROR       "Warnings in dense-gas's own sources are errors"       OFF)

set(DENSEGAS_PRECISION DOUBLE CACHE STRING "Floating-point precision: DOUBLE or SINGLE")
set_property(CACHE DENSEGAS_PRECISION PROPERTY STRINGS DOUBLE SINGLE)

# GPU backend, passed to AMReX. HIP and SYCL need the vendor compiler as
# CMAKE_CXX_COMPILER (ROCm clang++, icpx) and, for HIP, AMReX_AMD_ARCH.
set(DENSEGAS_GPU_BACKEND NONE CACHE STRING "GPU backend: NONE, CUDA, HIP or SYCL")
set_property(CACHE DENSEGAS_GPU_BACKEND PROPERTY STRINGS NONE CUDA HIP SYCL)

# Extra flags for mpiexec in the tests (CI passes --oversubscribe to Open MPI
# so 4-rank tests run on runners with fewer cores).
set(DENSEGAS_MPIEXEC_PREFLAGS "" CACHE STRING "Extra mpiexec flags for the tests")

foreach(opt PRECISION GPU_BACKEND)
    get_property(allowed CACHE DENSEGAS_${opt} PROPERTY STRINGS)
    if(NOT DENSEGAS_${opt} IN_LIST allowed)
        message(FATAL_ERROR "DENSEGAS_${opt}=${DENSEGAS_${opt}} is not one of: ${allowed}")
    endif()
endforeach()

# MPI ranks and GPUs only: FLUME's solver, which advances the gas layer, builds
# without OpenMP. DENSEGAS_OMP=ON, on the command line or left in a build
# directory's cache, stops the configure step.
if(DENSEGAS_OMP)
    message(FATAL_ERROR "DENSEGAS_OMP=ON is not supported: dense-gas builds without OpenMP. "
                        "Remove it from the command line or the cache (cmake -U DENSEGAS_OMP).")
endif()

if(DENSEGAS_GPU_BACKEND STREQUAL "CUDA")
    enable_language(CUDA)
endif()

# --- AMReX (from the ERF submodule) ----------------------------------------
set(DENSEGAS_AMREX_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Submodules/ERF/Submodules/AMReX)
if(NOT EXISTS ${DENSEGAS_AMREX_DIR}/CMakeLists.txt)
    message(FATAL_ERROR
        "AMReX was not found in Submodules/ERF/Submodules/AMReX. Run:\n"
        "  git submodule update --init Submodules/ERF\n"
        "  git -C Submodules/ERF submodule update --init --depth 1 Submodules/AMReX")
endif()

# The gas layer grid is two-dimensional. The build is three-dimensional with boxes
# one cell thick, so the same code can later link with ERF.
set(AMReX_SPACEDIM       3)
set(AMReX_PRECISION      ${DENSEGAS_PRECISION})
set(AMReX_MPI            ${DENSEGAS_MPI})
set(AMReX_OMP            OFF)
set(AMReX_GPU_BACKEND    ${DENSEGAS_GPU_BACKEND})
set(AMReX_FORTRAN        OFF)
set(AMReX_INSTALL        OFF)
set(AMReX_LINEAR_SOLVERS OFF)
set(AMReX_PARTICLES      OFF)
set(AMReX_AMRLEVEL       OFF)
set(AMReX_EB             OFF)
set(AMReX_FFT            OFF)
if(DENSEGAS_TESTING)
    set(AMReX_TESTING    ON)
    set(AMReX_ASSERTIONS ON)
endif()

# SYSTEM: AMReX's headers are not held to dense-gas's warning flags.
add_subdirectory(${DENSEGAS_AMREX_DIR} ${CMAKE_BINARY_DIR}/amrex SYSTEM)
# For AMReXTargetHelpers (setup_target_for_cuda_compilation).
list(APPEND CMAKE_MODULE_PATH ${DENSEGAS_AMREX_DIR}/Tools/CMake)

# MSVC: M_PI and friends need _USE_MATH_DEFINES; NOMINMAX keeps <windows.h>
# from defining min and max macros.
if(WIN32)
    add_compile_definitions(_USE_MATH_DEFINES NOMINMAX)
endif()

# --- FLUME's solver library ---------------------------------------------------
# Only Submodules/FLUME/Source is added: FLUME's own top level would add AMReX
# a second time and register FLUME's tests. flume_lib is built on the AMReX
# above; FLUME's executable is not built (EXCLUDE_FROM_ALL; its binary
# directory is not named flume, where that executable would be written), and FLUME's own
# ERF submodule is not needed. FLUME's sources keep FLUME's warning flags, and
# warnings in them are not errors here.
set(DENSEGAS_FLUME_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Submodules/FLUME)
if(NOT EXISTS ${DENSEGAS_FLUME_DIR}/Source/CMakeLists.txt)
    message(FATAL_ERROR
        "FLUME was not found in Submodules/FLUME. Run:\n"
        "  git submodule update --init Submodules/FLUME")
endif()
# FLUME's sources are tested on the AMReX of the ERF commit FLUME pins.
find_package(Git QUIET)
if(Git_FOUND)
    execute_process(COMMAND ${GIT_EXECUTABLE} -C ${DENSEGAS_FLUME_DIR} rev-parse HEAD:Submodules/ERF
                    OUTPUT_VARIABLE flume_erf OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    execute_process(COMMAND ${GIT_EXECUTABLE} -C ${CMAKE_CURRENT_SOURCE_DIR}/Submodules/ERF rev-parse HEAD
                    OUTPUT_VARIABLE own_erf OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    # The AMReX of FLUME's ERF commit, if this clone of ERF holds that commit,
    # and the AMReX that is checked out.
    set(flume_amrex "")
    if(flume_erf)
        execute_process(COMMAND ${GIT_EXECUTABLE} -C ${CMAKE_CURRENT_SOURCE_DIR}/Submodules/ERF
                                rev-parse --verify --quiet ${flume_erf}:Submodules/AMReX
                        OUTPUT_VARIABLE flume_amrex OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    endif()
    execute_process(COMMAND ${GIT_EXECUTABLE} -C ${DENSEGAS_AMREX_DIR} rev-parse HEAD
                    OUTPUT_VARIABLE own_amrex OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(flume_amrex AND own_amrex)
        if(NOT flume_amrex STREQUAL own_amrex)
            message(WARNING "Submodules/FLUME was tested on AMReX ${flume_amrex} (through the ERF "
                            "commit it pins), and the AMReX built here is ${own_amrex}. Move "
                            "the submodules together.")
        endif()
    elseif(flume_erf AND own_erf AND NOT flume_erf STREQUAL own_erf)
        message(WARNING "Submodules/FLUME pins ERF at ${flume_erf}, and Submodules/ERF is at "
                        "${own_erf}. The two AMReX commits could not be compared, so FLUME's "
                        "solver may be built on an AMReX other than the one it was tested "
                        "with. Move the submodules together.")
    endif()
endif()
set(FLUME_WERROR      OFF)
set(FLUME_GPU_BACKEND ${DENSEGAS_GPU_BACKEND})
add_subdirectory(${DENSEGAS_FLUME_DIR}/Source ${CMAKE_BINARY_DIR}/flume_build EXCLUDE_FROM_ALL SYSTEM)
# As for dense-gas's own library (Source/CMakeLists.txt): keep NaN and infinity.
target_compile_options(flume_lib PRIVATE $<$<CXX_COMPILER_ID:IntelLLVM>:-fp-model=precise>)

add_subdirectory(Source)

# --- Tests ------------------------------------------------------------------
if(DENSEGAS_ENABLE_TESTS)
    enable_testing()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_subdirectory(Tests)
endif()
