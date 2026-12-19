# Reproducing the experiments

## What each command checks

The offline replay uses only the committed archives, C++ code and scripts. It checks invocation order and CPU placement where recorded, per-version work counters, and equality of the regenerated CSVs. It regenerates the artificial chain instances from seeds and tests 52,224 repair inputs against predicted counts. The smoke test and road test actually execute the solvers. The full command reruns every measurement family, including the separate ablation and extended-baseline cohorts. No original project directory is required.

| Paper item | Files relative to this repository | Selection |
|---|---|---|
| Figure 1 | [Maintenance engine](core/joint.hpp), [repair](core/projection.hpp) | Conceptual algorithm diagram |
| Figure 2 | [Example program](core/example.cpp), [trace](results/example.txt) | Without interruption, E, E+ and projection each visit nine edges. Default allowance is six. |
| Table 1 | [Per-network counters](results/main/map.csv), [fixed inputs](results/main/pairs.csv), [network rows](figures/networks.tex) | check, including registration separately |
| Table 2 | [Main](results/main/summary.csv), [additional baselines](results/extended/summary.csv) | check and the b, go and a controls |
| Table 3 | [Transfer steps](results/main/steps.csv), [effects](results/main/effects.csv) | rebuild, ro, rp, gl, glo, d |
| Figure 3 | [Latency](results/main/latency.csv), [plot](figures/latency.tex) | Sorted batch wall times |
| Table 4 | [Per-query controls](results/main/common_summary.csv) | NY, BAY and COL, five repetitions |
| Table 5 | [Stress tests](results/main/summary.csv) | s31, s53, base, far, age, safe5, safe10 and safe30 |
| Table 6 | [Ablation](results/bounds/ablation.csv), [fixed repairs](results/main/fixed.csv) | Change in update time relative to d |
| Figure 4 | [Storage](results/storage.csv), [plot](figures/profiles.tex) | NY and FLA, 32 through 1,024 queries |
| Table 7 | [Multi-run repair](results/main/micro.csv), [calls](results/main/calls.csv) | Identical repair inputs, excludes fallback |
| Table 8 | [Controlled failures](results/main/multi_summary.csv) | K2, K4 and K8 with 4 or 16 pairs |
| Scan analysis | [Diamonds](results/geometry/diamond.csv), [chain predictions](results/geometry/chain_predictions.csv), [correlations](results/main/corr.csv) | Exact counts, area, run count and observed work |

## Method identifiers

The driver in [core/joint.cpp](core/joint.cpp) accepts a workload stem, number of pairs, mode and trace flag. It reads files relative to the run directory. For example, after the road test, enter the printed road test directory and invoke the compiled binary with arguments `NY-check 512 d 0`. The CSV starts with registration at version zero.

- **d** is BiCoR. **c** or **bounded** in the joint driver is BiCoR-P. **o** uses the outer witness envelope. **a** and **b** in the main driver are no-seed and survivor-dominance controls.
- **rebuild** is grouped recomputation. **ro** and **rp** add the outer envelope and projection. **gl** and **glo** denote grouped BOS-A* L2 without and with the outer envelope.
- [Extended drivers](experiments/extended) have their own IDs. **b** is the single-core interleaved BOBA* implementation, **go** its grouped outer-envelope variant, **a** the bi-objective adaptation of Adaptive A*. **ab**, **abo** and **abd** add shared policies with different pruning rules. **re** is a separate recomputation reference. The complete control set is in [the comparison CSV](results/extended/effects.csv).
- [Per-query driver](core/solver.cpp) uses **mp** for MP+, **l2** for independent BOS-A* L2 and **old** for pairwise repair. MP+ includes the implementation's candidate invalidation and regeneration changes. The Adaptive A* and BOBA* comparisons measure these local implementations.
- [Distance controls](core/controls/joint.hpp) use **current** for fresh distances per relevant group and **trivial** for removing distance guidance. **clip** limits bounds to private cutoffs. **nox**, **noy**, **o** remove the primary boundary, secondary boundary and interior dominance, respectively. **defer**, **idorder**, **nofloor** and **goal** vary enqueue filtering, contour order, last-edge floor and early settlement. **p011**, **p101**, **p110** disable pooling, region cap and traversal checks. **broadcast** disables posting-based routing. **refresh** tightens stored bounds on fallback.
- [Geometry drivers](core/geometry) reproduce the separate synthetic scan analysis. The main multi-run timing study uses the main implementation. In the memory-only driver, bounded refers to shared storage.

## Inputs and measurements

The road ZIP contains a graph header with vertex and edge counts followed by ordered pairs of vertex IDs and two integer costs. The loader discards self loops and retains the first arc per ordered pair. Vertex IDs start at one. Each frozen .ref file starts with map tag, number of queries, number of batches, vertex count and edge count. Source and destination pairs follow. Each version contains a count and list of deleted arcs, then a count and list of changed query IDs with the complete new cost vectors. IDs are zero based. The initial version supplies every query. The reference vectors are used for verification outside the measurement interval. Replaying these files fixes ties in workload construction while each solver maintains its own witnesses.

The main workload uses 32 destinations per network, 16 sources per destination and 100 deletion batches. The eight maps are NY, BAY, COL, FLA, NW, NE, CAL and LKS. The initial seed is 17. Additional seeds, distances, rates and cost models are defined by the [suite](experiments/main/run.py) and [loader](core/base.hpp). Artificial corridor and repeated-failure cases are in inputs/repeated.tar.gz. Chain construction is in [design.py](experiments/geometry/design.py). The road reference archive contains 86 histories.

The reference timing runs used a shared Intel Xeon Gold 6330, GCC 11.4 and C++17 at -O3. Each solver used one pinned logical CPU. The main schedule used 32 workers and 12 repetitions per method and map. Table 4 uses a separate three-map cohort. The BOBA* and Adaptive A* controls and the two new distance controls used the same histories in additional timing cohorts, with the stored main reference. Comparisons across cohorts are not paired clock measurements. When rerunning all experiments, the additional suites use the newly measured main reference. The portable launcher sequences the suites and defaults to two workers. The host load, affinity and number of workers may change absolute times.

Each update includes graph edits, routing, connectivity tests, discarded work, repairs, fallback and posting maintenance. File loading and reference checks are excluded. Sum the per-map medians for update CPU. Compute each run's total before taking medians. P99 uses the nearest rank for batch wall time. P99 and incremental resident memory are summarized by medians over runs and maps. Positive savings use 100 × (1 − method/reference). The ablation change instead uses 100 × (disabled/full − 1). Fixed calls share incoming witnesses and allowance. Six alternating timing pairs after warmup are used for separated-run comparisons.

The archives retain per-batch outputs and the invocation records needed to reconstruct the reported aggregates. An additional earlier set of connectivity counters in results/previous.csv is used only to check matching work. The data release excludes machine logs, executable binaries, local paths and manuscript drafts. Changes for packaging are confined to relative includes, an explicit return from a renamed legacy entry point, launch scripts, output locations and validation. The full run is intended for Linux with /proc, CPU affinity and 4 KiB pages. Fresh timing data never overwrite the reference archive.
