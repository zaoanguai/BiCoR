set -euo pipefail
cd main
p="$base/experiments/main"
for k in common multi micro;do
 python3 -u "$p/auxrun.py" "$k" >"logs/$k"
done
python3 -u "$p/free.py" > logs/free
