#!/bin/bash
set -e
cmake -B build -S .
cmake --build build
cp advancedSearch.txt build/advancedSearch.txt 