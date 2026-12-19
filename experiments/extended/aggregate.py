from pathlib import Path
import os, re, io, tarfile, csv, statistics as st
from collections import defaultdict
import numpy as np
import run,run_cap
maps=run.maps
base=Path(os.environ['S'])
def read(p):
 with open(p) as f:return list(csv.DictReader(f))
def raw(f):
 return [{k:int(v) for k,v in r.items()} for r in csv.DictReader(f)]
def save(name,rows):
 with open('tables/'+name+'.csv','w',newline='') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
def total(rr,k):return sum(r[k] for r in rr)
def cost(rr):return total(rr,'cpu_ns')/1e9
orig={}
with tarfile.open(base/'records.tar.gz','r|gz') as tar:
 for e in tar:
  v=re.fullmatch(r'raw/([A-Z]+)-check_(d|rebuild)_([0-9]+)\.csv',e.name)
  if v:orig[v[1],v[2],int(v[3])]=raw(io.StringIO(tar.extractfile(e).read().decode()))
assert len(orig)==192
runs=[];ids=[];batch=[];by=defaultdict(list);stable={}
def add(m,i,a,rr,core=-1,pos=-1):
 assert len(rr)==101 and all(x['z']==z for z,x in enumerate(rr))
 ref=orig[m,'d',0]
 for x,y in zip(rr,ref):assert all(x[k]==y[k] for k in ('deleted','changed','points','reachable'))
 metrics='dirty groups scans arcs retry sweeps reverse late unreachable'.split()
 extra='prep_edges prep_calls learn joins tunes back_scans'.split()
 sig=[tuple(x.get(k,0) for k in metrics+extra+['id_hash']) for x in rr]
 assert stable.setdefault((m,a),sig)==sig,(m,a)
 mism=[x['z'] for x,y in zip(rr[1:],ref[1:]) if (x['dirty'],x['id_hash'])!=(y['dirty'],y['id_hash'])]
 if i==0:ids.append(dict(map=m,method=a,diffs=len(mism),batch=' '.join(map(str,mism))))
 u=rr[1:]
 omit=lambda x:m=='NW' and x['z'] in (47,57)
 item=dict(map=m,method=a,rep=i,core=core,pos=pos,init=cost(rr[:1]),update=cost(u),total=cost(rr),
   omit2=cost([x for x in u if not omit(x)]),nw2=cost([x for x in u if omit(x)]),
   p99=sorted(x['wall_ns'] for x in u)[98]/1e6,rss=(max(x['rss'] for x in rr)-rr[0]['base'])/1024,
   **{k:total(u,k) for k in metrics},**{k:sum(x.get(k,0) for x in u) for k in extra},route_diffs=len(mism))
 for x in u:
  if omit(x):batch.append(dict(map=m,method=a,rep=i,z=x['z'],cpu=x['cpu_ns']/1e9,scans=x['scans'],retry=x['retry'],dirty=x['dirty']))
 runs.append(item);by[m,a].append(item)
for (m,a,i),rr in sorted(orig.items()):add(m,i,a,rr)
for mod in (run,run_cap):
 for m,i,order in mod.plan():
  core=None;prev=0
  for j,a in enumerate(order):
   tag=f'{m}_{i}_{a}';log=Path('logs/'+tag).read_text().split()
   assert int(log[1])==j and log[6:10]==[m+'-check','512',a,'0'] and log[-1]=='0' and float(log[0])>=prev
   prev=float(log[-2])
   if core is None:core=int(log[4])
   assert core==int(log[4])
   with open('raw/'+tag+'.csv') as f:rr=raw(f)
   add(m,i,a,rr,core,j)
for m in maps:
 assert stable[m,'re']==stable[m,'rebuild']
for mod in (run,run_cap):
 for m in maps:
  for a in mod.modes:assert sorted(x['pos'] for x in by[m,a])==sorted(list(range(len(mod.modes)))*(12//len(mod.modes)))
names=['d','rebuild']+run.modes+run_cap.modes
save('runs',runs);save('ids',ids);save('nw',batch)
measures=list(runs[0])[5:]
rows={(m,a):dict(map=m,method=a,**{k:st.median(x[k] for x in by[m,a]) for k in measures}) for m in maps for a in names}
save('maps',list(rows.values()))
for x in read(base/'map.csv'):
 if x['case']=='check' and x['method'] in ('d','rebuild'):
  for k in ('init','update','total','scans','retry','dirty'):
   assert abs(rows[x['map'],x['method']][k]-float(x[k]))<1e-8
def vec(a,k):return np.array([rows[m,a][k] for m in maps])
summary=[dict(method=a,**{k:(st.median if k in ('p99','rss') else sum)(vec(a,k)) for k in measures}) for a in names]
save('summary',summary)
rng=np.random.default_rng(292011); ix=rng.integers(8,size=(10000,8))
pairs=[(a,'d') for a in names if a!='d']+[('b','bo'),('b','g'),('g','go'),('a','ao'),('ab','abo'),('abo','abd'),('a','ab'),('ao','abo'),('rebuild','re')]
fx=[]
for a,b in pairs:
 for k in ['update','total','omit2','scans','init']:
  x,y=vec(a,k),vec(b,k)
  lo,hi=np.percentile(100*(1-y[ix].sum(1)/x[ix].sum(1)),[2.5,97.5])
  fx.append(dict(base=a,method=b,metric=k,x=x.sum(),y=y.sum(),saved=100*(1-y.sum()/x.sum()),ratio=x.sum()/y.sum(),wins=int((x>y).sum()),lo=lo,hi=hi,noNW=100*(1-np.delete(y,4).sum()/np.delete(x,4).sum()),median_map=st.median(100*(1-y/x))))
save('effects',fx)
print('new road runs',len(runs)-192,'verified versions',(len(runs)-192)*512*101)
for r in summary:print(r['method'],*(round(r[k],4) for k in 'init update total omit2 nw2 p99 rss dirty scans retry learn route_diffs'.split()))
for r in fx:
 if r['metric']=='update':print(r['base'],r['method'],*(round(r[k],3) for k in ('saved','ratio','wins','lo','hi','noNW','median_map')))
