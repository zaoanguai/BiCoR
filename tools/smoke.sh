#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
out=$(mktemp -d "${TMPDIR:-/tmp}/bicor-smoke.XXXXXXXX")
echo "Smoke results in $out"
cd "$out"
for program in matched/brute controls/testbounds verify_ext verify_cap;do
 "$base/bin/$program"
done
"$base/bin/example" > example.txt
diff -u "$base/results/example.txt" example.txt
tar xzf "$base/inputs/repeated.tar.gz"
for mode in d bounded rebuild; do
 "$base/bin/joint" Corr17-K4 16 "$mode" 0 > "$mode.csv"
 test "$(wc -l < "$mode.csv")" = 66
done
echo 'Figure 2 and synthetic smoke checks passed.'
