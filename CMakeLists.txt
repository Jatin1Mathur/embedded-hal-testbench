cmake_minimum_required(VERSION 3.16)
project(embedded_hal_testbench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# SANITIZER: "" (none), "address" (ASan + UBSan) or "thread" (TSan)
set(SANITIZER "" CACHE STRING "Sanitizer to build with: address, thread or empty")

set(WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)

if(SANITIZER STREQUAL "address")
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
elseif(SANITIZER STREQUAL "thread")
  add_compile_options(-fsanitize=thread)
  add_link_options(-fsanitize=thread)
endif()

# ---- Firmware library (target-independent code) ----------------------------
add_library(firmware
  src/temp_sensor.cpp
  src/monitor.cpp
)
target_include_directories(firmware PUBLIC include)
target_compile_options(firmware PRIVATE ${WARNINGS})

# ---- Host-side tests --------------------------------------------------------
option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
  enable_testing()
  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  find_package(Threads REQUIRED)

  add_executable(unit_tests
    tests/test_bitfield.cpp
    tests/test_ring_buffer.cpp
    tests/test_temp_sensor.cpp
    tests/test_monitor.cpp
  )
  target_include_directories(unit_tests PRIVATE ${CMAKE_SOURCE_DIR})
  target_compile_options(unit_tests PRIVATE ${WARNINGS})
  target_link_libraries(unit_tests PRIVATE firmware GTest::gmock_main Threads::Threads)

  include(GoogleTest)
  gtest_discover_tests(unit_tests)
endif()
