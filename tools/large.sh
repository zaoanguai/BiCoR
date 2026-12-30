#!/usr/bin/env bash
# Build the two combined DIMACS maps from upstream source files.
set -euo pipefail
base=$PWD
src=$base/experiments/ten
mkdir -p work/{data,dimacs} bin
raw=$(realpath "${DIMACS_DIR:-$base/work/dimacs}")
tmp=$(mktemp -d "$base/work/large.XXXXXXXX")
cd "$tmp"
mkdir inputs logs data bin
for tag in CTR USA; do
 for kind in gr co; do
  name="USA-road-d.$tag.$kind.gz"
  if [[ ! -f "$raw/$name" ]]; then
   echo "Missing $raw/$name. See EXPERIMENTS.md for the public Purdue data folder." >&2
   exit 1
  fi
  ln -s "$raw/$name" "inputs/$name"
 done
done
timefile=USA-road-t.USA.gr.gz
if [[ -s "$raw/$timefile" ]];then
 ln -s "$raw/$timefile" "inputs/$timefile"
else
 url=https://raw.githubusercontent.com/VictorWang712/heap-dijkstra-benchmark/0e9c5974b7d32a26c737f5e717bd7ec04198dcee/data
 for suffix in aa ab ac ad ae af ag;do
  part="$timefile.part_$suffix"
  if [[ -f "$raw/$part" ]];then cat "$raw/$part"
  else curl -fsSL --retry 3 --proto '=https' "$url/$part" -o "$part"; cat "$part";fi
 done >"inputs/$timefile"
fi
sha256sum -c "$src/sources.sha256"
for a in native ctr_time;do "${CXX:-g++}" -O3 -std=c++17 "$src/$a.cpp" -lz -o "bin/$a";done
bash "$src/build_native.sh" USA
bash "$src/check_native.sh" USA
bin/ctr_time | gzip -n -1 >inputs/USA-road-t.CTR.gr.gz
bash "$src/build_native.sh" CTR
bash "$src/check_native.sh" CTR
grep -E '  data/(CTR|USA)-' "$src/inputs.sha256" | sha256sum -c -
for tag in CTR USA; do
 dst="$base/work/data/$tag-road-d.txt"
 if [[ -e "$dst" ]];then cmp "data/$tag-road-d.txt" "$dst";else mv "data/$tag-road-d.txt" "$dst";fi
done
echo "Verified both normalized maps in work/data. Build logs in $tmp/logs."
