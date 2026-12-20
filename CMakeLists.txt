cmake_minimum_required(VERSION 3.24)
project(4D-Renderer LANGUAGES CXX C ASM_NASM CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_ARCHITECTURES native)

add_compile_definitions(UNICODE _UNICODE)
find_package(CUDAToolkit REQUIRED)

file(GLOB CPP_SOURCES "src/*.cpp")
file(GLOB ASM_SOURCES "src/Assembly/*.asm")
file(GLOB CUDA_SOURCES "src/Cuda/*.cu")

add_executable(Main WIN32
    ${CPP_SOURCES}
    ${ASM_SOURCES}
    ${CUDA_SOURCES}
)

set_target_properties(Main PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
)

target_include_directories(Main PRIVATE include "C:/")
target_include_directories(Main PRIVATE include "C:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v13.5/include/")

if(MSVC)
    target_compile_options(Main PRIVATE 
        $<$<COMPILE_LANGUAGE:CXX>:/arch:AVX2>
        $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/arch:AVX2>
    )
else()
    target_compile_options(Main PRIVATE 
        $<$<COMPILE_LANGUAGE:CXX>:-march=native -O3>
        $<$<COMPILE_LANGUAGE:CUDA>:-O3 -Xcompiler=-march=native>
    )
    target_link_options(Main PRIVATE -mwindows -municode)
endif()

target_link_libraries(Main PRIVATE 
    gdi32 
    gdiplus 
    CUDA::cudart
)