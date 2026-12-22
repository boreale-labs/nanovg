# Compile check of the backends that need a console SDK or SDL3: one backend per
# configure (-DNANOVG_BACKEND=...), built as an object library, nothing linked or run.
# The GL backend has its own job (ci/gl_compile.c), and so does the core.
#
#   sdlgpu   SDL3's headers (apt: libsdl3-dev)
#   gxm      vitasdk (-DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake)
#   citro3d  devkitARM (-DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/3DS.cmake)
#   deko3d   devkitA64 (-DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake), or on a
#            Switch 2 libounce's and drako3d's (`. $DEVKITPRO/switch2vars.sh`, then
#            aarch64-none-elf-cmake, as the `deko3d-switch2` job does)
#   ps4      the host compiler: the shader arrays are plain data
cmake_minimum_required(VERSION 3.25)
project(nanovg_backends C CXX)

set(NANOVG_BACKEND "" CACHE STRING "sdlgpu, gxm, citro3d, deko3d or ps4")
set(root "${CMAKE_CURRENT_SOURCE_DIR}/..")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_C_STANDARD 99)

add_library(nvg_check OBJECT)
target_include_directories(nvg_check PRIVATE "${root}/src" "${root}/extern/stb")
target_compile_options(nvg_check PRIVATE -Wall)

# The devkitPro toolchain files put their libraries on the search path, not always
# on the include path: add the SDK's headers when they are found.
function(nvg_sdk_include header)
    find_path(NVG_INC_${header} ${header} HINTS ${ARGN})
    if (NVG_INC_${header})
        target_include_directories(nvg_check SYSTEM PRIVATE "${NVG_INC_${header}}")
    endif ()
endfunction()

if (NANOVG_BACKEND STREQUAL "sdlgpu")
    find_package(SDL3 REQUIRED CONFIG)
    target_sources(nvg_check PRIVATE sdlgpu_compile.cpp)
    target_include_directories(nvg_check PRIVATE "${root}/backends/sdlgpu" "${root}/shaders/sdlgpu")
    target_link_libraries(nvg_check PRIVATE SDL3::Headers)
elseif (NANOVG_BACKEND STREQUAL "gxm")
    target_sources(nvg_check PRIVATE gxm_compile.cpp)
    target_include_directories(nvg_check PRIVATE "${root}/backends/gxm")
    target_compile_definitions(nvg_check PRIVATE USE_VITA_SHARK)
elseif (NANOVG_BACKEND STREQUAL "citro3d")
    nvg_sdk_include(citro3d.h /opt/devkitpro/libctru/include)
    # The shader is assembled by picasso (the build of the app does the same); the header
    # the backend includes declares the bytes bin2s makes of it, here only declared.
    find_program(NVG_PICASSO picasso HINTS /opt/devkitpro/tools/bin REQUIRED)
    set(gen "${CMAKE_CURRENT_BINARY_DIR}/gen")
    file(MAKE_DIRECTORY "${gen}")
    execute_process(COMMAND "${NVG_PICASSO}" -o "${gen}/nanovg_citro3d.shbin"
                            "${root}/shaders/citro3d/nanovg_citro3d.v.pica"
                    RESULT_VARIABLE rc)
    if (NOT rc EQUAL 0)
        message(FATAL_ERROR "picasso failed on nanovg_citro3d.v.pica")
    endif ()
    file(WRITE "${gen}/nanovg_citro3d_shbin.h"
         "#pragma once\n#include <3ds/types.h>\nextern const u8 nanovg_citro3d_shbin[];\nextern const u32 nanovg_citro3d_shbin_size;\n")
    target_sources(nvg_check PRIVATE citro3d_compile.cpp)
    target_include_directories(nvg_check PRIVATE "${root}/backends/citro3d" "${gen}")
elseif (NANOVG_BACKEND STREQUAL "deko3d")
    nvg_sdk_include(switch.h /opt/devkitpro/libnx/include /opt/devkitpro/libounce/include)
    nvg_sdk_include(deko3d.hpp /opt/devkitpro/libnx/include /opt/devkitpro/portlibs/switch/include
                    /opt/devkitpro/libounce/include)
    # dk_shaders.h as the app's build makes it: the prebuilt shaders as byte arrays
    set(gen "${CMAKE_CURRENT_BINARY_DIR}/gen")
    file(MAKE_DIRECTORY "${gen}")
    set(header "#pragma once\n#include <cstddef>\n")
    foreach (name fill_vsh fill_aa_fsh fill_fsh)
        file(READ "${root}/shaders/deko3d/prebuilt/${name}.dksh" bytes HEX)
        string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
        string(APPEND header "alignas(8) static const unsigned char dksh_${name}[] = {${bytes}};\n")
    endforeach ()
    file(WRITE "${gen}/dk_shaders.h" "${header}")
    target_sources(nvg_check PRIVATE
        "${root}/backends/deko3d/dk_renderer.cpp"
        "${root}/backends/deko3d/framework/CIntrusiveTree.cpp"
        "${root}/backends/deko3d/framework/CMemPool.cpp"
        "${root}/backends/deko3d/framework/CShader.cpp")
    target_include_directories(nvg_check PRIVATE
        "${root}/backends/deko3d" "${CMAKE_CURRENT_SOURCE_DIR}/stubs" "${gen}")
elseif (NANOVG_BACKEND STREQUAL "ps4")
    target_sources(nvg_check PRIVATE "${root}/backends/ps4/nanovg_ps4.c")
    target_include_directories(nvg_check PRIVATE "${root}/backends/ps4")
else ()
    message(FATAL_ERROR "NANOVG_BACKEND: sdlgpu, gxm, citro3d, deko3d or ps4")
endif ()
