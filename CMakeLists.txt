cmake_minimum_required(VERSION 3.20)
project(ChessEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(engine
    src/engine/Board.cpp
    src/engine/MoveGen.cpp
    src/engine/Game.cpp
)
target_include_directories(engine PUBLIC include)

add_executable(chess src/main.cpp)
target_link_libraries(chess PRIVATE engine)

add_executable(perft_tests tests/perft_tests.cpp)
target_link_libraries(perft_tests PRIVATE engine)
