# BiCoR measurement results

All CPU entries use seconds except for fixed repair calls. Batch P99 uses milliseconds. Memory uses MiB. Negative changes in the ablation table mean less CPU when disabled.

## Table 1. Network inputs and results

| Map | V | E | Mean | Max | Hits | Multi | R update | L2 update | BiCoR update | R total | L2 total | BiCoR total |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| NY | 264,346 | 730,100 | 6.75 | 60 | 722 | 90 | 2.166 | 2.196 | 0.224 | 2.533 | 2.584 | 0.623 |
| BAY | 321,270 | 794,830 | 5.64 | 40 | 780 | 85 | 2.208 | 2.304 | 0.260 | 2.608 | 2.724 | 0.687 |
| COL | 435,666 | 1,042,400 | 4.55 | 50 | 648 | 61 | 1.505 | 1.604 | 0.419 | 1.667 | 1.778 | 0.591 |
| FLA | 1,070,376 | 2,687,902 | 6.83 | 56 | 586 | 63 | 3.029 | 3.026 | 0.290 | 3.508 | 3.510 | 0.800 |
| NW | 1,207,945 | 2,820,774 | 3.66 | 36 | 647 | 48 | 3.299 | 3.519 | 0.938 | 3.567 | 3.832 | 1.248 |
| NE | 1,524,453 | 3,868,020 | 6.20 | 44 | 711 | 85 | 2.781 | 2.829 | 0.204 | 3.237 | 3.286 | 0.682 |
| CAL | 1,890,815 | 4,630,444 | 6.02 | 91 | 686 | 88 | 6.998 | 6.579 | 0.551 | 7.495 | 7.079 | 1.092 |
| LKS | 2,758,119 | 6,794,808 | 8.20 | 82 | 672 | 111 | 5.977 | 5.785 | 0.378 | 6.581 | 6.402 | 0.959 |

## Table 2. Main results

| Method | Init | Updates | Total | P99 | RSS |
|---|---|---|---|---|---|
| Recompute | 3.238 | 27.963 | 31.196 | 214.61 | 47.8 |
| Grouped L2 | 3.289 | 27.841 | 31.195 | 216.87 | 56.3 |
| BOBA* | 13.475 | 29.529 | 43.317 | 162.66 | 149.7 |
| Adaptive A* | 3.778 | 15.119 | 18.925 | 38.32 | 136.3 |
| BiCoR | 3.431 | 3.265 | 6.682 | 33.61 | 66.4 |

## Table 3. Per-query comparison

| Method | Init | Updates | Total | P99 | RSS |
|---|---|---|---|---|---|
| BOS-A* L2 | 12.998 | 22.668 | 35.647 | 255.41 | 19.8 |
| MP+ | 32.484 | 7.072 | 39.188 | 49.08 | 6,379.4 |
| Pairwise repair | 25.102 | 2.706 | 27.753 | 81.36 | 5,030.2 |
| Recompute | 1.162 | 7.479 | 8.576 | 109.58 | 19.0 |
| BiCoR | 1.358 | 0.840 | 2.215 | 49.28 | 38.9 |

## Table 4. Workloads

| History | Routed | Recompute | BiCoR | Saved |
|---|---|---|---|---|
| Seed 17 | 1.33% | 24.019 | 3.497 | 85.4% |
| Seed 31 | 1.26% | 31.631 | 3.473 | 89.0% |
| Seed 53 | 1.30% | 28.240 | 2.824 | 90.0% |
| 32–64 hops, 1% | 1.50% | 3.921 | 0.286 | 92.7% |
| 96–128 hops, 1% | 4.17% | 50.294 | 6.967 | 86.1% |
| 80–112 hops, 2% | 6.19% | 68.874 | 15.452 | 77.6% |
| 32–64 hops, 5% | 5.95% | 15.348 | 3.878 | 74.7% |
| 6 hits per batch | 4.69% | 0.289 | 0.060 | 79.2% |
| 13 hits per batch | 10.16% | 0.612 | 0.186 | 69.5% |
| 38 hits per batch | 29.69% | 1.836 | 0.880 | 52.1% |

## Table 5. Component ablations

| Removed | Scans (M) | Preparations | Updates | Change (%) | 95% interval |
|---|---|---|---|---|---|
| Full BiCoR | 5.903 | 81.3 | 3.265 | — | — |
| version reuse | 3.511 | 2,108.3 | 25.411 | +678.40 | $[396.00,1043.49]$ |
| distance guidance | 50.024 | 1,543.7 | 23.069 | +606.66 | $[330.64,1024.76]$ |
| fallback refresh | 6.269 | 97.0 | 3.522 | +7.87 | $[4.69,10.03]$ |
| shared cutoffs | 6.214 | 101.0 | 3.682 | +12.80 | $[6.63,18.46]$ |
| primary limit $X$ | 6.628 | 84.3 | 3.504 | +7.33 | $[4.53,9.73]$ |
| secondary limit $Y$ | 6.423 | 86.3 | 3.447 | +5.58 | $[3.11,10.01]$ |
| interior dominance | 5.971 | 82.3 | 3.335 | +2.16 | $[0.41,3.33]$ |
| both limits | 7.127 | 89.3 | 3.624 | +11.00 | $[5.44,19.16]$ |
| enqueue test | 5.903 | 81.3 | 3.278 | +0.40 | $[-1.52,1.79]$ |
| $h_v$ ordering | 5.910 | 81.7 | 3.336 | +2.18 | $[-0.01,3.82]$ |
| early settlement | 6.075 | 81.3 | 3.373 | +3.32 | $[1.60,4.52]$ |
| traversal checks | 5.926 | 87.3 | 3.430 | +5.06 | $[-0.90,20.23]$ |
| posting index | 5.903 | 81.3 | 5.951 | +82.30 | $[47.11,137.15]$ |

## Table 6(a). Matched multi-run calls

| History | Calls | BiCoR (ms) | BiCoR-P (ms) | Saved |
|---|---|---|---|---|
| Random | 2,273 | 454.08 | 421.81 | 7.11% |
| Targeted | 4,917 | 866.55 | 801.63 | 7.49% |
| Seed 17 | 618 | 119.52 | 113.08 | 5.38% |
| Seed 31 | 633 | 124.78 | 118.29 | 5.21% |
| Seed 53 | 669 | 111.07 | 103.64 | 6.69% |
| 96–128 hops | 505 | 701.86 | 654.75 | 6.71% |
| 80–112 hops | 801 | 1,383.01 | 1,269.68 | 8.19% |
| 5% deletion | 458 | 196.51 | 184.93 | 5.89% |
| 38 hits | 139 | 34.22 | 33.01 | 3.55% |
| Road | 436 | 191.61 | 180.85 | 5.62% |
| Independent | 341 | 35.83 | 33.72 | 5.89% |
| Negative | 939 | 401.72 | 368.14 | 8.36% |

## Table 6(b). Complete online histories

| Workload | Recompute (s) | BiCoR (s) | BiCoR-P (s) | Saved |
|---|---|---|---|---|
| Random | 30.859 | 3.020 | 2.956 | 2.12% |
| Targeted | 32.918 | 3.194 | 3.101 | 2.91% |

## Table 7. Controlled failures

| Runs | One source (%) | Four sources (%) | BiCoR fallbacks | BiCoR-P fallbacks |
|---|---|---|---|---|
| 2 | 14.16 | 15.80 | 243 | 0 |
| 4 | 18.32 | 15.72 | 324 | 0 |
| 8 | 16.90 | 8.68 | 328 | 167 |

## Savings relative to each baseline

| Method | Update CPU saved | Paired 95% interval | Total CPU saved |
|---|---|---|---|
| Recompute | 88.33% | [81.29, 92.13]% | 78.58% |
| Grouped L2 | 88.27% | [81.88, 91.94]% | 78.58% |
| BOBA* | 88.94% | [84.08, 92.45]% | 84.58% |
| Adaptive A* | 78.41% | [51.18, 84.23]% | 64.70% |
