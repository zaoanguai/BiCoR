#!/usr/bin/env bash
set -euo pipefail
base=$PWD
src=$base/experiments/ten
mode=${1:-records}
mkdir -p work
out=$(mktemp -d "$base/work/ten-$mode.XXXXXXXX")
echo "Ten-network $mode workspace: $out"
cd "$out"
mkdir -p raw logs tables rows/figures
cp "$src/"*.{py,csv,sha256} .
ln -s "$base/bin" bin
ln -s "$base/work/data" data
tar xzf "$base/inputs/roads.tar.gz" cases/{NY,BAY,COL,FLA,NW,NE,CAL,LKS}-{check,s31,s53}.ref
tar xzf "$base/inputs/large-cases.tar.gz"
grep '  cases/' inputs.sha256 | sha256sum --quiet -c -
case "$mode" in
 records)
  tar xzf "$base/results/ten/observations.tar.gz"
  tar xzf "$base/results/ten/witnesses.tar.gz";;
 measure)
  sha256sum --quiet -c inputs.sha256
  python3 -u run.py | tee run.log
  mkdir traces
  for m in NY BAY COL FLA NW NE CAL LKS CTR USA;do
   name=$m-check
   if [[ $m == CTR || $m == USA ]];then name=$m-s17;fi
   bin/joint "$name" 512 d 1 > "logs/$m-trace.csv"
  done;;
 oracle)
  sha256sum --quiet -c inputs.sha256
  for m in NY BAY COL FLA NW NE CAL LKS CTR USA;do
   for s in 17 31 53; do
    name=$m-s$s
    if [[ $s == 17 && $m != CTR && $m != USA ]];then name=$m-check;fi
    bin/draw "$m" 512 32 100 100 32 5 "$s" 17 > "$name.ref" 2>"logs/$name.log"
    cmp "$name.ref" "cases/$name.ref"
   done
   echo "$m: all reference cases matched."
  done
  exit 0;;
 test)
  map=${MAP:-NY}
  grep -F "  data/$map-road-d.txt" inputs.sha256 | sha256sum -c -
  python3 test_road.py "$map" "$base/results/ten/tables/histories.csv"
  exit 0;;
 *) exit 2;;
esac
python3 summarize.py
python3 independent.py
python3 checks.py
python3 witnesses.py
cmp tables/witnesses.csv "$base/results/ten/tables/witnesses.csv"
if [[ "$mode" == records ]]; then
 diff -qr tables "$base/results/ten/tables"
 python3 "$src/render.py" "$base" "$out"
 diff -qr rows/figures figures-expected
 for f in rows/*.tex; do cmp "$base/results/rows/${f##*/}" "$f";done
 cmp "$base/RESULTS.md" RESULTS.md
 echo 'Verified all five V41 tables and the data for Figures 3, 4 and 6.'
else
 echo "New measurements in $out/tables. The recorded tables are unchanged."
fi
