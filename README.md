# BiCoR

**Maintaining Exact Path Skylines for Standing Queries under Edge Deletions**

[Results for V41](RESULTS.md) · [Experiment guide](EXPERIMENTS.md) · [Search implementation](core/joint.hpp) · [Repair rules](core/projection.hpp) · [References](references.bib)

This repository is the **v1.2.0** snapshot for manuscript **V41**. It includes the ten-network comparison, all six comparison methods, the internal recomputation control, paired ablations, projection experiments, editable figures and checks for reproducing the measurements. The [v1.1.0 snapshot](https://github.com/zaoanguai/BiCoR/tree/v1.1.0) preserves the V37 protocol.

BiCoR maintains a witness path for each nondominated cost pair. Queries with the same destination reuse sparse lower bounds across graph versions. After deletions, a witness index routes affected queries to a bounded contour search. BiCoR uses the dominance-enhanced witness envelope and refreshes shared bounds when fallback computes fresh distances. BiCoR-P uses interval projection for separated failures.

## Main comparison

Each method processes 512 standing queries and 100 updates per history. The ten DIMACS networks include CTR and USA. Over 30 histories, BiCoR prepared fresh distances for 277 of 8,182 affected destination groups.

| Method | Update CPU (s) | Including registration (s) |
|---|---:|---:|
| Grouped L2 | 62.751 | 67.309 |
| BOBA\* | 32.532 | 50.008 |
| BOA\*enh | 29.376 | 42.476 |
| T-BDA | 30.201 | 43.533 |
| BDA+ | 24.993 | 36.072 |
| Bi-objective Adaptive A\* | 13.978 | 20.157 |
| **BiCoR** | **3.788** | **8.556** |

BiCoR used 72.90% less update CPU and 57.55% less total CPU than our bi-objective adaptation of Adaptive A*. The [full results](RESULTS.md) distinguish the ten-network Recompute control in Table 4(a) from the separately timed eight-network component removals in Table 4(b).

## Offline reproduction

Use 64-bit Linux, Bash, GNU Make, a C++17 compiler with libstdc++, Python 3.13, GNU coreutils, gzip, tar and diffutils. Allow 2 GiB of scratch space for offline replay. After installing NumPy, the verification commands run locally without downloading road maps.

```bash
git clone --branch v1.2.0 --depth 1 https://github.com/zaoanguai/BiCoR.git
cd BiCoR
sha256sum --quiet -c SHA256SUMS
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
./reproduce.sh records
./reproduce.sh smoke
```

- `records` rebuilds summaries and table rows from archived observations and checks the figure data. The last line should read `Verified all five V41 tables and the data for Figures 3, 4 and 6.`
- `ten-records` runs the ten-network stage alone. It independently reduces all 1,440 timing files and uses the stored supporting rows.
- `smoke` compiles and tests the algorithms, witness index and worked example on small inputs. It ends with `All correctness checks match` and a directory.
- `plots` typesets all six figures in `work/plots/`. Install pdfLaTeX, standalone, Libertine, TikZ and PGFPlots 1.18 or later.

## Rerun on actual maps

Obtain the [BOAstar map archive](https://drive.google.com/file/d/1n95JsiNVCwHpQvu9kWLAlPyOUFkw9_jP/view) and follow the [CTR and USA instructions](EXPERIMENTS.md#large-maps). Upstream terms apply to the maps. Run the following from the repository root.

```bash
MAPS_ZIP=/path/to/Maps.zip ./reproduce.sh maps
./reproduce.sh road
DIMACS_DIR=/path/to/dimacs ./reproduce.sh large
MAP=CTR ./reproduce.sh road
JOBS=2 LANES=2 ./reproduce.sh ten
```

The `road` check uses the first deletion history on NY by default. It runs all eight configurations and compares paths, costs and seven work counters with the archive. The `ten` command measures all ten networks. Use `support` for the separate supporting suites and `full` to run both campaigns. New measurements go into separate directories under `work/`. CPU and wall times depend on the host and load. See the [guide](EXPERIMENTS.md) for memory requirements, method IDs and how to regenerate reference answers.

## Attribution

We used OpenAI Codex (GPT-6) to help write portions of the code and polish the language of the manuscript. The authors take responsibility for the work.

The solver files here contain the research implementations used for these comparisons. External algorithm names refer to the algorithms or adaptations documented in [the guide](EXPERIMENTS.md). The map files retain their upstream terms. See [selected references](references.bib) for the underlying algorithms and benchmarks. No rights to redistribute the external road maps are granted here. This snapshot includes no separate software license.
