# evrp-population-metaheuristics

Population-based metaheuristics (GA, BRKGA and GSGA-RVND) for the Electric Vehicle Routing Problem of the IEEE WCCI 2020 competition.

This repository contains the code accompanying the master's dissertation of Ítalo Fernandes Gonçalves at the Institute of Computing, University of Campinas (IC-Unicamp), advised by Prof. Dr. Guilherme Pimentel Telles. The dissertation text itself is kept in a separate private repository.

## Algorithms

- BRKGA: `brkga-simple`, `brkga-dp`, `brkga-opt` (optionally with RVND)
- Genetic algorithm: `ga`
- Greedy Search-based Genetic Algorithm: `gsga`
- GSGA hybridized with RVND: `gsga-rvnd` (`--cs-strategy greedy|dijkstra|dp|hybrid`)

Defaults: normalized constraint penalty (`--penalty normalized`; `legacy` restores the old static weight) and the official fleet rule (`--fleet-rule official`: `VEHICLES` is the minimum number of routes; `cap` restores the historical upper bound).

## Build (Release)

Requirements: CMake >= 3.10, a C++17 compiler (g++).

```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O3"
cmake --build build -j
```

## Tests

```bash
./build/evrp_tests
# or
ctest --test-dir build --output-on-failure
```

## Run one instance

```bash
./build/MasterDegree --algorithm gsga-rvnd --cs-strategy hybrid \
  --instance instances/2020Contest/adapted/E-n22-k4.evrp \
  --seed 1 --protocol official --verify-solution
```

`--protocol official` (alias `--wcci-budget`) uses the IEEE WCCI 2020 budget of `25000 * n` evaluations, where `n = |I| + 1 + |F|` (customers + depot + charging stations). `--protocol fast` uses short wall-clock limits and is only meant for smoke tests.

## Official benchmark, locally

```bash
python3 -m pip install pandas numpy scipy matplotlib

# official protocol: 25000 * n evaluations, seeds 1-20
python3 experiments/run_phase3.py --binary build/MasterDegree --jobs "$(nproc)" \
  --protocol official --suite factorial --seeds 1-20
python3 experiments/analyze_phase3.py --protocol official --suite factorial --seeds 1-20

# charging-station ablation
python3 experiments/run_phase3.py --binary build/MasterDegree --jobs "$(nproc)" \
  --protocol official --suite cs_ablation --seeds 1-20
python3 experiments/analyze_phase3.py --protocol official --suite cs_ablation --seeds 1-20
```

`--suite` accepts `factorial`, `cs_ablation` and `all`. Results go to `experiments/results/`: raw CSV, summaries, Friedman/Holm-Wilcoxon statistics, LaTeX tables and figures. Gaps are computed against the 2020 competition minima and the verified 2022-2026 BKS in `experiments/bks_2020_2026.csv`.

## Official benchmark, on GitHub Actions

The workflow `.github/workflows/benchmark-official.yml` runs only when started manually (`workflow_dispatch`); it never runs on push or pull request. It builds the solver, runs the benchmark in parallel shards (each shard job is limited to 360 minutes), aggregates the results and commits them directly to `main` under `experiments/results/`. The dissertation tables (`.tex`) and figures (`.pdf`) are also written to `experiments/results/dissertation/{tabelas,imagens}`. If the repository secret `PRIVATE_REPO_TOKEN` is set, the workflow then copies those tables and figures into `dissertation/estrutura/{tabelas,imagens}` of the private repository `fernandesitalo/MasterDegree` and commits them to its `main`. The `open_pr` input is kept for compatibility but unused.

From the GitHub page: **Actions -> Official EVRP benchmark -> Run workflow**.

From the command line:

```bash
gh workflow run benchmark-official.yml -R fernandesitalo/evrp-population-metaheuristics \
  -f suite=all -f protocol=official -f seeds=1-20
```

Quick smoke run: `suite=champion_only`, `protocol=fast`, `seeds=1-2`.

The `CI` workflow (`.github/workflows/ci.yml`) builds the Release binaries and runs the unit tests on every push and pull request.

## Layout

- `brkga/`: BRKGA engine and EVRP decoders
- `genetic-algorithm/`: GA / GSGA / GSGA-RVND loop
- `strategies-pieces/`: clustering, crossover, mutation, local search/RVND, charging-station insertion, fleet repair
- `commons/`: instance loading, routes, feasibility, penalty, fleet rule, official verifier
- `instances/`: IEEE WCCI 2020 contest instances (`2020Contest`) and Schneider/Goeke (2014) instances
- `experiments/`: Phase 3 runner, aggregation, analysis, BKS table and results
- `scripts/`: Phase 2 / 2.5 comparison scripts and quick sanity checks
- `docs/`: benchmark notes and the BKS compilation

## Third-party code

The BRKGA engine is **brkgaAPI** by Rodrigo F. Toso and Mauricio G. C. Resende. The official source archive `brkgaAPI-src.tar.gz`, downloaded from <https://mauricio.resende.info/src/brkgaAPI/>, is stored unmodified in `third_party/` (see `third_party/NOTICE`). CMake checks its SHA-256 and extracts it at configure time. It is stored here because the official server returned corrupted downloads to GitHub Actions runners. According to the authors' page, brkgaAPI can be used freely for research purposes; commercial use may require a license. The archive also contains `MTRand.h` (Mersenne Twister), copyright Makoto Matsumoto, Takuji Nishimura and Richard J. Wagner, BSD license.

> R. F. Toso and M. G. C. Resende. A C++ application programming interface for biased random-key genetic algorithms. *Optimization Methods and Software*, 30(1):81-93, 2015.
