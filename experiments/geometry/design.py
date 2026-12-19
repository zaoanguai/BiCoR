from pathlib import Path
import random,itertools,ast,subprocess,queue,csv,threading,os,sys,time
from concurrent.futures import ThreadPoolExecutor
seeds=[17,31,53,71,89,107]
sizes=[16,32,64,128,256]
counts=[1,2,3,4,6,8,12,16]
gaps=[1,2,4,8,16,32]
CPUS=ast.literal_eval(Path('logs/cpus').read_text())
assert CPUS
def par(fn,items,cores):
 q=queue.Queue()
 for x in items:q.put(x)
 def worker(cpu):
  while True:
   try:x=q.get_nowait()
   except queue.Empty:return
   fn(cpu,x)
 with ThreadPoolExecutor(len(cores)) as pool:list(pool.map(worker,cores))
def layout():
 for r in counts:yield 'R'+str(r),128,16,[4]*(r-1)
 for r in counts[1:]:
  yield 'B'+str(r),128,16,split(48,r-1)
 for g in gaps:yield 'G'+str(g),128,6,[g,g]
 for n in sizes:yield 'S'+str(n),n,6,[3,3]
 for n in sizes:yield 'Q'+str(n),n,n//4,[n//8]*3
 for g in [1,4,8]:yield 'U'+str(g),128,6,[g,32-g]
def split(k,r):return [k//r+int(i<k%r) for i in range(r)]
def dataset():
 for seed in seeds:
  for label,n,k,g in layout():
   yield f'Route{n}s{seed}-{label}',label,n,k,g,seed
def graph(n,seed):
 rng=random.Random(seed*761+n)
 ids=itertools.count(1);node=lambda:next(ids);edges=[];alts={}
 def edge(u,v,x,y):assert min(x,y)>0;edges.append((u,v,x,y))
 S=[[node() for g in range(4)] for i in range(4)]
 T=[node() for g in range(4)]
 for g,t in enumerate(T):
  h=node()
  for i in range(4):edge(S[i][g],h,3+i,7+i)
  for j in range(n):
   x=1500+j*128;y=1500+(n-1-j)*128
   u=h;L=rng.randint(16,32)
   for l in range(L):
    v=node();edge(u,v,x-L+1 if not l else 1,y-L+1 if not l else 1);u=v
   for level in range(18):
    v=node();edge(u,v,1+2*level,1+3*level);edge(v,t,1,1)
    alts[g,j,level]=u,v,x+2+2*level,y+2+3*level
 N=node()-1;p=list(range(1,N+1));rng.shuffle(p);p=[0]+p;rng.shuffle(edges)
 tag=f'Route{n}s{seed}'
 with open(f'data/{tag}-road-d.txt','w') as f:
  print(N,len(edges),file=f)
  for u,v,x,y in edges:print(p[u],p[v],x,y,file=f)
 return tag,N,len(edges),[(p[s],p[t]) for row in S for s,t in zip(row,T)],{k:(p[u],p[v],x,y) for k,(u,v,x,y) in alts.items()}
def generate(cpu,seed):
 graphs={n:graph(n,seed) for n in sizes}
 for name,label,n,k,gaps0,s in dataset():
  if s!=seed:continue
  tag,N,M,od,alts=graphs[n]
  cnt=[[0]*n for g in range(4)]
  r=len(gaps0)+1;span=k+sum(gaps0)
  rng=random.Random(4321+seed); off=[rng.random() for _ in range(64)]
  with open(f'cases/{name}.ref','w') as f:
   print(tag,16,17,N,M,file=f)
   for q in od:print(*q,file=f)
   for z in range(18):
    dels=[]
    for g in range(4):
     targets=[]
     if z==1:targets=range(n)
     if z>1:
      b=(z-2)*4+g;at=int(off[b]*(n-span+1));rr=random.Random(seed*12345+b)
      widths=split(k,r);gaps=list(gaps0)
      rr.shuffle(widths);rr.shuffle(gaps)
      for width,gap in zip(widths,gaps+[0]):
       targets.extend(range(at,at+width));at+=width+gap
      assert len(targets)==k and max(targets)<n
     for j in targets:
      u,v,_,_=alts[g,j,cnt[g][j]];cnt[g][j]+=1;dels.append((u,v))
    print(len(dels),file=f)
    for e in sorted(dels):print(*e,file=f)
    print(16,file=f)
    for g in range(4):
     # The first live exit strictly dominates every later one in the same route.
     front=[alts[g,j,cnt[g][j]][2:] for j in range(n)]
     assert all(x<u and y>v for (x,y),(u,v) in zip(front,front[1:]))
     for i in range(4):print(4*i+g,n,*(w for x,y in front for w in (x+3+i,y+7+i)),file=f)
def tasks():
 for name,*_ in dataset():
  for nq in [4,16]:
   perm=list(itertools.permutations(['o','d','bounded']))
   random.Random(name+str(nq)).shuffle(perm)
   for rep,order in enumerate(perm):yield name,nq,rep,order
loglock=threading.Lock()
def replay(cpu,t):
 name,nq,rep,order=t
 for pos,m in enumerate(order):
  path=Path(f'raw/{name}_{nq}_{rep}_{m}.csv')
  if path.exists():continue
  t0=time.time()
  with open(str(path)+'.part','w') as f:subprocess.run(['taskset','-c',str(cpu),'./joint',name,str(nq),m,'0'],stdout=f,check=True)
  assert len(Path(str(path)+'.part').read_text().splitlines())==19
  os.replace(str(path)+'.part',path)
  with loglock:print(name,nq,rep,pos,m,cpu,t0,time.time()-t0,flush=True)
if __name__=='__main__':
 if sys.argv[1]=='generate':
  par(generate,seeds,CPUS[:6])
  with open('layout.csv','w') as f:
   w=csv.writer(f);w.writerow(['case','label','skyline','failed','gaps','seed']);w.writerows(dataset())
 elif sys.argv[1]=='run':
  j=list(tasks());random.Random(12847).shuffle(j);par(replay,j,CPUS[:12])
