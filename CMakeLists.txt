cmake_minimum_required(VERSION 3.20)
project(misere_chess_tablebase LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

add_library(position src/position.cpp)
target_include_directories(position PUBLIC src)
# SYSTEM: don't report warnings from the vendored header.
target_include_directories(position SYSTEM PUBLIC third_party/chess)
target_compile_options(position PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_executable(test_position tests/test_position.cpp)
target_link_libraries(test_position PRIVATE position)
target_compile_options(test_position PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME position COMMAND test_position)
