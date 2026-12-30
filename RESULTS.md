# BiCoR results for V41

[Experiment guide](EXPERIMENTS.md) · [Per-history measurements](results/ten/tables/histories.csv) · [Paired intervals](results/ten/tables/effects.csv) · [Routing audit](results/ten/tables/audit.csv)

Run `./reproduce.sh records` to verify these rows from the archived observations. Tables 1, 2 and 4(a) use the same 1,440 timed runs. Tables 3, 4(b) and 5 use separate experiments.

## Table 1 · Initial skylines and affected updates

| Map | Vertices | Arcs | Mean | Max | Hits (seed 17) | Multi (seed 17) |
|---|---:|---:|---:|---:|---:|---:|
| NY | 264,346 | 730,100 | 6.75 | 60 | 722 | 90 |
| BAY | 321,270 | 794,830 | 5.64 | 40 | 780 | 85 |
| COL | 435,666 | 1,042,400 | 4.55 | 50 | 648 | 61 |
| FLA | 1,070,376 | 2,687,902 | 6.83 | 56 | 586 | 63 |
| NW | 1,207,945 | 2,820,774 | 3.66 | 36 | 647 | 48 |
| NE | 1,524,453 | 3,868,020 | 6.20 | 44 | 711 | 85 |
| CAL | 1,890,815 | 4,630,444 | 6.02 | 91 | 686 | 88 |
| LKS | 2,758,119 | 6,794,808 | 8.20 | 82 | 672 | 111 |
| CTR | 14,081,816 | 33,866,826 | 7.82 | 80 | 624 | 87 |
| USA | 23,947,347 | 57,708,624 | 7.05 | 77 | 804 | 103 |

## Table 1 · Update CPU (s)

| Map | Grouped L2 | BOBA\* | BOA\*enh | T-BDA | BDA+ | Adaptive | BiCoR |
|---|---:|---:|---:|---:|---:|---:|---:|
| NY | 2.108 | 3.388 | 2.939 | 3.015 | 2.469 | 0.373 | 0.224 |
| BAY | 2.112 | 3.380 | 2.921 | 2.934 | 2.214 | 0.425 | 0.250 |
| COL | 1.660 | 1.645 | 1.571 | 1.627 | 1.481 | 2.134 | 0.432 |
| FLA | 2.877 | 3.606 | 3.296 | 3.360 | 2.764 | 0.319 | 0.293 |
| NW | 3.137 | 3.719 | 3.588 | 3.716 | 3.217 | 5.878 | 0.865 |
| NE | 2.552 | 3.033 | 2.763 | 2.717 | 2.292 | 0.308 | 0.198 |
| CAL | 5.322 | 3.908 | 3.461 | 3.689 | 2.982 | 2.985 | 0.448 |
| LKS | 4.281 | 3.304 | 2.950 | 3.021 | 2.476 | 0.487 | 0.301 |
| CTR | 20.542 | 3.270 | 2.970 | 3.036 | 2.519 | 0.548 | 0.383 |
| USA | 18.161 | 3.277 | 2.917 | 3.086 | 2.579 | 0.520 | 0.394 |

## Table 1 · Registration and update CPU (s)

| Map | Grouped L2 | BOBA\* | BOA\*enh | T-BDA | BDA+ | Adaptive | BiCoR |
|---|---:|---:|---:|---:|---:|---:|---:|
| NY | 2.473 | 5.125 | 4.337 | 4.436 | 3.665 | 0.776 | 0.630 |
| BAY | 2.507 | 4.976 | 4.232 | 4.247 | 3.220 | 0.839 | 0.662 |
| COL | 1.828 | 2.300 | 2.125 | 2.209 | 2.009 | 2.317 | 0.611 |
| FLA | 3.333 | 5.504 | 4.864 | 4.976 | 4.088 | 0.815 | 0.776 |
| NW | 3.385 | 4.634 | 4.302 | 4.455 | 3.817 | 6.206 | 1.134 |
| NE | 2.989 | 4.783 | 4.202 | 4.210 | 3.479 | 0.786 | 0.648 |
| CAL | 5.751 | 5.665 | 4.949 | 5.211 | 4.192 | 3.525 | 0.863 |
| LKS | 4.724 | 4.925 | 4.266 | 4.359 | 3.599 | 1.020 | 0.728 |
| CTR | 21.257 | 5.748 | 4.607 | 4.632 | 3.920 | 1.710 | 1.150 |
| USA | 19.062 | 6.349 | 4.592 | 4.798 | 4.081 | 2.162 | 1.353 |

## Table 2 · Ten-network comparison

Adaptive denotes our bi-objective adaptation of Adaptive A*. CPU totals use independent medians for each metric. P99 and RSS are medians across maps.

| Method | Init (s) | Update (s) | Total (s) | P99 (ms) | RSS (MiB) |
|---|---:|---:|---:|---:|---:|
| Grouped L2 | 4.566 | 62.751 | 67.309 | 273.16 | 65.2 |
| BOBA\* | 17.303 | 32.532 | 50.008 | 129.41 | 176.5 |
| BOA\*enh | 13.006 | 29.376 | 42.476 | 108.46 | 60.7 |
| T-BDA | 13.308 | 30.201 | 43.533 | 111.69 | 56.7 |
| BDA+ | 11.024 | 24.993 | 36.072 | 82.24 | 58.1 |
| Bi-objective Adaptive A\* | 6.103 | 13.978 | 20.157 | 24.21 | 152.7 |
| BiCoR | 4.714 | 3.788 | 8.556 | 23.72 | 74.3 |

| BiCoR savings against | Update CPU | Total CPU |
|---|---:|---:|
| Grouped L2 | 93.96% | 87.29% |
| BOBA\* | 88.36% | 82.89% |
| BOA\*enh | 87.10% | 79.86% |
| T-BDA | 87.46% | 80.35% |
| BDA+ | 84.84% | 76.28% |
| Bi-objective Adaptive A\* | 72.90% | 57.55% |

## Table 3 · Pairwise comparisons on NY, BAY and COL

| Method | Init (s) | Update (s) | Total (s) | P99 (ms) | RSS (MiB) |
|---|---:|---:|---:|---:|---:|
| BOS-A\* L2 | 12.998 | 22.668 | 35.647 | 255.41 | 19.8 |
| MP+ | 32.484 | 7.072 | 39.188 | 49.08 | 6,379.4 |
| Pairwise repair | 25.102 | 2.706 | 27.753 | 81.36 | 5,030.2 |
| BiCoR | 1.358 | 0.840 | 2.215 | 49.28 | 38.9 |

## Table 4(a) · Internal recomputation control on ten maps

| Method | Fresh preparations | Reverse visits (M) | Update (s) | Total (s) |
|---|---:|---:|---:|---:|
| Recompute | 2,728.3 | 548.54 | 62.861 | 67.334 |
| BiCoR | 92.3 | 14.64 | 3.788 | 8.556 |

## Table 4(b) · Paired component removals on eight maps

The denominator is full BiCoR in this eight-map campaign. Positive changes indicate higher CPU after removal.

| Component removed | Scans (M) | Preparations | Update (s) | Change (%) | Paired 95% interval (%) |
|---|---:|---:|---:|---:|---:|
| Full BiCoR | 5.903 | 81.3 | 3.265 | — | — |
| version reuse | 3.511 | 2,108.3 | 25.411 | +678.40 | [396.00,1043.49] |
| distance guidance | 50.024 | 1,543.7 | 23.069 | +606.66 | [330.64,1024.76] |
| fallback refresh | 6.269 | 97.0 | 3.522 | +7.87 | [4.69,10.03] |
| shared cutoffs | 6.214 | 101.0 | 3.682 | +12.80 | [6.63,18.46] |
| primary limit X | 6.628 | 84.3 | 3.504 | +7.33 | [4.53,9.73] |
| secondary limit Y | 6.423 | 86.3 | 3.447 | +5.58 | [3.11,10.01] |
| interior dominance | 5.971 | 82.3 | 3.335 | +2.16 | [0.41,3.33] |
| both limits | 7.127 | 89.3 | 3.624 | +11.00 | [5.44,19.16] |
| enqueue test | 5.903 | 81.3 | 3.278 | +0.40 | [-1.52,1.79] |
| h_v ordering | 5.910 | 81.7 | 3.336 | +2.18 | [-0.01,3.82] |
| early settlement | 6.075 | 81.3 | 3.373 | +3.32 | [1.60,4.52] |
| traversal checks | 5.926 | 87.3 | 3.430 | +5.06 | [-0.90,20.23] |
| posting index | 5.903 | 81.3 | 5.951 | +82.30 | [47.11,137.15] |

## Table 5(a) · Matched repairs with separated failures

| Workload | Calls | BiCoR (ms) | BiCoR-P (ms) | Saved |
|---|---:|---:|---:|---:|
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

## Table 5(b) · Full updates over 12 histories per workload

| Workload | Fallbacks (BiCoR / BiCoR-P) | BiCoR (s) | BiCoR-P (s) | Saved |
|---|---:|---:|---:|---:|
| Random | 58 / 57 | 3.020 | 2.956 | 2.12% |
| Targeted | 59 / 58 | 3.194 | 3.101 | 2.91% |
