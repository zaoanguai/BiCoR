set -euo pipefail
cd geometry
p="$base/experiments/geometry"
python3 -u "$p/design.py" run >logs/runs
python3 -u "$p/inspector.py" >logs/inspections
"$base/bin/geometry/diamond" >tables/diamond.csv
python3 "$p/exact.py"
python3 "$p/closedform.py"
python3 "$p/analyze.py"
