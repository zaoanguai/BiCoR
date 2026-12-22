from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import queue,random,subprocess,resource,time,os,threading,ast
from affinity import cores
M='NY BAY COL FLA NW NE CAL LKS'.split()
F='NY BAY FLA LKS'.split()
seeds=['check','s31','s53']
methods='d rebuild gl boba adaptive current trivial frozen clip nox noy o b defer idorder goal broadcast p110 eager'.split()
suite={c:(M,512,6,methods) for c in seeds}
for c in 'base far safe5 safe10 safe30 age long neg native iid'.split():
 suite[c]=(F,128,4,['d','rebuild','frozen'] if c in ['age','long','safe30','far'] else ['d','rebuild'])
suite['h']=(M,1024,3,['d','broadcast','rebuild','single'])
suite['u']=(M,1024,3,['d','broadcast','rebuild'])
for n in (32,128,512):suite['h'+str(n)]=(['NY','FLA'],n,3,['d','broadcast','single','rebuild'])
def plan():
 jobs=[]
 for c,(net,n,r,algs) in suite.items():
  for m in net:
   rng=random.Random('v11-full-'+m+c)
   a=algs.copy();rng.shuffle(a)
   for rep in range(r):
    i=(rep//2*len(a)//(r//2)) if r%2==0 else rep
    order=a[i:]+a[:i]
    if r%2==0 and rep%2:order=order[::-1]
    weight={'NY':1,'BAY':1.4,'COL':1.2,'LKS':3.8,'CAL':3.5,'NE':2.6,'NW':3.1,'FLA':2.2}[m]
    jobs.append((weight*(.65+.70*rng.random())*(8 if c in seeds else 7 if c in ['long','h','u','far','neg'] else 2),c,m,n,rep,order))
 return sorted(jobs,reverse=True)
def command(c,m,n,a):
 name=m+'-'+('h' if c.startswith('h') else c)
 exe='extended' if a in ['adaptive','boba'] else 'controls/joint' if a in ['current','trivial'] else 'joint'
 return (exe,name,str(n),{'adaptive':'a','boba':'b'}.get(a,a),'0')
if __name__=='__main__':
 resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 resource.setrlimit(resource.RLIMIT_AS,(9<<30,9<<30))
 jobs=plan();q=queue.Queue();lock=threading.Lock();stop=threading.Event()
 for b in jobs:q.put(b)
 cpus=ast.literal_eval(Path('logs/primary').read_text())
 print(time.time(),cpus,len(jobs),sum(len(b[-1]) for b in jobs),flush=True)
 def worker(cpu):
  while not stop.is_set():
   try:_,c,m,n,r,order=q.get_nowait()
   except queue.Empty:return
   for j,a in enumerate(order):
    tag=f'{m}-{c}_{a}_{r}'
    fn=Path('raw/'+tag+'.csv')
    if fn.exists():continue
    exe,name,*args=command(c,m,n,a)
    cmd=['taskset','-c',str(cpu),str(Path(os.environ['base'])/'bin'/exe),name,*args]
    with open('cases/'+name+'.ref') as f:z=int(next(f).split()[2])
    start=time.time()
    with fn.with_suffix('.part').open('w') as out,Path('logs/'+tag).open('w') as log:
     print(cpu,j,start,exe,name,*args,file=log,flush=True)
     p=subprocess.run(cmd,stdout=out,stderr=log)
    if p.returncode or sum(1 for _ in fn.with_suffix('.part').open())!=z+2:
     stop.set();raise RuntimeError((tag,p.returncode))
    fn.with_suffix('.part').rename(fn)
    with lock:print(tag,cpu,j,start,time.time(),flush=True)
 with ThreadPoolExecutor(len(cpus)) as pool:list(pool.map(worker,cpus))
 assert q.empty()
 print('done',time.time())
