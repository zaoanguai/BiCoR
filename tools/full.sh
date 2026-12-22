set -euo pipefail
export base=$PWD
mkdir -p work
out=$(mktemp -d "$base/work/full.XXXXXXXX")
echo "Fresh measurements in $out"
cd "$out"
bash "$base/tools/setup.sh"
python3 "$base/tools/lanes.py"
cp main/logs/primary main/logs/fixed
bash "$base/tools/generate.sh"
(cd main; python3 -u "$base/experiments/main/run.py" >logs/run; python3 "$base/tools/fixed.py")
for task in secondary geometry check summarize; do bash "$base/tools/$task.sh"; done
python3 "$base/tools/queue32.py"
mkdir -p figures
(cd figures; python3 "$base/figures/extract.py" "$out")
python3 "$base/tools/tables.py" "$out" > RESULTS.md
bash "$base/tools/resample.sh" "$out/resampled"
echo "Complete. See $out/RESULTS.md"
