#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
cd "$base/work"
sha256sum --quiet -c "$base/inputs/maps.sha256"
out=$(mktemp -d "$base/work/road.XXXXXXXX")
echo "Road test results in $out"
cd "$out"
ln -s "$base/work/data" data
tar xzf "$base/inputs/roads.tar.gz" cases/NY-check.ref
grep '  cases/NY-check.ref$' "$base/inputs/cases.sha256" | sha256sum -c -
for mode in d rebuild gl; do
 "$base/bin/joint" NY-check 512 "$mode" 0 > "$mode.csv"
done
python3 - "$base/results/main/tables/map.csv" <<'PY'
import csv,sys
with open(sys.argv[1]) as f:
 ref={v['method']:v for v in csv.DictReader(f) if v['case']=='check' and v['map']=='NY'}
for mode in ('d','rebuild','gl'):
 with open(mode+'.csv') as f:rr=list(csv.DictReader(f))[1:]
 assert len(rr)==100
 for key in ['scans','arcs','dirty','groups','sweeps','reverse','retry','discard','stops']:
  assert sum(int(r[key]) for r in rr)==int(float(ref[mode][key])),(mode,key)
 print(mode,'NY work counters match. Update CPU in this run (s)',sum(int(r['cpu_ns']) for r in rr)/1e9)
PY
