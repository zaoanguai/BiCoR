set -euo pipefail
export base=$PWD
mkdir -p work
out=$(mktemp -d "$base/work/smoke.XXXXXXXX")
cd "$out"
bash "$base/tools/check.sh"
for f in verify/*.txt verify/partition.csv;do cmp "$base/results/$f" "$f";done
echo "All correctness checks match in $out"
