# BiCoR

**Maintaining Exact Path Skylines for Standing Queries under Edge Deletions**

BiCoR maintains one witness path for each nondominated cost pair of a standing query. Queries sharing a destination reuse a sparse table of lower bounds across graph versions. After a deletion batch, witness postings route affected queries to a bounded contour search. Remaining reachable queries at each destination share a fresh distance computation.

[Paper tables](RESULTS.md) · [Experiment guide](EXPERIMENTS.md) · [Core implementation](core/joint.hpp) · [Pruning and repair](core/projection.hpp)

This static snapshot **v1.1.0** corresponds to manuscript revision V37. BiCoR uses the dominance-enhanced witness envelope and refreshes its shared bounds when fallback computes fresh distances. BiCoR-P tests the full projection for separated failures. A single failed run gives identical pruning thresholds. The [earlier snapshot](https://github.com/zaoanguai/BiCoR/tree/v1.0.0) remains available for the earlier protocol.

## Results at a glance

Across eight road networks and three deletion histories per network, BiCoR prepared fresh distances in 244 of 6,355 affected destination groups. Compared with grouped recomputation using the same witness index, it reduced reverse edge visits for distance preparation by 94.1%.

| CPU time (seconds) | Recompute | BiCoR | Savings |
|---|---:|---:|---:|
| All updates | 27.963 | 3.265 | 88.33% |
| Registration and all updates | 31.196 | 6.682 | 78.58% |

Under targeted repeated closures, BiCoR-P saved 7.49% of matched multi-run repair CPU and 2.91% of full update CPU relative to BiCoR. [Table 6](RESULTS.md) reports the two measurements separately.

## Quick start

Use 64-bit Linux with Bash, GNU Make, GCC with C++17, Python 3.13, NumPy, GNU coreutils, gzip and tar. The reference environment used GCC 11.4 and the archived replay was tested with Python 3.13 and NumPy 2.5.4. Python assertions and C++ assertions must remain enabled. The two offline commands below require no network, GPU, proprietary solver or external map archive after installing dependencies. Allow roughly 2 GiB of scratch disk for replay.

```bash
git clone --branch v1.1.0 --depth 1 https://github.com/zaoanguai/BiCoR.git
cd BiCoR
sha256sum --quiet -c SHA256SUMS
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
./reproduce.sh records
./reproduce.sh smoke
```

- **records** reconstructs Tables 1–7 from archived measurements. It checks the plotting data, the complete updates in Table 6(b), 72 resampled-query runs and the synthetic scan identities. Expect `All summaries, manuscript rows and figure data match.`
- **smoke** runs exhaustive checks, the posting-list stress test, the [Figure 2 example](results/verify/example.txt) and the roadmap prefix checks. Expect `All correctness checks match` followed by a temporary directory.
- **plots** typesets Figures 1–4 in `work/plots/` from editable sources and plot data. Install pdfLaTeX, standalone, Libertine, TikZ and PGFPlots 1.18 or later.

Use the archived records to reproduce reported timings. Fresh measurements depend on the host and its load.

## Real road networks

The original maps are maintained by the [BOAstar benchmark authors](https://github.com/jorgebaier/BOAstar). Obtain their [Maps archive](https://drive.google.com/file/d/1n95JsiNVCwHpQvu9kWLAlPyOUFkw9_jP/view) under the upstream terms. This repository distributes the experimental query histories and expected frontiers separately. Install curl, unzip and util-linux for map access and CPU affinity.

```bash
./reproduce.sh maps
./reproduce.sh road
```

If Drive requires interactive confirmation, download the ZIP in a browser and run `MAPS_ZIP=/absolute/path/to/Maps.zip ./reproduce.sh maps`. The script extracts only the eight required networks and checks their [SHA-256 digests](inputs/maps.sha256). The **road** test checks all 512 New York queries over 100 batches with BiCoR, Recompute and Grouped L2. It verifies answers, witnesses and nine aggregate work counters for each method.

Run `LANES=2 ./reproduce.sh resample` to regenerate six query histories and time both methods for Section 7.4. The generator checks the resulting cases against the archived files.

## Full measurement

After the maps are available, run the following in the repository root.

```bash
JOBS=2 LANES=2 ./reproduce.sh full
```

This is a long CPU experiment with thousands of runs. Reserve a machine with at least 32 GiB of memory for two workers, several GiB of free disk and a large temporary directory. Reduce LANES to 1 on smaller hosts. JOBS controls compilation. LANES sets the worker count for the timing suites. The new measurements are written to a unique directory under `work/` and the archived measurements remain unchanged. See [the guide](EXPERIMENTS.md) for timing boundaries, method IDs, independent runs and the table-to-file mapping.

## Attribution

We used OpenAI Codex (GPT-6) to help write portions of the code and polish the language of the manuscript. The authors take responsibility for the work.

The solver files here contain the research implementations used for these comparisons. External algorithm names refer to the algorithms or adaptations documented in [the guide](EXPERIMENTS.md). The map files retain their upstream terms. See [selected references](references.bib) for the underlying algorithms and benchmarks. No rights to redistribute the external road maps are granted here. This snapshot includes no separate software license.
