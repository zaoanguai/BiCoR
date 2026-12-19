# BiCoR

**Maintaining Exact Path Skylines for Standing Queries under Edge Deletions**

BiCoR maintains one witness path for each nondominated cost pair of a standing query. Queries sharing a destination reuse a sparse table of lower bounds across graph versions. After a deletion batch, witness postings route affected queries to a bounded contour search. Remaining reachable queries at each destination share a fresh distance computation.

[Paper tables](RESULTS.md) · [Experiment guide](EXPERIMENTS.md) · [Core implementation](core/joint.hpp) · [Pruning and repair](core/projection.hpp)

This repository is a static research snapshot. The main method uses the dominance-enhanced envelope. BiCoR-P uses full interval projection in the separated-failure experiments. The refresh policy is a separate control.

## Quick start

Use 64-bit Linux with Bash, GNU Make, GCC with C++17, Python 3.13, NumPy, GNU coreutils, gzip and tar. The reference environment used GCC 11.4 and the archived replay was tested with Python 3.13 and NumPy 2.5.4. Python assertions and C++ assertions must remain enabled. The two offline commands below require no network, GPU, proprietary solver or external map archive after installing dependencies. Allow roughly 2 GiB of scratch disk for replay.

```bash
git clone --branch v1.0.0 --depth 1 https://github.com/zaoanguai/BiCoR.git
cd BiCoR
sha256sum --quiet -c SHA256SUMS
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
./reproduce.sh records
./reproduce.sh smoke
```

- **records** rebuilds the results from recorded per-batch measurements, regenerates the chain workloads, checks the synthetic scan identities, runs the diamond construction and verifies the output against the reference CSVs and [all eight tables](RESULTS.md). The final line should read `Tables 1–8 reproduced.` The output directory is printed at startup.
- **smoke** compiles the solvers, checks 1,000 small graphs against exhaustive simple-path enumeration in each test driver, checks the worked example against [its expected trace](results/example.txt), and runs BiCoR, BiCoR-P and grouped recomputation on a synthetic workload. Expected final line is `Figure 2 and synthetic smoke checks passed.`
- **plots** optionally typesets Figures 3 and 4 into `work/plots/` from the verified CSVs. Install pdfLaTeX, standalone, Libertine, TikZ and PGFPlots 1.18 or later.

The calculations in [Table 2](RESULTS.md) give 25.761 s of update CPU for grouped recomputation and 3.843 s for BiCoR across eight maps. Registration changes the corresponding totals to 29.080 s and 7.451 s. Timings are machine dependent. Use the archived replay for numerical verification and the fresh runs below to measure performance locally.

## Real road networks

The original maps are maintained by the [BOAstar benchmark authors](https://github.com/jorgebaier/BOAstar). Obtain their [Maps archive](https://drive.google.com/file/d/1n95JsiNVCwHpQvu9kWLAlPyOUFkw9_jP/view) under the upstream terms. This repository distributes the experimental query histories and expected frontiers separately. Install curl, unzip and util-linux for map access and CPU affinity.

```bash
./reproduce.sh maps
./reproduce.sh road
```

If Drive requires interactive confirmation, download the ZIP in a browser and run `MAPS_ZIP=/absolute/path/to/Maps.zip ./reproduce.sh maps`. The script extracts only the eight required networks and checks their [SHA-256 digests](inputs/maps.sha256). The **road** test checks all 512 New York queries over 100 batches with BiCoR, Recompute and Grouped L2. It verifies answers, witnesses and nine aggregate work counters for each method.

## Full measurement

After the maps are available, run the following in the repository root.

```bash
JOBS=2 LANES=2 ./reproduce.sh full
```

This is a long CPU experiment with thousands of runs. Reserve a machine with at least 32 GiB of memory for two workers, several GiB of free disk and a large temporary directory. Reduce LANES to 1 on smaller hosts. JOBS controls compilation. LANES limits concurrent single-threaded workers. The new measurements are written to a unique directory under `work/` and the archived measurements remain unchanged. See [the guide](EXPERIMENTS.md) for timing boundaries, method IDs, independent runs and the table-to-file mapping.

## Attribution

The solver files here contain the research implementations used for these comparisons. External algorithm names refer to the algorithms or adaptations documented in [the guide](EXPERIMENTS.md). The map files retain their upstream terms. See [selected references](references.bib) for the underlying algorithms and benchmarks. No rights to redistribute the external road maps are granted here. This snapshot includes no separate software license.
