#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
mkdir -p "$base/work/plots"
cd "$base/work/plots"
cp "$base/figures/"*.{csv,tex} .
python3 "$base/figures/plotdata.py"
for f in pipeline example latency workload profiles profiles runs; do
 pdflatex -halt-on-error -interaction=nonstopmode "$f.tex" >"$f.build"
done
echo "Plots in $PWD"
