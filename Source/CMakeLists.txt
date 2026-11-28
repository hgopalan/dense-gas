# The solver is a library so the executable and later unit tests link the
# same compiled code.
add_library(densegas_lib STATIC
    DG_Inputs.cpp
    DG_Layer.cpp
    DG_Run.cpp)

target_include_directories(densegas_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(densegas_lib PUBLIC flume_lib AMReX::amrex)

add_executable(densegas main.cpp)
target_link_libraries(densegas PRIVATE densegas_lib)

# The Intel compiler's default floating-point model assumes that no value is a
# NaN or an infinity, which would let it remove the checks of the inputs.
target_compile_options(densegas_lib PRIVATE $<$<CXX_COMPILER_ID:IntelLLVM>:-fp-model=precise>)

# Warning flags for dense-gas's own sources only (AMReX is a SYSTEM subdirectory).
foreach(tgt densegas_lib densegas)
    if(MSVC)
        target_compile_options(${tgt} PRIVATE /W4)
        if(DENSEGAS_WERROR)
            target_compile_options(${tgt} PRIVATE /WX)
        endif()
    elseif(DENSEGAS_GPU_BACKEND STREQUAL "NONE")
        target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
        if(DENSEGAS_WERROR)
            target_compile_options(${tgt} PRIVATE -Werror)
        endif()
    endif()
endforeach()

if(DENSEGAS_GPU_BACKEND STREQUAL "CUDA")
    include(AMReXTargetHelpers)
    setup_target_for_cuda_compilation(densegas_lib)
    setup_target_for_cuda_compilation(densegas)
endif()
