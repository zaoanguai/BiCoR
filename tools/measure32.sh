#!/bin/bash
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
ulimit -c 0
(cd main; python3 -u "$base/experiments/main/run.py" >logs/run; echo OK >logs/primary.done) &
p=$!
(bash "$base/tools/secondary.sh"; cd main; python3 "$base/tools/fixed.py";echo OK >logs/aux.done) &
s=$!
(bash "$base/tools/geometry.sh" >geometry/logs/summary;echo OK >geometry/logs/geo.done) &
g=$!
wait "$p"
wait "$s"
bash "$base/tools/summarize.sh"
wait "$g"
mkdir -p figures
out=$PWD
(cd figures; python3 "$base/figures/extract.py" "$out")
python3 "$base/tools/tables.py" "$out" > RESULTS.md
