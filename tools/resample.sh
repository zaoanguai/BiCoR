#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
(cd "$base/work" && sha256sum --quiet -c "$base/inputs/maps.sha256")
out=$(realpath -m "${1:-$(mktemp -d "$base/work/resampled.XXXXXXXX")}")
mkdir -p "$out"
cd "$out"
mkdir run
mkdir run/{raw,cases,logs}
ln -s "$base/work/data" "$base/bin/joint" "$base/bin/draw" run/
echo "Resampled measurements in $out"
python3 "$base/experiments/main/queries.py" >order.txt
diff -qr "$base/results/resampled/run/cases" run/cases
python3 "$base/tools/query_summary.py"
