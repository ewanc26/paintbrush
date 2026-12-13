cmake_minimum_required(VERSION 3.16)
project(paintbrush LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ZLIB REQUIRED)

add_executable(paintbrush
  src/support_notice.cpp
  src/main.cpp
  src/image.cpp
  src/canvas.cpp
  src/painter.cpp
  src/assembler.cpp
  src/compiler.cpp)
target_link_libraries(paintbrush PRIVATE ZLIB::ZLIB)
if(NOT MSVC)
  target_compile_options(paintbrush PRIVATE -Wall -Wextra)
endif()

install(TARGETS paintbrush RUNTIME DESTINATION bin)

enable_testing()

add_executable(support_notice_test tests/support_notice_test.cpp src/support_notice.cpp)
add_test(NAME support_notice COMMAND support_notice_test)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME differential
  COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/scripts/run_differential_tests.py
          --binary $<TARGET_FILE:paintbrush>)
add_test(NAME tooling
  COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/smoke.py $<TARGET_FILE:paintbrush>)
add_test(NAME donut
  COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/scripts/check_donut_canonical.py
          $<TARGET_FILE:paintbrush>)
