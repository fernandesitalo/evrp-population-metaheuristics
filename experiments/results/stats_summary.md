# Phase 3 statistical summary

Friedman test across 8 configurations on 17 instances: chi^2 = 107.5418, p = 2.96932e-20.

Mean ranks (lower is better):

- GSGA-RVND-Hybrid: 1.441
- GSGA-RVND: 1.559
- GSGA: 3.118
- GA: 3.941
- BRKGA-DP: 6.000
- BRKGA-Opt: 6.206
- BRKGA-Opt+RVND: 6.206
- BRKGA-Simple: 7.529

Pairwise Wilcoxon signed-rank tests with Holm-Bonferroni correction:

| A | B | W | p raw | p Holm |
|---|---|---:|---:|---:|
| BRKGA-DP | BRKGA-Opt | 45.000 | 0.1454 | 0.5817 |
| BRKGA-DP | BRKGA-Opt+RVND | 45.000 | 0.1454 | 0.5817 |
| BRKGA-DP | BRKGA-Simple | 10.000 | 0.0006561 | 0.005249 |
| BRKGA-DP | GA | 11.000 | 0.0008392 | 0.005875 |
| BRKGA-DP | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-DP | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-DP | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | BRKGA-Opt+RVND | 0.000 | 1 | 1 |
| BRKGA-Opt | BRKGA-Simple | 34.000 | 0.04477 | 0.2686 |
| BRKGA-Opt | GA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | BRKGA-Simple | 34.000 | 0.04477 | 0.2686 |
| BRKGA-Opt+RVND | GA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| GA | GSGA | 3.000 | 7.629e-05 | 0.0006866 |
| GA | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| GA | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| GSGA | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| GSGA | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| GSGA-RVND | GSGA-RVND-Hybrid | 65.000 | 0.8767 | 1 |
