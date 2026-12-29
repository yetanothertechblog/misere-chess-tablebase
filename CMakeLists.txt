cmake_minimum_required(VERSION 3.20)
project(misere_chess_tablebase LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

add_library(tablebase src/index.cpp src/material.cpp src/position.cpp
                      src/solver.cpp src/storage.cpp)
target_include_directories(tablebase PUBLIC src)
# SYSTEM: don't report warnings from the vendored header.
target_include_directories(tablebase SYSTEM PUBLIC third_party/chess)
target_compile_options(tablebase PRIVATE -Wall -Wextra -Wpedantic)

add_executable(solve apps/solve.cpp)
target_link_libraries(solve PRIVATE tablebase)
target_compile_options(solve PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
foreach(name index position solver storage)
  add_executable(test_${name} tests/test_${name}.cpp)
  target_link_libraries(test_${name} PRIVATE tablebase)
  target_compile_options(test_${name} PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME ${name} COMMAND test_${name})
endforeach()
