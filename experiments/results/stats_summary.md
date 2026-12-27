# Phase 3 statistical summary

Friedman test across 8 configurations on 17 instances: chi^2 = 109.6896, p = 1.06502e-20.

Mean ranks (lower is better):

- GSGA-RVND-Hybrid: 1.059
- GSGA-RVND: 1.971
- GSGA: 2.971
- GA: 4.235
- BRKGA-Opt+RVND: 5.471
- BRKGA-DP: 5.706
- BRKGA-Simple: 7.176
- BRKGA-Opt: 7.412

Pairwise Wilcoxon signed-rank tests with Holm-Bonferroni correction:

| A | B | W | p raw | p Holm |
|---|---|---:|---:|---:|
| BRKGA-DP | BRKGA-Opt | 13.000 | 0.001343 | 0.006714 |
| BRKGA-DP | BRKGA-Opt+RVND | 75.000 | 0.9632 | 0.9632 |
| BRKGA-DP | BRKGA-Simple | 12.000 | 0.001068 | 0.006409 |
| BRKGA-DP | GA | 48.000 | 0.1901 | 0.5703 |
| BRKGA-DP | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-DP | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-DP | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | BRKGA-Opt+RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | BRKGA-Simple | 44.000 | 0.1324 | 0.5295 |
| BRKGA-Opt | GA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | BRKGA-Simple | 48.000 | 0.1901 | 0.5703 |
| BRKGA-Opt+RVND | GA | 7.000 | 0.0002899 | 0.002319 |
| BRKGA-Opt+RVND | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Opt+RVND | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| BRKGA-Simple | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| GA | GSGA | 0.000 | 1.526e-05 | 0.0004272 |
| GA | GSGA-RVND | 0.000 | 1.526e-05 | 0.0004272 |
| GA | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| GSGA | GSGA-RVND | 0.000 | 0.0004378 | 0.003064 |
| GSGA | GSGA-RVND-Hybrid | 0.000 | 1.526e-05 | 0.0004272 |
| GSGA-RVND | GSGA-RVND-Hybrid | 3.000 | 7.629e-05 | 0.0006866 |
