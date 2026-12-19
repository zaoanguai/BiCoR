from pathlib import Path
import os,subprocess,resource,random,queue,threading,time,sys
from concurrent.futures import ThreadPoolExecutor
from affinity import cores
maps='NY BAY COL FLA NW NE CAL LKS'.split()
modes=['b','bo','g','go','a','ao']
def plan():
 jobs=[]
 for i in range(12):
  for j,m in enumerate(maps):
   a=modes.copy(); random.Random(20261218+j).shuffle(a)
   k=i//2
   a=a[k:]+a[:k]
   if i%2:a.reverse()
   jobs.append((m,i,a))
 random.Random(121820).shuffle(jobs)
 return jobs
if __name__=='__main__':
 resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 resource.setrlimit(resource.RLIMIT_AS,(5<<30,5<<30))
 q=queue.Queue();stop=threading.Event()
 for j in plan():q.put(j)
 cpus=cores(int(os.environ.get('LANES','32')))
 print(time.time(),cpus,flush=True)
 def worker(cpu):
  while not stop.is_set():
   try:m,i,order=q.get_nowait()
   except queue.Empty:return
   for pos,a in enumerate(order):
    tag=f'{m}_{i}_{a}'
    path=Path('raw/'+tag+'.csv')
    if path.exists():continue
    cmd=['taskset','-c',str(cpu),'./extended',m+'-check','512',a,'0']
    with open(str(path)+'.part','w') as f,open('logs/'+tag,'w') as log:
     t=time.time();print(t,pos,*cmd,file=log,flush=True)
     ret=subprocess.run(cmd,stdout=f,stderr=log)
     print(time.time(),ret.returncode,file=log,flush=True)
    if ret.returncode or len(Path(str(path)+'.part').read_text().splitlines())!=102:
     stop.set();raise RuntimeError(tag)
    os.rename(str(path)+'.part',path)
    print(tag,cpu,pos,t,time.time(),flush=True)
 with ThreadPoolExecutor(len(cpus)) as pool:list(pool.map(worker,cpus))
 print('FINISHED',time.time(),flush=True)
