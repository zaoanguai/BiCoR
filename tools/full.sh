#!/usr/bin/env bash
# A fresh run for experiments reported in the paper. Keep all new clocks separate.
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
cd "$base/work"
sha256sum --quiet -c "$base/inputs/maps.sha256"
out=$(mktemp -d "$base/work/full.XXXXXXXX")
echo "Fresh experiment directory $out"
export LANES=${LANES:-2} S="$out/main/tables" REF="$base/results"
cd "$out"
mkdir -p data main/{raw,logs,tables,fixed,aux/{raw,logs,micro,free}} geometry/{logs,tables,raw,audit} {bounds,extended}/{raw,logs,tables}
for f in "$base"/work/data/*-road-d.txt;do ln -s "$f" data/;done
tar xzf "$base/inputs/roads.tar.gz"
tar xzf "$base/inputs/repeated.tar.gz"
sha256sum --quiet -c "$base/inputs/cases.sha256" "$base/inputs/repeated.sha256"
for d in main main/aux geometry bounds extended;do
 ln -s "$out/cases" "$out/data" "$d/"
done
# Use existing Linux CPU affinity. Each suite runs after the preceding one.
python3 - "$base" <<'PY'
from pathlib import Path
import sys,os
sys.path.insert(0,sys.argv[1]+'/experiments/main')
from affinity import cores
n=int(os.environ['LANES'])
assert n>0
ids=cores(n)
assert ids
for path in ['geometry/logs/cpus','main/logs/other']:
 Path(path).write_text(str(ids))
print('Logical CPUs available for each stage',ids,flush=True)
PY
(
 cd geometry
 ln -s "$base/bin/geometry/"{joint,inspect} .
 p="$base/experiments/geometry"
 python3 "$p/design.py" generate
 sha256sum --quiet -c "$base/inputs/generated.sha256"
 python3 -u "$p/design.py" run >logs/runs
 python3 -u "$p/inspector.py" >logs/inspections
 python3 "$p/exact.py"
 python3 "$p/analyze.py"
 python3 "$p/closedform.py"
 "$base/bin/geometry/diamond" >tables/diamond.csv
 cmp tables/diamond.csv "$REF/geometry/diamond.csv"
)
(
 cd main
 p="$base/experiments/main"
 ln -s "$base/bin/"{joint,solver,probe} .
 python3 -u "$p/run.py" >logs/run
 for m in NY BAY COL FLA NW NE CAL LKS;do
  "$base/bin/matched/matched" "$m-check" 512 d 0 >"fixed/$m.out"
 done
 for k in common multi micro;do
  python3 -u "$p/auxrun.py" "$k" >"logs/$k"
 done
 python3 -u "$p/free.py" >logs/free
 python3 "$p/aggregate.py"
 python3 "$p/clipping.py"
 python3 "$p/extra.py" common multi micro
 tar czf tables/records.tar.gz raw/*-check_d_*.csv raw/*-check_rebuild_*.csv
 for m in NY FLA; do
  for n in 32 128 512 1024;do
   for a in bounded single;do
    ./solver "$m-h" "$n" "$a" 1 >"aux/store_${m}_${n}_$a.csv"
   done
  done
 done
 python3 "$base/tools/storage.py"
 cmp storage.csv "$REF/storage.csv"
 cp storage.csv ../
)
(
 cd bounds
 ln -s "$base/bin/controls/joint" .
 python3 -u "$base/experiments/bounds/run.py" >logs/run
 python3 "$base/experiments/bounds/aggregate.py"
)
(
 cd extended
 ln -s "$base/bin/"{extended,capped} .
 python3 -u "$base/experiments/extended/run.py" >logs/run
 python3 -u "$base/experiments/extended/run_cap.py" >logs/caprun
 python3 "$base/experiments/extended/aggregate.py"
)
mkdir figures
cd figures
python3 "$base/figures/extract.py" "$out"
echo "Finished. Results in $out"
python3 "$base/tools/tables.py" "$out" > "$out/RESULTS.md"
