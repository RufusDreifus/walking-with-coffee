#!/bin/bash
set -eu
g++ -O3 -ffast-math -fopenmp -fPIC -std=c++17 -shared art/mug.cpp -o art/mug.so
