# Experiment guide for BiCoR v1.1.0

The [quick start](README.md) separates numerical replay from fresh measurements. Run commands from the repository root. Each run writes to a new directory under `work/`. The archived tables and observations remain unchanged.

## Where the results come from

| Manuscript | Measurements and checks |
|---|---|
| Figures 1–2 | [Pipeline](figures/pipeline.tex), [worked example](figures/example.tex), [expected search trace](results/verify/example.txt) |
| Table 1 | [Network rows](figures/networks.tex) and [per-map statistics](results/main/tables/map.csv). Routed and Multi use deletion seed 17. CPU averages three deletion seeds. |
| Table 2 and Figure 3 | [Main summary](results/main/tables/summary.csv), [paired effects](results/main/tables/effects.csv), [batch latency](figures/latency.csv) and [routing comparisons](results/main/tables/ids.csv) |
| Table 3 | [Five per-query and grouped implementations on NY, BAY and COL](results/main/tables/common_summary.csv), five repetitions per map |
| Table 4 and Section 7.4 | [Stress rows](results/rows/stressrows.tex) and [separate query resampling](results/resampled). The first three rows use the main histories. The remaining rows use four repetitions on NY, BAY, FLA and LKS. |
| Table 5 and Section 7.5 | [Ablations](results/rows/ablationrows.tex), [5,051 fixed calls](results/main/tables/fixed.csv), [cutoff comparison](results/main/tables/clipping.csv), [enqueue counts](results/verify/queue.csv) |
| Figure 4 | [Storage](results/storage.csv), [NY](figures/NY.csv) and [FLA](figures/FLA.csv) |
| Table 6(a) | [12,729 matched calls](results/main/tables/calls.csv) and [12 workload summaries](results/main/tables/micro.csv). Only repairs with separated failures and positive remaining allowance enter the timing comparison. |
| Table 6(b) | [Complete histories](results/main/tables/multi_histories.csv) and [summary](results/main/tables/multi_summary.csv), panels `rand` and `frag`. Each workload has 12 histories of 96 batches. |
| Table 7 and Section 7.7 | Panels K2, K4 and K8 in the multi-run summary, [area analysis](results/main/tables/corr.csv) and [chain predictions](results/geometry/tables/chain_predictions.csv) |
| Scan separation and correctness | [Diamond construction](results/geometry/tables/diamond.csv), [exhaustive tests](results/verify/brute.txt), [posting checks](results/verify/postcheck.txt), [roadmap partitions](results/verify/partition.csv) |

## Measurement protocol

The [main scheduler](experiments/main/run.py) fixes 32 destinations per graph, with 16 sources each at 32–64 hops. The eight maps are NY, BAY, COL, FLA, NW, NE, CAL and LKS. The query seed is 17. Deletion seeds 17, 31 and 53 generate 100 batches per history deleting 1% of edges in total. For the separate resampling test, query seeds 31 and 53 generate 512 pairs each on NW, COL and CAL with deletion seed 17. Recompute and BiCoR alternate run order across six repetitions per history. The original measurements yield 87.17% and 52.71% update CPU savings, respectively.

Each of the 144 main blocks contains five solvers and 14 controls pinned to one logical CPU. Within each history we used three rotations of one random order and their reverses. The archived runs used a shared Intel Xeon Gold 6330, GCC 11.4, C++17 and -O3. The original scheduler assigned disjoint worker sets of 36, 6 and 8 cores to the main, auxiliary and synthetic suites. The portable launcher runs the suites sequentially and defaults to two workers. Full execution requires Linux CPU affinity, /proc and 4 KiB pages.

Update CPU covers graph edits, routing, connectivity tests, discarded work, repair, fallback, refresh and posting maintenance. Loading and reference verification are excluded. Registration is added before taking each total. Take medians over repetitions, average over deletion seeds and sum over maps. For batch wall P99 (nearest rank) and peak incremental RSS, take the median across maps at the last step. Savings use 100 × (1 − method/reference). Table 5 uses 100 × (disabled/full − 1). Intervals use 10,000 paired map resamples for the primary results. Figures and percentages use unrounded measurements.

Table 6(a) holds witnesses, bounds and remaining allowance fixed. Each repair ends at completion or interruption and excludes fallback. Table 6(b) includes all updates, single-run repairs, fallback, refresh and posting maintenance. Each solver maintains independent witnesses across batches. All six execution orders are represented. Sum the per-history medians for CPU. The two panels therefore have different denominators. The area quartiles in Section 7.7 refer to the main histories and repeated closures, respectively.

## Implementations

- [BiCoR](core/joint.cpp) uses `d` with a dominance-enhanced envelope, a group work limit, delayed connectivity checks and refresh on fallback. [Repair](core/projection.hpp) uses the two stored distance bounds directly. `bounded` in this executable selects BiCoR-P. `o` uses the outer envelope alone and `b` uses survivor dominance alone.
- [Postings](core/postings.hpp) serve all five main methods. They release deleted lists after routing and use hashed slots for lists longer than eight IDs.
- `rebuild` and `gl` group recomputation by destination with TCS and BOS-A* L2, respectively. [Extended solvers](core/extended.cpp) implement single-core BOBA* and a bi-objective adaptation of Adaptive A*. [Per-query solvers](core/solver.cpp) include BOS-A* L2, MP+ and pairwise repair. MP+ adapts MOPBD* with buffered invalidation and regeneration of pending labels.
- [Distance controls](core/controls/joint.hpp) use `current` for fresh preparation and `trivial` for removing guidance. `frozen` disables refresh and `clip` applies private cutoffs. `nox`, `noy`, `defer`, `idorder`, `goal`, `p110` and `broadcast` control the two limits, enqueue filtering, contour order, early settlement, traversal checks and routing. `eager` is an extra connectivity control.
- The scaling experiment uses `single` for Private. In the separate memory measurement, `bounded` denotes shared storage in the storage driver.

## Inputs and replay

The [road histories](inputs/roads.tar.gz) contain queries, deletions and reference costs. Obtain the original maps separately as described in the README. For each ordered vertex pair the loader retains the first arc and drops self loops. A reference file starts with the map, query count, batch count, vertex count and edge count. Source–destination pairs follow. Each version lists deleted arcs and changed query IDs with their complete new cost vectors. The initial version supplies every query. Vertex IDs start at one and query IDs at zero.

The [offline replay](tools/replay.sh) extracts [observations](results/observations.tar.gz), regenerates synthetic inputs and compares the rebuilt summaries, LaTeX rows, figure data and RESULTS.md. The [audit](tools/audit.py) checks the 11,571 archived online runs across the main, per-query, multi-run and synthetic suites. [Additional checks](tools/check_details.py) verify reachability, fallback counts, P99 and the 72 separate resampling runs. The [queue counter](tools/queue32.py) instruments a separate untimed build during full measurement. The archive retains its aggregate counts. The [smoke tests](tools/check.sh) check small graphs, the shared-edge index and 560 roadmap failures independently of timing.

The [full launcher](tools/full.sh) reruns the measurement suites with frozen road histories, generated chains and an additional fresh query sample. Its resampling output is under `resampled/`. The [query generator](core/draw.cpp) and [schedule](experiments/main/queries.py) also run independently through `./reproduce.sh resample`.
