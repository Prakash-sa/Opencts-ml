cmake_minimum_required(VERSION 3.16)

project(OpenCTSML VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(OPENCTS_BUILD_TESTS "Build OpenCTS-ML unit tests" ON)

include(GNUInstallDirs)

set(OPENCTS_CORE_SOURCES
  src/core/elmore.cpp
  src/core/io.cpp
  src/core/logger.cpp
  src/core/stats.cpp
)

add_library(opencts_core STATIC)
target_sources(opencts_core PRIVATE ${OPENCTS_CORE_SOURCES})
target_include_directories(
  opencts_core
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
  PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
  target_compile_options(opencts_core PRIVATE -Wall -Wextra -Wpedantic)
elseif (MSVC)
  target_compile_options(opencts_core PRIVATE /W4 /permissive-)
endif()

add_executable(opencts_ml src/main.cpp)
target_link_libraries(opencts_ml PRIVATE opencts_core)

install(TARGETS opencts_ml RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if (OPENCTS_BUILD_TESTS)
  enable_testing()

  add_executable(opencts_tests tests/elmore_tests.cpp)
  target_link_libraries(opencts_tests PRIVATE opencts_core)
  target_compile_definitions(opencts_tests PRIVATE PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

  add_test(NAME elmore COMMAND opencts_tests)
endif()
