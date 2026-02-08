\
    @echo off
    if not exist build mkdir build
    cmake -S . -B build
    cmake --build build --config Release

    build\Release\hll.exe --B 14 --packed_bits 6 --n 200000 --streams 30 --step 0.05 --seed 123456789 --out data/results/results.csv

    python scripts\plot_results.py --csv data/results/results.csv --outdir report\figures --variant std
    python scripts\plot_results.py --csv data/results/results.csv --outdir report\figures --variant packed
