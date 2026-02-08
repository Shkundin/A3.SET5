#!/usr/bin/env bash
set -euo pipefail

mkdir -p build
cmake -S . -B build
cmake --build build -j

# You can tweak parameters below.
./build/hll --B 14 --packed_bits 6 --n 200000 --streams 30 --step 0.05 --seed 123456789 --out data/results/results.csv

python3 scripts/plot_results.py --csv data/results/results.csv --outdir report/figures --variant std
python3 scripts/plot_results.py --csv data/results/results.csv --outdir report/figures --variant packed
