set -euo pipefail
export base=$PWD
mkdir -p work
out=$(mktemp -d "$base/work/replay.XXXXXXXX")
echo "Reconstructing tables in $out"
cd "$out"
tar xzf "$base/results/observations.tar.gz"
tar xzf "$base/inputs/roads.tar.gz"
mkdir -p main/tables geometry/{tables,cases,data} figures
bash "$base/tools/summarize.sh"
(
 cd geometry
 p="$base/experiments/geometry"
 python3 "$p/design.py" generate
 sha256sum --quiet -c "$base/inputs/generated.sha256"
 "$base/bin/geometry/diamond" >tables/diamond.csv
 python3 "$p/exact.py"
 python3 "$p/closedform.py"
 python3 "$p/analyze.py"
)
(cd figures; python3 "$base/figures/extract.py" "$out")
python3 "$base/tools/tables.py" "$out" > RESULTS.md
for d in main/tables geometry/tables;do diff -qr "$base/results/$d" "$d";done
diff -qr "$base/results/support/rows" rows
for f in figures/{NY,FLA}.csv; do cmp "$base/$f" "$f"; done
for f in figures/latency.csv figures/networks.tex RESULTS.md; do cmp "$base/results/support/${f##*/}" "$f"; done
cmp "$base/results/storage.csv" storage.csv
python3 "$base/tools/audit.py" "$out"
(cd "$base/results/resampled"; python3 "$base/tools/check_details.py" "$out")
echo 'Support archive and all 72 resampled-query runs verified.'
echo 'Paired ablations, scale, incrementality and projection results match.'
