#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
mkdir -p "$base/work/plots"
cd "$base/work/plots"
cp "$base/figures/"*.{csv,tex} .
for f in pipeline example latency profiles profiles; do
 pdflatex -halt-on-error -interaction=nonstopmode "$f.tex" >"$f.build"
done
echo "Plots in $PWD"
