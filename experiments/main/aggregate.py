from pathlib import Path
from collections import defaultdict
import csv,statistics as st, math,sys
import numpy as np
import run,os
plans=run.suite
def read(p):
 with open(p) as f:return list(csv.DictReader(f))
def save(name,rows):
 rows=list(rows)
 with open('tables/'+name+'.csv','w',newline='') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]))
  w.writeheader();w.writerows(rows)
def raw(p):
 return [{k:int(v) for k,v in r.items()} for r in read(p)]
def total(rows,k):return sum(x[k] for x in rows)
def fmt(v):return '%.4f'%v
def aggregate():
 wall=defaultdict(list);verify={};work={};runs=[];groups=defaultdict(list);audit=[];checks=0
 metrics='dirty changed retry sweeps scans arcs reverse discard stops groups visited raised freed repair_scans deleted probes complete excluded probe_edges late unreachable'.split()
 for _,c,m,n,i,ms in run.plan():
  case=m+'-'+c; core=None;start=0;checksig={}
  for j,method in enumerate(ms):
   tag=f'{case}_{method}_{i}'
   log=Path(f'logs/{tag}').read_text().split()
   assert log[3:8]==list(run.command(c,m,n,method)) and int(log[1])==j and float(log[2])>=start,tag
   start=float(log[2])
   if core is None:core=int(log[0])
   assert core==int(log[0]),tag
   data=raw(f'raw/{tag}.csv');init=data[0];u=data[1:]
   assert len(u)==(10 if c.startswith('safe') else 500 if c in ('neg','iid','native') else 100) and all(x['z']==z for z,x in enumerate(data)),tag
   checks+=n*len(data)
   if method=='broadcast':assert all(x['freed']==0 for x in u)
   if method=='d':assert all(x['freed']>=x['dirty'] for x in u)
   s=[(x['deleted'],x['points'],x['reachable'],x['changed']) for x in data]
   assert verify.setdefault(case,s)==s,tag
   w=[tuple(x[k] for k in metrics+['id_hash']) for x in data]
   assert work.setdefault((case,method),w)==w,tag
   if c in ("check","s31","s53"):
    checksig[method]=[(x['dirty'],x['id_hash']) for x in u]
    if method in ('d','broadcast','rebuild'):wall[c,m,method].append([x['wall_ns']/1e6 for x in u])
   r=dict(case=c,map=m,method=method,rep=i,core=core,position=j)
   r.update(init=init['cpu_ns']/1e9,update=total(u,'cpu_ns')/1e9,total=total(data,'cpu_ns')/1e9,p99=sorted(x['wall_ns'] for x in u)[math.ceil(.99*len(u))-1]/1e6,rss=(max(x['rss'] for x in data)-init['base'])/1024)
   r.update({k:total(u,k) for k in metrics})
   r.update(reverse_seconds=sum(x.get('reverse_ns',0) for x in u)/1e9, prep_calls=sum(x.get('prep_calls',0) for x in u),back_scans=sum(x.get('back_scans',0) for x in u))
   if c=='check' and method=='d' and i==0:
    assert w==[tuple(x[k] for k in metrics+['id_hash']) for x in raw(f'fixed/{m}.out')]
   r.update(init_scans=init['scans'],**{t+k:total(u[slice(*sl)],k) for t,sl in [('first',(0,20)),('last',(-20,None))] for k in ['retry','dirty']},front=init['points'],first=total(u[:20],'cpu_ns')/1e9,last=total(u[-20:],'cpu_ns')/1e9,notify=n*len(u))
   runs.append(r);groups[c,m,method].append(r)
  if c in ('check','s31','s53'):
   for a,b in [('d',v) for v in ms if v!='d']:
    diffs=[z for z,(x,y) in enumerate(zip(checksig[a],checksig[b]),1) if x!=y]
    audit.append(dict(case=c,map=m,rep=i,base=a,other=b,differences=len(diffs),batches=' '.join(map(str,diffs))))
    
 save('runs',runs);save('ids',audit)
 keys=list(runs[0])[6:]
 maps={};g={};ef=[]
 for c,(net,n,reps,algs) in plans.items():
  for a in algs:
   for m in net:
    rows=groups[c,m,a];assert len(rows)==reps
    maps[c,m,a]=dict(case=c,map=m,method=a,reps=reps,**{k:st.median(x[k] for x in rows) for k in keys})
 for m in run.M:
  for a in run.methods:
   maps['combined',m,a]=dict(case='combined',map=m,method=a,reps=plans['check'][2],
      **{k:st.mean(maps[c,m,a][k] for c in run.seeds) for k in keys})
 for c,(net,n,reps,algs) in list(plans.items())+[('combined',plans['check'])]:
  ix=np.random.default_rng(292011).integers(len(net),size=(10000,len(net)))
  for a in algs:
   g[c,a]=dict(case=c,method=a,maps=len(net),reps=reps,**{k:(st.median if k in ('rss','p99') else sum)(maps[c,m,a][k] for m in net) for k in keys})
   if a=='d':continue
   for k in ('update','total','init'):
    x,y=[np.array([maps[c,m,b][k] for m in net]) for b in (a,'d')]
    u,v=x[ix].sum(1),y[ix].sum(1)
    l,h=np.percentile(100*(1-v/u),[2.5,97.5])
    l2,h2=np.percentile(100*(u/v-1),[2.5,97.5])
    ef.append(dict(case=c,base=a,metric=k,baseline=x.sum(),bicor=y.sum(),saved=100*(1-y.sum()/x.sum()),low=l,high=h,delta=100*(x.sum()/y.sum()-1),delta_low=l2,delta_high=h2,wins=int((x>y).sum()),n=len(net)))
   if a=='broadcast':
    for m in net:
     # Scan-all has no posting lists. Verify the index-specific count separately.
     assert maps[c,m,a]['freed']==0
     assert maps[c,m,'d']['freed']>=maps[c,m,'d']['dirty']
     for k in metrics:
      if k!='freed':assert maps[c,m,a][k]==maps[c,m,'d'][k],(c,m,k)
 save('map',maps.values());save('summary',g.values());save('effects',ef)
 ys={a:sorted(st.median(t) for c in run.seeds for m in run.M for t in zip(*wall[c,m,a])) for a in ('d','broadcast','rebuild')}
 save('latency',[dict(rank=(i+1)/24,**{k:v[i] for k,v in ys.items()}) for i in range(2400)])
 print('Completed',len(runs),'runs',len(verify),'inputs',checks,'query versions')
 print('Wall median',[(a,st.median(v)) for a,v in ys.items()])
 for z in read('tables/fixed_map.csv'):
  if z['method']=='d' and z['subset']=='all':
   assert int(z['scans'])==maps['check',z['map'],'d']['repair_scans']
   assert int(z['stopped'])==maps['check',z['map'],'d']['stops']
def fixed():
 ff=[];out=[]
 for m in run.M:
  rows=read(f'fixed/{m}-check.csv')
  for subset in ('all','multi','single'):
   sets=defaultdict(list)
   for r in rows:
    if subset=='all' or (int(r['runs'])>1)==(subset=='multi'):sets[r['method']].append(r)
   assert len(sets)==11
   sig=None
   for a,l in sets.items():
    ss=[tuple(x[k] for k in ('z','id','runs','limit')) for x in l]
    if sig is None:sig=ss
    assert ss==sig
    ff.append(dict(map=m,subset=subset,method=a,calls=len(l),scans=sum(int(x['scans']) for x in l),arcs=sum(int(x['arcs']) for x in l),stopped=sum(int(x['stopped']) for x in l),ms=sum(float(x['ns']) for x in l)/1e6))
 save('fixed_map',ff)
 ix=np.random.default_rng(292011).integers(8,size=(10000,8))
 for subset in ('all','multi','single'):
  for a in sets:
   def sel(mode,k):return np.array([v[k] for v in ff if v['method']==mode and v['subset']==subset])
   x,y=sel(a,'ms'),sel('d','ms')
   l,h=np.percentile(100*(1-y[ix].sum(1)/x[ix].sum(1)),[2.5,97.5])
   out.append(dict(subset=subset,method=a,**{k:sel(a,k).sum() for k in ['calls','scans','arcs','stopped','ms']},saved=100*(1-y.sum()/x.sum()),low=l,high=h,wins=sum(x>y)))
 save('fixed',out)
if __name__=='__main__':
 fixed()
 if '--fixed' not in sys.argv:aggregate()
