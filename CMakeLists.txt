cmake_minimum_required(VERSION 3.20)
project(4D-Renderer LANGUAGES CXX C ASM_NASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE)

# Collect Files
file(GLOB CPP_SOURCES "src/*.cpp")
file(GLOB ASM_SOURCES "src/Assembly/*.asm")

add_executable(Main 
    ${CPP_SOURCES}
    ${ASM_SOURCES}
)

target_include_directories(Main PRIVATE include "C:/")

# Compiler options (Scoped strictly to C++ so NASM doesn't receive -m flags)
if(MSVC)
    target_compile_options(Main PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/arch:AVX2>)
else()
    target_compile_options(Main PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-march=native -O3>)
    target_link_options(Main PRIVATE -mwindows -municode)
endif()

target_link_libraries(Main PRIVATE gdi32 gdiplus)
