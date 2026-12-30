"""Run one actual history as an integration check without a complete timing campaign."""
import sys,csv,subprocess
from run import case,mode,exe,methods,maps,cores
m,file=sys.argv[1:]
assert m in maps
ref={row['method']:row for row in csv.DictReader(open(file)) if row['map']==m and row['seed']=='17'}
cpu=str(cores(1)[0])
for a in methods:
 path='raw/'+a+'.csv'
 with open(path,'w') as stream:
  subprocess.run(['taskset','-c',cpu,'bin/'+exe(a),case(m,17),'512',mode(a),'0'],stdout=stream,check=True)
 rows=list(csv.DictReader(open(path)))
 assert [int(x['z']) for x in rows]==list(range(101))
 for k in ['dirty','groups','scans','reverse','arcs','sweeps','retry']:
  assert sum(int(r[k]) for r in rows[1:])==float(ref[a][k]),(a,k)
 print(m,a,'all costs, paths and recorded work counters verified.',flush=True)
