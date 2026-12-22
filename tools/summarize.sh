set -euo pipefail
cd main
p="$base/experiments/main"
python3 "$p/aggregate.py"
python3 "$p/clipping.py"
python3 "$p/extra.py" common multi micro
python3 "$base/tools/storage.py"
cp storage.csv ../
