cmake_minimum_required(VERSION 3.25)

project(itch-parser
  VERSION 0.1.0
  DESCRIPTION "ITCH market data feed parser"
  LANGUAGES CXX)

# ------------------------------------------------------------------------------
# Global settings
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)          # -std=c++20, not -std=gnu++20
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # for clangd / IDEs
if(NOT DEFINED CMAKE_COLOR_DIAGNOSTICS)
  set(CMAKE_COLOR_DIAGNOSTICS ON)      # Ninja strips compiler colors otherwise
endif()

get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT is_multi_config AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(ITCH_NATIVE   "Tune for the host CPU (-march=native)"       ON)
option(ITCH_LTO      "Link-time optimization in optimized builds"  ON)
option(ITCH_SANITIZE "Instrument with AddressSanitizer + UBSan"    OFF)
# Warnings as errors: configure with -DCMAKE_COMPILE_WARNING_AS_ERROR=ON.

if(ITCH_LTO)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT ITCH_LTO_SUPPORTED OUTPUT ITCH_LTO_ERROR LANGUAGES CXX)
  if(ITCH_LTO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
  else()
    message(WARNING "ITCH_LTO is ON but LTO is not supported: ${ITCH_LTO_ERROR}")
  endif()
endif()

# ------------------------------------------------------------------------------
# Shared compile/link flags (GCC / Clang)
# ------------------------------------------------------------------------------
add_library(itch_options INTERFACE)

target_compile_options(itch_options INTERFACE
  -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion
  -Wold-style-cast -Wcast-align -Wnon-virtual-dtor -Woverloaded-virtual
  -Wformat=2 -Wimplicit-fallthrough)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(itch_options INTERFACE
    -Wduplicated-cond -Wduplicated-branches -Wlogical-op)
endif()

if(ITCH_NATIVE)
  target_compile_options(itch_options INTERFACE -march=native)
endif()

if(ITCH_SANITIZE)
  target_compile_options(itch_options INTERFACE
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(itch_options INTERFACE -fsanitize=address,undefined)
endif()

# ------------------------------------------------------------------------------
# Targets
#   itch_core   : every src/**/*.cpp except src/main.cpp
#   itch-parser : src/main.cpp linked against itch_core
# ------------------------------------------------------------------------------
set(ITCH_SRC_DIR ${PROJECT_SOURCE_DIR}/src)
set(ITCH_MAIN    ${ITCH_SRC_DIR}/main.cpp)

if(NOT EXISTS ${ITCH_MAIN})
  message(FATAL_ERROR "Entry point not found: ${ITCH_MAIN}")
endif()

# CONFIGURE_DEPENDS re-checks the glob on every build, so new files in src/
# are picked up without a manual re-configure.
file(GLOB_RECURSE ITCH_CORE_SOURCES CONFIGURE_DEPENDS ${ITCH_SRC_DIR}/*.cpp)
list(REMOVE_ITEM ITCH_CORE_SOURCES ${ITCH_MAIN})

# While src/ has no .cpp besides main.cpp (e.g. a header-only parser), itch_core
# is an INTERFACE library so the target always exists for tests/benchmarks.
# Flags are PUBLIC so anything linking itch_core is built with the same
# -march / sanitizer settings.
if(ITCH_CORE_SOURCES)
  add_library(itch_core STATIC ${ITCH_CORE_SOURCES})
  set(core_scope PUBLIC)
else()
  add_library(itch_core INTERFACE)
  set(core_scope INTERFACE)
endif()
add_library(itch::core ALIAS itch_core)
target_include_directories(itch_core ${core_scope} ${ITCH_SRC_DIR})
target_link_libraries(itch_core ${core_scope} itch_options)

add_executable(itch-parser ${ITCH_MAIN})
target_link_libraries(itch-parser PRIVATE itch::core)
