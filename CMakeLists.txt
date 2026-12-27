cmake_minimum_required(VERSION 3.20)

project(f15 LANGUAGES CXX)

set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Virtual-overlay gfx trampolines: start/end/egame far-call into f15.exe's
# gfx_impl.c at runtime. f15 itself links gfx_impl.c directly instead.
set(NOASM_GFX_SOURCES
    ${SRC_DIR}/noasm/slottram.c
    ${SRC_DIR}/noasm/ovlpatch.c
    ${SRC_DIR}/compat64/egregsh.c
)

# Shared gfx-slot / timer / misc / file / pic / overlay basics — the same C
# implementations every program's NO_ASM build routes its slots through.
set(SHARED_SLOT_SOURCES
    ${SRC_DIR}/noasm/drawimpl.c
    ${SRC_DIR}/noasm/miscimpl.c
    ${SRC_DIR}/noasm/ovlimpl.c
    ${SRC_DIR}/noasm/picimpl.c
    ${SRC_DIR}/noasm/timer.c
    ${SRC_DIR}/noasm/file_io.c
    ${SRC_DIR}/shared/files.c
    ${SRC_DIR}/shared/pictures.c
)

# String and memory helpers, and the data of the assembly modules. egame has its own
# in egdraw.c and egstubs.c, so it omits these.
set(SHARED_TEXT_SOURCES
    ${SRC_DIR}/shared/text.c
    ${SRC_DIR}/shared/memory.c
    ${SRC_DIR}/noasm/asmdata.c
)

set(SHARED_SOURCES
    ${SHARED_SLOT_SOURCES}
    ${SHARED_TEXT_SOURCES}
)

set(START_SOURCES
    ${SRC_DIR}/stmain.c
    ${SRC_DIR}/stmissn.c
    ${SRC_DIR}/stsprit.c
    ${SRC_DIR}/stpilot.c
    ${SRC_DIR}/stterr.c
    ${SRC_DIR}/st3dload.c
    ${SRC_DIR}/stgen.c
    ${SRC_DIR}/stdata.c
    ${SHARED_SOURCES}
    ${NOASM_GFX_SOURCES}
)

set(EGAME_SOURCES
    ${SRC_DIR}/egmain.c
    ${SRC_DIR}/egskygnd.c
    ${SRC_DIR}/egframe.c
    ${SRC_DIR}/eg3dview.c
    ${SRC_DIR}/eg3dproj.c
    ${SRC_DIR}/eg3dgrid.c
    ${SRC_DIR}/eg3dload.c
    ${SRC_DIR}/eg3dmap.c
    ${SRC_DIR}/eg3dvp.c
    ${SRC_DIR}/eg3dcam.c
    ${SRC_DIR}/egflight.c
    ${SRC_DIR}/egthreat.c
    ${SRC_DIR}/egcombat.c
    ${SRC_DIR}/egtacmap.c
    ${SRC_DIR}/egdraw.c
    ${SRC_DIR}/egscope.c
    ${SRC_DIR}/egtarget.c
    ${SRC_DIR}/egmath.c
    ${SRC_DIR}/egkeys.c
    ${SRC_DIR}/egdata.c
    ${SRC_DIR}/noasm/egfarbuf.c
    ${SRC_DIR}/noasm/eg3dmath.c
    ${SRC_DIR}/noasm/eghudr.c
    ${SRC_DIR}/noasm/eg3drast.c
    ${SRC_DIR}/noasm/egsys.c
    ${SRC_DIR}/noasm/egtick.c
    ${SRC_DIR}/noasm/eginput.c
    ${SRC_DIR}/noasm/egstubs.c
    ${SHARED_SLOT_SOURCES}
    ${NOASM_GFX_SOURCES}
)

set(END_SOURCES
    ${SRC_DIR}/enmain.c
    ${SRC_DIR}/enworld.c
    ${SRC_DIR}/eninput.c
    ${SRC_DIR}/enaward.c
    ${SRC_DIR}/endbrui.c
    ${SRC_DIR}/endbrf.c
    ${SRC_DIR}/endata.c
    ${SHARED_SOURCES}
    ${NOASM_GFX_SOURCES}
)

set(F15_SOURCES
    ${SRC_DIR}/loader/f15.c
    ${SRC_DIR}/loader/dosfunc.c
    ${SRC_DIR}/loader/biosfunc.c
    ${SRC_DIR}/debug/log.c
    ${SRC_DIR}/loader/overlay.c
    ${SRC_DIR}/loader/f15util.c
    ${SRC_DIR}/noasm/gfx_impl.c
    ${SRC_DIR}/noasm/gfx_blit.c
    ${SRC_DIR}/compat64/gfx_regshim.c
)

add_executable(f15 ${F15_SOURCES})
add_executable(start ${START_SOURCES})
add_executable(egame ${EGAME_SOURCES})
add_executable(end ${END_SOURCES})

# Treat .c files as C++17 (decompiled code uses C++ features)
function(configure_f15_target target_name)
    set_source_files_properties(${ARGN} PROPERTIES LANGUAGE CXX)

    target_include_directories(${target_name} BEFORE PRIVATE
        ${SRC_DIR}/compat64
        ${SRC_DIR}
        ${SRC_DIR}/shared
    )

    target_compile_definitions(${target_name} PRIVATE BUGFIX STRICT_TYPES NO_ASM)
    target_compile_features(${target_name} PRIVATE cxx_std_17)

    if(
        CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
        OR
        (
            CMAKE_CXX_COMPILER_ID MATCHES "Clang"
            AND
            NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
        )
    )
        target_compile_options(${target_name} PRIVATE
            -Wall

            -Wno-unused
            -Wno-unused-variable
            -Wno-unused-parameter
            -Wno-unused-function
            -Wno-unused-but-set-variable
            -Wno-deprecated-declarations
            -Wno-deprecated

            $<$<CXX_COMPILER_ID:Clang>:-ferror-limit=1000>
            $<$<CXX_COMPILER_ID:AppleClang>:-ferror-limit=1000>
            $<$<CXX_COMPILER_ID:GNU>:-fmax-errors=1000>

            -Wno-narrowing
        )

    elseif(
        MSVC
        OR
        CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
    )
        target_compile_options(${target_name} PRIVATE
            /nologo
            /TP
            /W3
            /wd4100  # unreferenced formal parameter
            /wd4101  # unreferenced local variable
            /wd4189  # local variable initialized but not referenced
            /wd4996  # deprecated / unsafe CRT
            /wd4244  # conversion, possible loss of data
            /wd4267  # size_t -> smaller type
            /wd4305  # truncation
            /wd4311  # pointer truncation
            /wd4312  # conversion to pointer of greater size
        )

    else()
        message(WARNING "Unknown C++ compiler: ${CMAKE_CXX_COMPILER_ID}")
    endif()
endfunction()

configure_f15_target(f15 ${F15_SOURCES})
configure_f15_target(start ${START_SOURCES})
configure_f15_target(egame ${EGAME_SOURCES})
configure_f15_target(end ${END_SOURCES})

target_compile_definitions(f15 PRIVATE DEBUG)
