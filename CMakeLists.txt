cmake_minimum_required(VERSION 3.16)
project(paintbrush LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ZLIB REQUIRED)

add_library(paintbrush OBJECT
  src/image.cpp
  src/canvas.cpp
  src/painter.cpp
  src/compiler.cpp
  src/assembler.cpp)
target_link_libraries(paintbrush PRIVATE ZLIB::ZLIB)
if(NOT MSVC)
  target_compile_options(paintbrush PRIVATE -Wall -Wextra)
endif()
