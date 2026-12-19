#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
cd "$base"
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 LC_ALL=C
export REF="$base/results" S="$base/results/main"
out=$(mktemp -d "${TMPDIR:-/tmp}/bicor-replay.XXXXXXXX")
echo "Rebuilding in $out"
cd "$out"
tar xzf "$REF/storage.tar.gz"
python3 "$base/tools/storage.py"
cmp storage.csv "$REF/storage.csv"
for x in main bounds extended geometry; do
 (
  mkdir -p "$x/tables"
  cd "$x"
  tar xzf "$REF/$x/records.tar.gz"
  app="$base/experiments/$x"
  case "$x" in
  main)
    python3 "$app/aggregate.py"
    python3 "$app/clipping.py"
    python3 "$app/extra.py" common multi micro
    ;;
  geometry)
    mkdir -p data cases
    python3 "$app/design.py" generate
    sha256sum --quiet -c "$base/inputs/generated.sha256"
    python3 "$app/analyze.py"
    python3 "$app/closedform.py"
    python3 "$app/exact.py"
    "$base/bin/geometry/diamond" > tables/diamond.csv
    ;;
  *) python3 "$app/aggregate.py" ;;
  esac
  for f in "$REF/$x/"*.csv;do cmp "$f" "tables/$(basename "$f")";done
  echo "$x: reference CSV files matched."
 )
done
tar xzf "$base/inputs/roads.tar.gz"
sha256sum --quiet -c "$base/inputs/cases.sha256"
mkdir figures
cd figures
python3 "$base/figures/extract.py" "$out" 
for name in NY.csv FLA.csv latency.csv networks.tex; do cmp "$base/figures/$name" "$name"; done
echo "All archived tables, plot inputs and network rows matched."
python3 "$base/tools/tables.py" "$out" > "$out/RESULTS.md"
cmp "$out/RESULTS.md" "$base/RESULTS.md"
echo 'Tables 1–8 reproduced.'
