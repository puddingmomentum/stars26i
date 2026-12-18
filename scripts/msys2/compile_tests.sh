#!/bin/sh

g++ --std=c++23 -Iinclude -o bin/test_universe.exe tests/test_universe.cpp src/gamestate.cpp src/universe.cpp
