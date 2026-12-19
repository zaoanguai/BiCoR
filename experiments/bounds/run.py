from pathlib import Path
import time,sys,subprocess,random,os,queue,threading,resource
from affinity import cores
from concurrent.futures import ThreadPoolExecutor
maps='NY BAY COL FLA NW NE CAL LKS'.split()
modes=['current','trivial']
def plan():
 jobs=[]
 for i in range(12):
  for m in maps:
   order=modes[:] if (maps.index(m)+i)%2==0 else modes[::-1]
   jobs.append((m,i,order))
 random.Random(121822).shuffle(jobs)
 return jobs
if __name__=='__main__':
 resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 resource.setrlimit(resource.RLIMIT_AS,(6<<30,6<<30))
 q=queue.Queue()
 for j in plan():q.put(j)
 cpus=cores(int(os.environ.get('LANES','16')))
 print(time.time(),cpus,flush=True)
 lock=threading.Lock()
 def worker(cpu):
  while True:
   try:m,i,order=q.get_nowait()
   except queue.Empty:break
   for pos,a in enumerate(order):
    tag=f'{m}_{i}_{a}'
    path=Path('raw/'+tag+'.csv')
    if path.exists():continue
    cmd=['taskset','-c',str(cpu),'./joint',m+'-check','512',a,'0']
    with open(str(path)+'.part','w') as f, open('logs/'+tag,'w') as log:
     t=time.time()
     print(t,pos,*cmd,file=log,flush=True)
     ret=subprocess.run(cmd,stdout=f,stderr=log)
     print(time.time(),ret.returncode,file=log,flush=True)
    assert ret.returncode==0 and len(Path(str(path)+'.part').read_text().splitlines())==102,tag
    os.rename(str(path)+'.part',path)
    with lock:print(tag,cpu,pos,t,time.time(),flush=True)
 with ThreadPoolExecutor(len(cpus)) as pool:list(pool.map(worker,cpus))
 print('FINISHED',time.time(),flush=True)
