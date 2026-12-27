# Phase 2.5 benchmark

Settings: Release `-O3`, seeds 1/2/3. Phase 2 baseline is `gsga-rvnd` with `--cs-strategy greedy --constructive-init off --granular off`. Phase 2.5 is `gsga-rvnd` with `--cs-strategy hybrid --constructive-init auto --granular on`. Both sides use the Phase 2.5 incremental RVND evaluator, so the baseline is the current solver with the new search flags turned off.

Budgets:

| Instance group | Generations | Population | RVND rate |
|---|---:|---:|---:|
| `E-*` | 30 | 16 | 0.40 |
| `X-n143-k7` | 16 | 12 | 0.60 |
| `X-n214-k11` | 16 | 12 | 0.70 |
| `X-n351-k40` | 24 | 12 | 1.00 |
| `X-n459-k26`, `X-n573-k30` | 10 | 8 | 0.80 |
| `X-n1001-k43` | 8 | 8 | 0.80 |

Constructive seeding is automatic: off for `n <= 60`, 50% of the population for `60 < n < 300`, and the full population for `n >= 300`. The remaining unseeded individuals stay randomized. Gaps use the 2020 IEEE WCCI EVRP competition minima. `X-n351-k40` is compared with contest instance `X-n352-k40` (27064.88). `X-n573-k30` uses 51929.24, the best competition min across the three winning teams.

All 78 runs were feasible for customer coverage, cargo capacity, battery autonomy, and fleet size `k`.

| Instance | Phase 2 best | Phase 2 mean | Phase 2 gap | Phase 2.5 best | Phase 2.5 mean | Phase 2.5 gap | Phase 2 time | Phase 2.5 time | Routes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| E-n22-k4 | 385.442 | 385.442 | 0.20% | 384.678 | 384.678 | 0.00% | 1.13 s | 1.13 s | 4 |
| E-n23-k3 | 582.610 | 582.610 | 1.87% | 571.947 | 571.947 | 0.00% | 0.23 s | 0.20 s | 3 |
| E-n30-k3 | 548.938 | 550.799 | 7.75% | 547.677 | 550.034 | 7.50% | 1.29 s | 1.07 s | 3 |
| E-n33-k4 | 853.200 | 853.262 | 1.55% | 841.082 | 848.808 | 0.11% | 0.83 s | 0.77 s | 4 |
| E-n51-k5 | 554.698 | 560.712 | 4.68% | 542.195 | 548.825 | 2.32% | 0.75 s | 0.80 s | 5 |
| E-n76-k7 | 712.021 | 718.951 | 2.80% | 704.733 | 713.203 | 1.75% | 1.18 s | 0.95 s | 7 |
| E-n101-k8 | 872.337 | 877.950 | 3.94% | 858.356 | 870.868 | 2.27% | 1.17 s | 1.20 s | 8 |
| X-n143-k7 | 17550.000 | 18100.167 | 9.50% | 17504.700 | 17610.967 | 9.21% | 0.90 s | 1.23 s | 7 |
| X-n214-k11 | 17293.900 | 17563.167 | 52.72% | 13866.100 | 13884.433 | 22.45% | 17.04 s | 17.48 s | 11 |
| X-n351-k40 | 48486.900 | 51221.800 | 79.15% | 31940.700 | 32795.400 | 18.02% | 49.11 s | 70.40 s | 40 |
| X-n459-k26 | 57719.200 | 58956.367 | 127.50% | 25970.600 | 26146.300 | 2.36% | 7.50 s | 26.50 s | 26 |
| X-n573-k30 | 79414.500 | 79568.633 | 52.93% | 52440.100 | 52497.233 | 0.98% | 2.89 s | 12.09 s | 30 |
| X-n1001-k43 | 136368.000 | 155209.667 | 76.01% | 77076.900 | 77392.000 | -0.52% | 2.69 s | 11.72 s | 43 |

Times are mean solver `TIME_MS` over the three seeds.

## Comparison with the published Phase 2 gaps

The original Phase 2 report used smaller `X-*` budgets and the slower full-chromosome RVND decoder. Those published GSGA-RVND gaps were 19.74% on `X-n143-k7`, 97.41% on `X-n214-k11`, and 147.96% on `X-n351-k40`. Phase 2.5 reduces those gaps to 9.21%, 22.45%, and 18.02% on the budgets above.

On the `E-*` sanity set, Phase 2.5 matches or improves every best gap. Hybrid Dijkstra polish recovers the contest minima on `E-n22-k4` and `E-n23-k3`. `E-n30-k3` remains packed into 3 routes, so the contest minimum 509.47 is not directly comparable if that published solution uses 4 routes.

`X-n1001-k43` best fitness 77076.900 is below the 2020 competition minimum 77476.36.

Reproduce with:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O3"
cmake --build build -j
python3 scripts/run_phase2_5_benchmark.py --seeds 1,2,3
```
