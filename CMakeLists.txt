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
    src/engine/Search.cpp
)
target_include_directories(engine PUBLIC include)

add_executable(chess src/main.cpp)
target_link_libraries(chess PRIVATE engine)

add_executable(chess_uci src/uci/main.cpp)
target_link_libraries(chess_uci PRIVATE engine)
if(MINGW)
    target_link_options(chess_uci PRIVATE -static)
endif()

add_executable(perft_tests tests/perft_tests.cpp)
target_link_libraries(perft_tests PRIVATE engine)

find_package(Qt6 COMPONENTS Widgets Concurrent QUIET)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)
    add_executable(chess_gui WIN32
        src/gui/main.cpp
        src/gui/MainWindow.cpp
        src/gui/ChessBoardWidget.cpp
        src/gui/EvalBar.cpp
        include/gui/MainWindow.h
        include/gui/ChessBoardWidget.h
        include/gui/EvalBar.h
    )
    target_link_libraries(chess_gui PRIVATE engine Qt6::Widgets Qt6::Concurrent)
else()
    message(STATUS "Qt6 not found: skipping chess_gui")
endif()
