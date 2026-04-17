cmake_minimum_required(VERSION 3.16)

project(Leaf)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
  src/main.cpp
  src/bitboard.cpp
  src/movegen.cpp
  src/perft.cpp
  src/position.cpp
  src/uci.cpp
  src/search.cpp
  src/eval.cpp
  src/hash.cpp
  src/tt.cpp
  src/pst.cpp
  src/nuci.cpp
  src/new_search.cpp
)

add_executable(leaf ${SOURCES})
