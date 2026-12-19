import queue,time,os,random,subprocess,threading,resource,csv
from concurrent.futures import ThreadPoolExecutor
from affinity import cores
from pathlib import Path
M='NY BAY COL FLA NW NE CAL LKS'.split()
F='NY BAY FLA LKS'.split()
main='d a b o nox noy xonly yonly clip defer nofloor idorder goal broadcast p011 p101 p110 rebuild ro rp gl glo refresh eager'.split()
assert len(main)==24
suite={'check':(M,512,12,main),
       'long':(F,128,3,'d p011 rebuild g1 g4 g8 r1 r2 r3 r4 r5'.split()),
       'age':(F,128,3,['d','refresh','rebuild']),
       'safe30':(F,128,3,['d','bulk','rebuild']),
       'h':(M,1024,3,['d','broadcast','rebuild','single','p011']),
       'u':(M,1024,3,['d','broadcast','rebuild'])}
for n in (32,128,512):suite['h'+str(n)]=(['NY','FLA'],n,3,['d','broadcast','single','rebuild'])
for c in ('base','far','safe5','safe10','neg','native','iid'):suite[c]=(F,128,3,['d','rebuild'])
for c in ('s31','s53'):suite[c]=(M,512,5,['d','rebuild','b','p110','eager'])
def plan():
 blocks=[]
 for c,(maps,n,r,algs) in suite.items():
  for m in maps:
   rng=random.Random('BiCoR-delayed-v1-'+m+c);a=algs[:];rng.shuffle(a)
   for rep in range(r):
    k=rep%6*4 if c=='check' else rep*len(a)//r
    order=a[k:]+a[:k]
    if rep>=6:order=order[::-1]
    size={'NY':1,'BAY':1.4,'COL':1.2,'LKS':3.8,'CAL':3.5,'NE':2.6,'NW':3.1,'FLA':2.2}[m]
    cost={'check':5,'u':6,'h':4,'long':10,'age':2,'neg':4,'native':3,'far':3}.get(c,1)
    blocks.append((size*cost*(.7+.6*rng.random()),m+'-'+c,n,rep,order))
 return sorted(blocks,reverse=True)
def main_run():
 resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 resource.setrlimit(resource.RLIMIT_AS,(7<<30,7<<30))
 blocks=plan();q=queue.Queue();lock=threading.Lock()
 for b in blocks:q.put(b)
 cpus=cores(int(os.environ.get('LANES',32)))
 print('start',time.time(),cpus,len(blocks),sum(len(b[-1]) for b in blocks),flush=True)
 def lane(cpu):
  while True:
   try:_,case,n,rep,order=q.get_nowait()
   except queue.Empty:return
   with open('cases/'+case+'.ref') as f:z=int(next(f).split()[2])
   for i,mode in enumerate(order):
    tag=f'{case}_{mode}_{rep}';out=Path('raw/'+tag+'.csv')
    assert not out.exists(),tag
    start=time.time();cmd=['taskset','-c',str(cpu),'./joint',case,str(n),mode,'0']
    with open(str(out)+'.part','w') as dest,open('logs/'+tag,'w') as log:
     print(cpu,i,start,*cmd,file=log,flush=True)
     r=subprocess.run(cmd,stdout=dest,stderr=log)
    if r.returncode or sum(1 for _ in open(str(out)+'.part'))!=z+2:
     raise RuntimeError((tag,cpu,r.returncode))

    os.rename(str(out)+'.part',out)
    with lock:print(tag,cpu,i,start,time.time(),flush=True)
 with ThreadPoolExecutor(len(cpus)) as pool:list(pool.map(lane,cpus))
 print('finished',time.time(),flush=True)
if __name__=='__main__':main_run()
