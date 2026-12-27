# Phase 3 notes

Phase 3 unifies Options A and B into one controlled factorial study on the 17 IEEE WCCI 2020 EVRP instances.

## Correctness

- Fleet size is read from the `VEHICLES:` header. `E-n30-k3` therefore uses 4 vehicles, matching the official contest file and the published 509.47 packing.
- `--time-limit` stops BRKGA, GA, GSGA, and GSGA-RVND on the same wall-clock budget.
- `--cs-strategy greedy|dijkstra|dp|hybrid` is available to every decoder that inserts stations after routing. Hybrid keeps greedy insertion during search and applies Dijkstra polish on elites and the final solution.
- `--local-search rvnd` / `--brkga-rvnd` attach the Phase 2.5 RVND operator to BRKGA-Opt and, optionally, to GA/GSGA.
- `OfficialVerifier` recomputes Euclidean `sqrt(dx^2+dy^2)` distances without rounding and checks coverage, capacity, battery, and `VEHICLES`.

## Experimental design

`experiments/run_phase3.py` runs seeds 1..10 on all 17 contest instances for eight core configurations:

1. `brkga-simple`
2. `brkga-dp`
3. `brkga-opt` with greedy insertion
4. `brkga-opt` + RVND with hybrid insertion
5. `ga` with greedy insertion
6. `gsga` with greedy insertion
7. `gsga-rvnd` with greedy insertion
8. `gsga-rvnd` with hybrid insertion

A charging-station ablation then compares greedy, DP, Dijkstra, and hybrid insertion under GSGA-RVND on the seven `E-*` instances plus `X-n143-k7`, `X-n214-k11`, and `X-n459-k26`.

Time budgets are 2 s on `E-*`, 6 s on `X-n143-k7` / `X-n214-k11`, and 8 s on the remaining `X-*` instances. Analysis reports gaps against both the official 2020 IEEE WCCI competition minima (`gap_2020_pct`) and the verified 2022–2026 BKS table in `experiments/bks_2020_2026.csv` (`gap_bks_updated_pct`). TAMLS (2024) and BHGA (2024) were paywalled on IEEE Xplore; Woller et al. (2025) and Qin et al. (2026, b-LAHC) are arXiv preprints.

## Reproduction

```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O3"
cmake --build build -j
python3 experiments/run_phase3.py --jobs "$(nproc)"
python3 experiments/analyze_phase3.py
```
