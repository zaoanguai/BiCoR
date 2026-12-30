from affinity import cores
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import csv,os,time,resource,random,subprocess as sp,threading
resource.setrlimit(resource.RLIMIT_CORE,(0,0))
resource.setrlimit(resource.RLIMIT_AS,(9<<30,9<<30))
maps='NY BAY COL FLA NW NE CAL LKS CTR USA'.split()
seeds=[17,31,53]
methods=['d','gl','boba','tbda','plus','enh','adaptive','rebuild']
def exe(a):return 'joint' if a in ('d','rebuild','gl') else 'extended'
def mode(a):return {'adaptive':'a','boba':'b'}.get(a,a)
def case(m,s):
 return m+'-'+('check' if s==17 and m not in ['CTR','USA'] else 's'+str(s))
def order(m,s,r):
 a=methods.copy()
 random.Random(f'v41-{m}-{s}').shuffle(a)
 k=(r//2)*len(a)//3
 a=a[k:]+a[:k]
 return a[::-1] if r%2 else a
def avail():return int(next(l for l in open('/proc/meminfo') if l.startswith('MemAvailable:')).split()[1])/2**20
def run(cpu,jobs):
 for m,s,r in jobs:
  name=case(m,s)
  for j,a in enumerate(order(m,s,r)):
   tag=f'{name}_{a}_{r}'
   dst=Path('raw',tag+'.csv')
   if dst.exists():continue
   for wait in range(150):
    if avail()>=min(24,9*int(os.environ.get('LANES',2))):break
    time.sleep(2)
   else:raise RuntimeError('Insufficient free RAM. Free memory or reduce LANES.')
   start=time.time()
   cmd=['taskset','-c',str(cpu),'bin/'+exe(a),name,'512',mode(a),'0']
   with dst.with_suffix('.part').open('w') as f,Path('logs',tag+'.log').open('w') as log:
    print(cpu,j,start,*cmd,file=log,flush=True)
    p=sp.run(cmd,stdout=f,stderr=log)
   if p.returncode!=0:print('FAIL',tag,p.returncode,flush=True);raise RuntimeError(tag)
   rows=list(csv.DictReader(dst.with_suffix('.part').open()))
   assert len(rows)==101 and all(int(x['z'])==i for i,x in enumerate(rows))
   dst.with_suffix('.part').rename(dst)
   print(tag,cpu,j,round(time.time()-start,2),round(sum(int(i['cpu_ns']) for i in rows[1:])/1e9,4),int(rows[-1]['peak'])//1024,flush=True)
if __name__=='__main__':
 count=int(os.environ.get("LANES",2));assert count>=1
 home=cores(count);assert len(home)==count;print(home,avail(),flush=True)
 blocks=[(s,r) for r in [0,2,4,1,3,5] for s in seeds]
 big=[(m,s,r) for s,r in blocks for m in ['USA','CTR']]
 small=[(m,s,r) for s,r in blocks for m in reversed(maps[:8])]
 with ThreadPoolExecutor(count) as pool:
  futures=[]
  for i,c in enumerate(home):
   jobs=big[i::count//2] if i<count//2 else small[i-count//2::count-count//2]
   if count==1:jobs=big+small
   futures.append(pool.submit(run,c,jobs))
  for x in futures:x.result()
