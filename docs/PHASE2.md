# Phase 2 notes

Phase 2 implements the hybridization and correctness work that Phase 1 left open. The dissertation sources in `dissertation/` are unchanged.

## GSGA + RVND

`LocalSearchRvndImpl` is a Randomized Variable Neighborhood Descent operator over classical EVRP neighborhoods:

- intra-route 2-opt (segment reversal)
- Or-opt of 1–3 consecutive customers, including reversed blocks
- intra-route swap and relocate
- inter-route relocate (shift)
- inter-route swap
- 2-opt* tail exchange

Neighborhoods are shuffled. An improving move is applied and the active set is reset; a neighborhood that finds no accepted improvement is removed from the current pass. Load-capacity checks run before charging-station decoding. Inside GSGA, RVND is applied to a configurable fraction of the population (`--rvnd-rate`, default 0.40), optionally every `--rvnd-period` generations, and as a final polish of the elite solution. Candidate moves are filtered by cargo capacity first and accepted only when the decoded EVRP fitness improves.

The hybrid is selected with `--algorithm gsga-rvnd`. Existing `gsga`, `ga`, and `brkga-*` flags remain available.

## Charging stations and the energy model

Contest and Schneider instances consume `distance * consumptionRate`. Phase 2:

- rewrites `AddChargingStationsDynamicProgramming` with that formula and a floating-point battery DP
- fixes greedy recharge so residual battery stays in energy units after a station visit
- exposes a battery-aware Dijkstra decoder as `AddChargingStationsDijkstra`

`--cs-strategy greedy|dijkstra|dp` selects the decoder. Search chromosomes stay customer-only until decoding; Dijkstra and DP write the chosen station visits into the decoded route so feasibility can be checked on the stored path.

## Fleet-size repair

`MakeFeasibleProposedMethodImpl` now:

1. strips charging stations
2. splits capacity-violating routes
3. merges or relocates customers while the route count exceeds `k`
4. falls back to fleet-aware optimal split and best-fit packing when a `k`-route capacity packing exists

GA, GSGA, and GSGA-RVND call this repair after initialization, crossover, mutation, and local search. `commons/Feasibility` still checks customer coverage without duplicates, cargo capacity, battery autonomy, and fleet size.

On `E-n30-k3`, Phase 1 GSGA finished with 4 routes against filename fleet size 3. Phase 2 repair packs that instance into at most 3 routes.

## Benchmark

`scripts/run_phase2_benchmark.py` compares Phase 2 `gsga` and `gsga-rvnd` on all seven `E-*` instances and on `X-n143-k7`, `X-n214-k11`, and `X-n351-k40`. Results are written under `outputs/phase2-benchmark/` and summarized below after the run.

Phase 2.5 follow-up work is documented in `docs/phase2_5_benchmark.md`. It adds constructive population seeding, incremental granular RVND, and `--cs-strategy hybrid`.

Phase 3 follow-ups:

- tune RVND rate/period and CS strategy on the large `X-*` set
- compare greedy, Dijkstra, DP, and hybrid charging-station insertion under the same RVND budget
- add the hybrid results to the dissertation experimental chapter

## Benchmark results

The full comparison is in `docs/phase2_benchmark.md`. With greedy charging-station insertion, GSGA-RVND improved best fitness on every `E-*` instance and on `X-n143-k7` / `X-n214-k11`. All reported runs were feasible for coverage, capacity, battery, and fleet size. Dijkstra insertion matched the 2020 competition minima on `E-n22-k4`, `E-n23-k3`, and `E-n33-k4`.

## Phase 2.5

Phase 2.5 keeps the Phase 2 GSGA-RVND loop and adds three scalability changes for the large `X-*` set:

- randomized Clarke-Wright, nearest-neighbor, and sweep seeds for part of the initial population
- per-route cached RVND evaluation, O(1) distance-delta prefiltering, and granular nearest-neighbor candidate lists
- `--cs-strategy hybrid`: greedy insertion during search, Dijkstra polish on elites and the final best solution

`--cs-strategy greedy|dijkstra|dp` remain available for ablation. `gsga-rvnd` uses hybrid insertion unless `--cs-strategy` is set explicitly.
