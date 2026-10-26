# Set up CMake
cmake_minimum_required(VERSION 3.20)
project(4D-Renderer LANGUAGES CXX C ASM_NASM)

# Set C++ Standart to 17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set Flags
set(CMAKE_ASM_NASM_FLAGS "-f elf64")

# Collect Files
file(GLOB CPP_SOURCES "src/*.cpp")
file(GLOB ASM_SOURCES "src/Assembly/*.asm")

# Add files in executable
add_executable(Main 
    ${CPP_SOURCES}
    ${ASM_SOURCES}
)

# Include dirs
target_include_directories(Main PRIVATE include Include C:/)

# Packages

# CPU Instructions
if(MSVC)
    target_compile_options(Main PRIVATE /arch:AVX2)
else()
    target_compile_options(Main PRIVATE -march=native -O3)
endif()