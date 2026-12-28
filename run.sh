#!/bin/sh
set -eu
mkdir -p build
for bits in 32 64; do
    gcc -m"$bits" -std=c11 -c layout.c -o "build/layout$bits.o"
    echo "Link layout for -m$bits (size column in bytes)"
    nm -S -t d "build/layout$bits.o"
done
gcc -O2 -Wall -Wextra -Werror -std=c11 -m64 bench.c -o build/bench
./build/bench > build/run.csv
python3 summarize.py build/run.csv
