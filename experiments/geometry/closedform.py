from analyze import *
from functools import lru_cache
@lru_cache(maxsize=1)
def parse(tag):
 graph=defaultdict(list)
 with open(f'data/{tag}-road-d.txt') as f:
  N,M=map(int,next(f).split())
  for line in f:
   u,v,x,y=map(int,line.split());graph[u].append((x,y,v))
 assert sum(map(len,graph.values()))==M
 return graph
result=[];checks=0
for name,label,n,k,g,seed in sorted(dataset()):
 obs=ints(f'audit/{name}.csv');q={(r['z'],r['id']):r for r in obs}
 with open('cases/'+name+'.ref') as f:
  tag,num,K,*_=next(f).split()
  graph=parse(tag)
  od=[tuple(map(int,next(f).split())) for _ in range(16)]
  paths=[];gates={};removed=Counter()
  for i in range(4):
   h=graph[od[i][0]][0][2];chains=[]
   for j,(x,y,v) in enumerate(sorted(graph[h])):
    length=1
    while len(graph[v])==1:
     v=graph[v][0][2];length+=1
    assert len(graph[v])==18 and v not in gates
    gates[v]=i,j;chains.append((length,v))
   assert len(chains)==n
   paths.append(chains)
  for z in range(18):
   losses=[[] for _ in range(4)]
   for _ in range(int(next(f))):
    u,v=map(int,next(f).split());i,j=gates[u]
    assert sorted(graph[u])[removed[u]][2]==v
    losses[i].append(j);removed[u]+=1
   assert int(next(f))==16
   for i in range(16):next(f)
   if z<=1:continue
   for i in range(4):
    lost=sorted(losses[i])
    internal=[j for a,b in zip(lost,lost[1:]) for j in range(a+2,b-1)]
    assert len(internal)==sum(max(0,u-2) for u in g)
    d=sum(paths[i][j][0] for j in internal)
    e=sum(paths[i][j][0]-1+18-removed[paths[i][j][1]] for j in internal)
    for l in range(4):
     r=q[z,4*l+i]
     assert d==r['drop'] and e==r['dropedges'],(name,z,i,d,e,r)
     checks+=1
    result.append(dict(case=name,batch=z,dest=i,internal=len(internal),predicted_scans=d,predicted_edges=e,observed_scans=q[z,i]['drop'],observed_edges=q[z,i]['dropedges']))
save('chain_predictions',result)
print('Exact scan and arc identity on',checks,'synthetic repair inputs;',len(result),'distinct destination/batch positions')
