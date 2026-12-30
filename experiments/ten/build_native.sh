set -euo pipefail
g=$1
bin/native "inputs/USA-road-d.$g.gr.gz" "inputs/USA-road-t.$g.gr.gz" "$g" >"data/$g.part" 2>"logs/$g.match"
mv "data/$g.part" "data/$g-road-d.txt"
