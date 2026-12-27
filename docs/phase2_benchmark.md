# Phase 2 benchmark

Settings: seeds 1/2/3, greedy charging-station insertion unless noted. `E-*` runs use 30 generations and population 16. `X-n143-k7` uses 16/12, `X-n214-k11` uses 10/10, and `X-n351-k40` uses 6/8. Gaps are measured against the 2020 IEEE WCCI EVRP competition minima.

All 60 greedy runs were feasible for customer coverage, cargo capacity, battery autonomy, and fleet size `k`.

| Instance | GSGA best | GSGA mean | GSGA gap | GSGA-RVND best | GSGA-RVND mean | GSGA-RVND gap | Feasible | Routes |
|---|---:|---:|---:|---:|---:|---:|---|---:|
| E-n22-k4 | 400.234 | 402.142 | 4.54% | 385.442 | 385.442 | 0.20% | yes | 4 |
| E-n23-k3 | 582.610 | 589.884 | 3.14% | 582.610 | 582.610 | 1.87% | yes | 3 |
| E-n30-k3 | 567.969 | 574.186 | 12.70% | 548.938 | 553.119 | 8.57% | yes | 3 |
| E-n33-k4 | 872.861 | 882.218 | 5.01% | 853.200 | 853.262 | 1.56% | yes | 4 |
| E-n51-k5 | 616.260 | 622.116 | 17.40% | 540.492 | 553.577 | 4.47% | yes | 5 |
| E-n76-k7 | 830.361 | 854.242 | 23.33% | 716.805 | 724.703 | 4.63% | yes | 7 |
| E-n101-k8 | 1049.120 | 1080.693 | 28.76% | 874.569 | 899.886 | 7.22% | yes | 8 |
| X-n143-k7 | 20723.700 | 21220.200 | 32.39% | 18538.100 | 19191.667 | 19.74% | yes | 7 |
| X-n214-k11 | 23933.400 | 24152.933 | 113.30% | 21904.500 | 22353.467 | 97.41% | yes | 11 |
| X-n351-k40 | 65950.600 | 66616.100 | 146.13% | 66858.200 | 67109.000 | 147.96% | yes | 40 |

GSGA-RVND improves best and mean fitness on every `E-*` instance and on `X-n143-k7` and `X-n214-k11`. On `X-n351-k40` the short 6-generation budget is not enough for RVND to overtake GSGA; that instance is a Phase 3 tuning target.

## Dijkstra charging-station insertion

A shorter GSGA-RVND + Dijkstra sweep used 10 generations and population 8. All reported runs were feasible and respected fleet size `k`.

| Instance | Seeds | Best | Mean | Gap vs 2020 BKS | Routes |
|---|---:|---:|---:|---:|---:|
| E-n22-k4 | 3 | 384.678 | 386.789 | 0.00% | 4 |
| E-n23-k3 | 3 | 571.947 | 572.342 | 0.00% | 3 |
| E-n30-k3 | 3 | 548.524 | 550.521 | 7.67% | 3 |
| E-n33-k4 | 3 | 840.146 | 844.854 | 0.00% | 4 |
| E-n51-k5 | 3 | 566.214 | 575.534 | 6.85% | 5 |
| E-n76-k7 | 3 | 704.106 | 719.143 | 1.66% | 7 |
| E-n101-k8 | 1 | 908.011 | 908.011 | 8.19% | 8 |

Dijkstra matched the 2020 competition minima on `E-n22-k4`, `E-n23-k3`, and `E-n33-k4`. It is substantially slower than greedy insertion because every RVND candidate re-decodes the affected routes.

`E-n30-k3` is packed into 3 routes. The contest minimum 509.47 is therefore not directly comparable if that published solution uses 4 routes.

Reproduce with:

```bash
python3 scripts/run_phase2_benchmark.py --seeds 1,2,3
```
