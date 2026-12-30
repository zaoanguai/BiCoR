# Reproducing BiCoR V41 · v1.2.0

[Quick start](README.md) · [All paper tables](RESULTS.md) · [Ten-network raw measurements](results/ten/observations.tar.gz) · [Supporting observations](results/observations.tar.gz)

Use `./reproduce.sh records` to recover the paper values. Use `./reproduce.sh full` for new timings after preparing all maps. These workflows keep recorded values and new measurements in separate directories.

## Results by experiment

| V41 | Data and scripts |
|---|---|
| Figures 1–2 | [Pipeline](figures/pipeline.tex), [example](figures/example.tex), [search trace](results/verify/example.txt) |
| Tables 1–2 | [Network rows](figures/networks.tex), [map means](results/ten/tables/maps.csv), [summary](results/ten/tables/summary.csv), [paired effects](results/ten/tables/effects.csv), [numeric macros](results/rows/results.tex) |
| Figure 3 | [Batch latency](figures/latency.csv) uses the per-batch median of six repetitions for each of 3,000 batches. |
| Table 3 | [Pairwise comparisons](results/main/tables/common_summary.csv) on NY, BAY and COL, five repetitions per map |
| Figure 4 | [Workload rows](results/rows/stressrows.tex) and [resampled queries](results/resampled). Seed rows use ten maps. The remaining rows use NY, BAY, FLA and LKS with four repetitions. |
| Figure 5 | [Storage](results/storage.csv), [NY](figures/NY.csv) and [FLA](figures/FLA.csv) |
| Table 4(a) | [Recompute and BiCoR](results/rows/controlrows.tex) from the same ten-map blocks as Tables 1–2 |
| Table 4(b) | [Paired ablations](results/rows/ablationrows.tex) on NY through LKS. Additional tests cover [fixed calls](results/main/tables/fixed.csv), [cutoffs](results/main/tables/clipping.csv) and [queue operations](results/verify/queue.csv). |
| Table 5(a) | [12,729 matched calls](results/main/tables/calls.csv) and [workload summaries](results/main/tables/micro.csv). Separated failures with positive remaining allowance, timed before fallback. |
| Table 5(b) | [Full histories](results/main/tables/multi_histories.csv) and [summary](results/main/tables/multi_summary.csv), panels `rand` and `frag`. Each has 12 histories of 96 batches, including fallback, refresh and index maintenance. |
| Figure 6 | Panels K2, K4 and K8 in the multi-run summary, [area analysis](results/main/tables/corr.csv) and [chain predictions](results/geometry/tables/chain_predictions.csv) |
| Correctness | [Additional solvers](results/verify/extra.txt), [diamond](results/geometry/tables/diamond.csv), [exhaustive checks](results/verify/brute.txt), [postings](results/verify/postcheck.txt), [roadmap partitions](results/verify/partition.csv) |

## Ten-network protocol

The [scheduler](experiments/ten/run.py) uses NY, BAY, COL, FLA, NW, NE, CAL, LKS, CTR and USA. Each map has 32 destinations with 16 sources each at 32–64 reverse BFS hops. Query seed 17 fixes 5,120 pairs. Deletion seeds 17, 31 and 53 each remove 1% of the arcs over 100 batches. Every fifth batch targets an edge of a sampled reference path when reachable. A random permutation supplies the rest. Hits and Multi in Table 1 use seed 17. A separate, untimed [trace archive](results/ten/witnesses.tar.gz) records witness paths. The [witness check](experiments/ten/witnesses.py) intersects paths with deleted arcs before each update, verifies the affected IDs and costs, and counts disjoint failed runs. The `ten` command regenerates these traces after timing. CTR is a regional subgraph of USA.

Each of the 180 blocks times eight methods on one pinned core. Three rotations of a shuffled order and their reverses yield six repetitions per map and seed. The original runs used a shared Xeon Gold 6330, GCC 11.4, C++17 and `-O3`. [Per-run rows](results/ten/tables/runs.csv) retain the order and CPU assignment. The [audit](results/ten/tables/audit.csv) compares the number and hash of affected IDs per batch. Each method chooses its own witnesses when costs tie.

Update CPU includes edits, routing, preprocessing, discarded work, repair, fallback, refresh, path recovery and posting changes. Loading and reference checks are excluded. Add registration to each run before aggregating totals. Take medians separately for each metric over six repetitions, average across three histories and sum across maps. For batch wall P99 (nearest rank) and peak incremental RSS, take the median over maps at the last step. Savings equal 100 × (1 − BiCoR/comparator) using unrounded measurements. The [summary script](experiments/ten/summarize.py) draws 10,000 paired map resamples with the histories kept together.

## Methods

All eight configurations share the [witness index](core/postings.hpp). Deleted lists are released after routing. Lists longer than eight IDs use hashed slots. The algorithms are research implementations in a common framework. See the [bibliography](references.bib).

| ID in CSV | Method and implementation |
|---|---|
| `d` | [BiCoR](core/joint.hpp) with shared bounds, a group work limit, delayed connectivity checks, the [dominance-enhanced envelope](core/projection.hpp) and refresh on fallback |
| `gl` | Grouped BOS-A\* L2 shares reverse searches by destination and uses secondary-first forward search. |
| `boba` | [BOBA\*](core/extra.hpp) interleaves forward and backward search on one core. |
| `enh` | [BOA\*enh](core/newsolvers.hpp) uses early completion. |
| `tbda` | [T-BDA](core/newsolvers.hpp) uses a binary heap, one candidate per vertex and reverse searches truncated at extreme costs. |
| `plus` | [BDA+](core/newsolvers.hpp) uses active incoming arcs, a two-level bucket queue and predecessor-free recovery. |
| `adaptive` | [Bi-objective Adaptive A\*](core/extra.hpp) is our adaptation. It starts from BiCoR registration, updates persistent bounds using two scalar searches per pair and fills intervening tradeoffs with BOA\*. |
| `rebuild` | Internal Recompute control. It prepares fresh distances by destination and reruns TCS for affected pairs. |

The [per-query solvers](core/solver.cpp) include BOS-A* L2, MP+ and pairwise repair. MP+ adapts MOPBD* with buffered invalidation and regeneration of pending labels. The separate eight-map study uses 100 × (disabled/full − 1) for Table 4(b). Full BiCoR in this campaign took 3.265 s, compared with 3.788 s in the ten-map campaign.

[Distance controls](core/controls/joint.hpp) use `current` for fresh preparation, `trivial` for removing guidance, `frozen` for disabling refresh and `clip` for private cutoffs. The `nox`, `noy`, `o` and `b` variants remove the primary limit, secondary limit, interior dominance and both limits, respectively. The `defer`, `idorder`, `goal`, `p110` and `broadcast` controls change enqueue tests, contour order, early settlement, traversal checks and routing. In the repair executable, `bounded` selects BiCoR-P. In the storage driver, `bounded` denotes shared storage and `single` denotes private storage.

## Preparing maps

Use the [BOAstar benchmark](https://github.com/jorgebaier/BOAstar) for NY through LKS. `./reproduce.sh maps` requests the upstream [Maps archive](https://drive.google.com/file/d/1n95JsiNVCwHpQvu9kWLAlPyOUFkw9_jP/view) and verifies the [hashes](inputs/maps.sha256). If Drive requires interactive confirmation, download the ZIP and set `MAPS_ZIP=/absolute/path/to/Maps.zip` for this command.

### Large maps

In the data folder linked from the [Purdue benchmark](https://github.com/purduedb/shortest-distance-survey), open `CTR/raw` and `USA/raw`. Copy the following original compressed files to a single directory such as `work/dimacs/`.

```text
USA-road-d.CTR.co.gz
USA-road-d.CTR.gr.gz
USA-road-d.USA.co.gz
USA-road-d.USA.gr.gz
```

Run `./reproduce.sh large` or set `DIMACS_DIR` to that directory. Supply `USA-road-t.USA.gr.gz` locally for offline preparation. Otherwise [the script](tools/large.sh) joins seven [pinned upstream parts](https://github.com/VictorWang712/heap-dijkstra-benchmark/tree/0e9c5974b7d32a26c737f5e717bd7ec04198dcee/data) in order. It checks the [source digests](experiments/ten/sources.sha256), aligns USA distance and time endpoints, then matches CTR coordinates and directed arcs to USA by distance, consuming each match once. It verifies both time streams and both combined graphs against [independent fingerprints](https://doi.org/10.5281/zenodo.24461185) and checks [final digests](experiments/ten/inputs.sha256) before installing the maps under `work/data/`.

### Queries and measurements

The [eight-map cases](inputs/roads.tar.gz) and [large cases](inputs/large-cases.tar.gz) contain queries, deletion batches and reference skylines. For each ordered vertex pair the loader retains the first arc and drops self loops. Vertex IDs start at one and query IDs at zero. Each reference begins with map, query count, batch count, vertex count and arc count. Source–destination pairs follow. Each version lists deletions and changed query IDs with their new cost vectors. The initial version includes every query.

Use Linux CPU affinity, `/proc`, 4 KiB pages, util-linux, curl, unzip and zlib development headers. Keep Python and C++ assertions enabled. Plan for at least 32 GiB RAM and 20 GiB free disk for the two-worker full run. `JOBS` controls compilation and `LANES` controls measurement workers. Both default to two. Reduce `LANES` to one for serial execution.

```bash
./reproduce.sh oracle            # regenerate and compare all 30 reference histories
MAP=USA ./reproduce.sh road      # all eight methods on one history
LANES=2 ./reproduce.sh ten       # new ten-map measurements
LANES=2 ./reproduce.sh support   # ablations and other supporting experiments
LANES=2 ./reproduce.sh resample  # query resampling alone
```

The [offline replay](tools/replay.sh) checks 11,571 supporting runs and 72 resampling runs. The [support archive](results/support/) preserves the earlier eight-map output and its original numbering for exact verification. The [ten-map replay](tools/ten.sh) reads the raw CSVs and command logs, checks method order and work counters and [independently sums CPU times](experiments/ten/independent.py). The [renderer](experiments/ten/render.py) combines both sources into the current [V41 tables](RESULTS.md). The auxiliary `old_work.csv` and `extra_work.csv` supply counter checks only. The ten-map CPU values come from the V41 observations.

For fresh runs, the ten-map directory contains `tables/summary.csv`, `tables/effects.csv` and the other CSVs. Supporting runs write their own report and resampling results. Each directory is unique. Verify the archived material with `sha256sum --quiet -c SHA256SUMS`.
