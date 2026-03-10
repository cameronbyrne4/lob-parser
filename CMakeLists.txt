cmake_minimum_required(VERSION 3.25)
project(lob_parser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(itch STATIC
  src/decoder.cpp
  src/lob_engine.cpp
)

target_include_directories(itch PUBLIC include)

enable_testing()

add_subdirectory(test)

# Optional Python bindings (require pybind11)
find_package(pybind11 CONFIG QUIET)
if(pybind11_FOUND)
  pybind11_add_module(pyitch
    src/bindings/pyitch.cpp
  )
  target_link_libraries(pyitch
    PRIVATE
      itch
  )
endif()

# Optional benchmarks (require Google Benchmark via vcpkg or system install)
find_package(benchmark CONFIG QUIET)
if(benchmark_FOUND)
  add_executable(lob-bench
    tools/lob_bench.cpp
  )

  # gperftools CPU profiler via vcpkg
  find_package(gperftools CONFIG QUIET)
  target_link_libraries(lob-bench
    PRIVATE
      itch
      benchmark::benchmark
      benchmark::benchmark_main
      $<$<TARGET_EXISTS:gperftools::profiler>:gperftools::profiler>
  )
endif()

# Replay tool for gzip-framed ITCH streams (requires zlib)
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
  add_executable(lob-replay
    tools/lob_replay.cpp
  )
  target_link_libraries(lob-replay
    PRIVATE
      itch
      ZLIB::ZLIB
  )
endif()

