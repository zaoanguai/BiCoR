from pathlib import Path
import os,ast,queue,random,subprocess,time,itertools,resource,sys
from concurrent.futures import ThreadPoolExecutor
maps='NY BAY COL FLA NW NE CAL LKS'.split()
F='NY BAY FLA LKS'.split()
road=[f'{m}-{p}{i}' for m in maps[:4] for i in [17,31,53] for p in ['frag','rand']]
micro=[(name,32) for name in road]+[(f'{m}-{c}',512 if c in ('check','s31','s53') else 128) for c in 'check s31 s53 far age safe30 native iid neg long'.split() for m in (maps if c in ('check','s31','s53') else F)]
corr=[(f'Corr{i}-K{k}',n) for i in [17,31,53,71] for k in [2,4,8] for n in [4,16]]
chain=[(f'Route128s{i}-G32',16) for i in [17,31,53,71,89,107]]
def plans(kind):
 if kind=='common':
  for m in maps[:3]:
   order=['mp','l2','old','d','rebuild']
   random.Random('common-opt-'+m).shuffle(order)
   for i in range(5):yield m+'-check',512,i,order[i:]+order[:i]
 if kind=='multi':
  for name,n in [(x,32) for x in road]+corr+chain:
   perms=list(itertools.permutations(['d','bounded','rebuild'])) if n==32 else [('d','bounded'),('bounded','d')]*3
   random.Random('multi-opt-'+name+str(n)).shuffle(perms)
   for i,p in enumerate(perms):yield name,n,i,p
 if kind=='micro':
  for name,n in micro:yield name,n,0,['bounded']
def main(kind):
 cpus=ast.literal_eval(Path('logs/other').read_text())
 lane=cpus
 os.chdir('aux')
 resource.setrlimit(resource.RLIMIT_AS,(16<<30,16<<30))
 resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 jobs=list(plans(kind));random.Random('plan-'+kind).shuffle(jobs)
 q=queue.Queue()
 for x in jobs:q.put(x)
 print(kind,lane,len(jobs),flush=True)
 def run(cpu):
  while True:
   try:name,n,r,ms=q.get_nowait()
   except queue.Empty:return
   for j,m in enumerate(ms):
    tag=f'{name}_{n}_{r}_{m}'
    exe='../solver' if m in ('mp','l2','old') else '../joint'
    if kind=='micro':exe='../probe';m='d'
    cmd=['taskset','-c',str(cpu),exe,name,str(n),m,'0']
    file=Path('raw/'+tag+'.csv') if kind!='micro' else Path('micro/'+name+'.out')
    assert not file.exists()
    start=time.time()
    with open(str(file)+'.part','w') as f,open('logs/'+kind+'_'+tag,'w') as err:
     print(*cmd,j,start,file=err,flush=True)
     p=subprocess.run(cmd,stdout=f,stderr=err)
    with open('cases/'+name+'.ref') as f:z=int(next(f).split()[2])
    if p.returncode or sum(1 for _ in open(str(file)+'.part'))!=z+2:
     raise RuntimeError((tag,p.returncode))
    os.rename(str(file)+'.part',file)
    print('ok',tag,cpu,j,start,time.time(),flush=True)
 with ThreadPoolExecutor(len(lane)) as pool:list(pool.map(run,lane))
 print('done',flush=True)
if __name__=='__main__':main(sys.argv[1])
