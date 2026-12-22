set -euo pipefail
mkdir -p verify;cd verify
ulimit -c 0
for pg in matched/brute controls/testbounds verify_ext mpcheck example;do
 "$base/bin/$pg" >"$(basename "$pg").txt"
done
tar xzf "$base/inputs/roadmaps.tar.gz"
python3 - <<'PY'
from pathlib import Path
import os,subprocess,csv
f=sorted(Path('sweep/hist').glob('*.txt'))
assert len(f)==150
with open('partition.csv','w') as out:
 print('file,query,stage,prefixes,fresh,current,floor,gap,original,fresh_arcs,current_arcs,floor_arcs,gap_arcs,original_arcs,excluded,late,stale,recovered,dead,restored,budget',file=out)
 out.flush()
 for p in f:
  subprocess.run([os.environ['base']+'/bin/roadmap/partition','advance/graphs/'+p.stem.split('_')[1]+'.in',str(p)],stdout=out,check=True)
r=list(csv.DictReader(open('partition.csv')))
print('Roadmaps',len(r),sum(int(x['prefixes']) for x in r),sum(int(x['fresh']) for x in r))
PY
"$base/bin/postcheck" >postcheck.txt
