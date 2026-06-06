#!/usr/bin/env bash
set -euo pipefail

echo "Compilando y ejecutando tests..."

mkdir -p build
g++ -std=c++17 -Iinclude src/*.cpp tests/*.cpp -lgtest -lpthread -o build/run_tests
echo "Ejecutando tests:"
./build/run_tests
