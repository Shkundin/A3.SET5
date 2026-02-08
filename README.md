# SET 5 — A3 (HyperLogLog)

Репозиторий содержит:
- `src/` — C++ реализация RandomStreamGen, HashFuncGen и HyperLogLog + улучшение (packed registers)
- `data/results/` — результаты экспериментов (CSV)
- `scripts/` — построение графиков (Graph 1 и Graph 2)
- `report/` — отчёт и картинки

## Требования из условия
- Поток строк длиной до 30, символы: A-Z, a-z, 0-9, '-'  
- Hash: U -> 2^32  
- HyperLogLog + точное Ft0  
- График 1: Nt vs Ft0  
- График 2: E(Nt) ± σNt  
- Сравнение с теорией sqrt(1.04/2^B), sqrt(1.3/2^B)  
- (Опционально) улучшение и повтор анализа

## Build (CMake)
```bash
mkdir -p build
cmake -S . -B build
cmake --build build -j
```

## Run experiments
```bash
./build/hll --B 14 --packed_bits 6 --n 200000 --streams 30 --step 0.05 --seed 123456789 --out data/results/results.csv
```

## Build graphs
```bash
python3 -m pip install -r scripts/requirements.txt
python3 scripts/plot_results.py --csv data/results/results.csv --outdir report/figures --variant std
python3 scripts/plot_results.py --csv data/results/results.csv --outdir report/figures --variant packed
```

## One-command run
Linux/macOS:
```bash
bash experiments/run_all.sh
```
Windows:
```bat
experiments\run_all.bat
```
