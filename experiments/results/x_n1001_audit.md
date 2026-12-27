# X-n1001-k43 official verification

Best Phase 3 solution: `gsga-rvnd` + hybrid CS + RVND, seed 7.

- Reported / official Euclidean distance: **76872**
- Official IEEE WCCI 2020 verifier: feasible
- Routes: 43 / `VEHICLES` 43
- 2020 competition minimum: 77476.36 (gap −0.78%)
- Updated 2022–2026 BKS: 74893.30 (gap +2.64%)

The independent verifier recomputed `sqrt(dx^2+dy^2)` without rounding, confirmed each of the 1000 customers exactly once, cargo capacity, battery ≥ 0 at every node and the depot, and the 43-vehicle limit. Beating 77476.36 therefore holds under the strict official rules. The solution remains above the updated BKS 74893.30.

Reproduce:

```bash
./build/MasterDegree --instance instances/2020Contest/adapted/X-n1001-k43.evrp \
  --verify-solution experiments/results/solutions/X-n1001-k43/gsga-rvnd_hybrid_rvnd_seed7.sol
```
