# Extra deterministic counters collected outside timed invocations.
import csv,subprocess,tempfile,sys,os,ast,itertools
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
root=Path(__file__).resolve().parents[1]
here=Path.cwd()
out=here/'verify'
core=root/'core'
old=ast.literal_eval((here/'main/logs/all').read_text())
def siblings(i):return Path(f'/sys/devices/system/cpu/cpu{i}/topology/core_cpus_list').read_text()
busy={siblings(i) for i in old}
free=[]
for i in sorted(os.sched_getaffinity(0)):
 if siblings(i) not in busy:
  free.append(i);busy.add(siblings(i))
lanes=free[:min(3,int(os.environ.get("LANES","3")))] or old[:1]
print('counter lanes',lanes,flush=True)
with tempfile.TemporaryDirectory() as tmp:
 t=Path(tmp)
 for f in ('joint.cpp','joint.hpp','projection.hpp'):
  s=(core/f).read_text()
  if f=='projection.hpp':
   assert s.count('q.add({j,c,e.v,pred});')==1
   s='static unsigned long long offers32=0;\n'+s.replace('q.add({j,c,e.v,pred});','++offers32;q.add({j,c,e.v,pred});')
  if f=='joint.cpp':
   s=s[:s.rfind('}')]+ 'cerr<<offers32<<"\\n";\n}'
  (t/f).write_text(s)
 subprocess.run(['g++','-std=c++17','-O3','-DNORMALIZE=1','-UNDEBUG','-iquote',str(core),'-iquote',str(core/'common'),str(t/'joint.cpp'),'-o',str(t/'count')],check=True)
 jobs=list(itertools.product('NY BAY COL FLA NW NE CAL LKS'.split(),['check','s31','s53']))
 def work(i):
  rows=[]
  for m,c in jobs[i::len(lanes)]:
   counts=[];ref=None
   for mode in ('d','defer'):
    p=subprocess.run(['taskset','-c',str(lanes[i]),str(t/'count'),m+'-'+c,'512',mode,'0'],capture_output=True,text=True,check=True)
    r=list(csv.DictReader(p.stdout.splitlines()))
    sig=[tuple(x[k] for k in ('dirty','retry','scans','arcs','sweeps','discard','id_hash')) for x in r]
    if ref is not None:assert sig==ref
    ref=sig
    counts.append(int(p.stderr.strip().splitlines()[-1]))
   assert counts[0]<=counts[1]
   rows.append((m,c,*counts))
  return rows
 with ThreadPoolExecutor(len(lanes)) as pool:records=sum(pool.map(work,range(len(lanes))),[])
 with open(out/'queue.csv','w',newline='') as f:
  w=csv.writer(f);w.writerow(('map','case','d','defer'));w.writerows(sorted(records))
 print('Queue pushes',sum(t[2] for t in records),sum(t[3] for t in records))
