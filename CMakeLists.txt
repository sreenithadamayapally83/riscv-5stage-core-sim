cmake_minimum_required(VERSION 3.20)
project(Riscv5StageCoreSim VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(riscv_core_lib INTERFACE)
target_include_directories(riscv_core_lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(riscv_sim src/main.cpp)
target_link_libraries(riscv_sim PRIVATE riscv_core_lib)
if(MSVC)
    target_compile_options(riscv_sim PRIVATE /W4 /O2)
else()
    target_compile_options(riscv_sim PRIVATE -O2 -Wall -Wextra)
endif()

enable_testing()
add_executable(riscv_tests
    tests/test_decoder_cache.cpp
    tests/test_pipeline_hazards.cpp
)
target_link_libraries(riscv_tests PRIVATE riscv_core_lib GTest::gtest_main)
if(MSVC)
    target_compile_options(riscv_tests PRIVATE /W4 /O2)
else()
    target_compile_options(riscv_tests PRIVATE -O2 -Wall -Wextra)
endif()

include(GoogleTest)
gtest_discover_tests(riscv_tests)
