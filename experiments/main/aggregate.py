from pathlib import Path
from collections import defaultdict
import csv,statistics as st, math,sys
import numpy as np
import run,os
plans=run.suite
def read(p):
 with open(p) as f:return list(csv.DictReader(f))
def save(name,rows):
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
 for _,case,n,i,ms in run.plan():
  m,c=case.split('-'); core=None;start=0;checksig={}
  for j,method in enumerate(ms):
   tag=f'{case}_{method}_{i}'
   log=Path(f'logs/{tag}').read_text().split()
   assert log[7:11]==[case,str(n),method,'0'] and int(log[1])==j and float(log[2])>=start,tag
   start=float(log[2])
   if core is None:core=int(log[0])
   assert core==int(log[0]),tag
   data=raw(f'raw/{tag}.csv');init=data[0];u=data[1:]
   assert len(u)==(10 if c.startswith('safe') else 500 if c in ('neg','iid','native') else 100) and all(x['z']==z for z,x in enumerate(data)),tag
   checks+=n*len(data)
   s=[(x['deleted'],x['points'],x['reachable'],x['changed']) for x in data]
   assert verify.setdefault(case,s)==s,tag
   w=[tuple(x[k] for k in metrics+['id_hash']) for x in data]
   assert work.setdefault((case,method),w)==w,tag
   if c in ("check","s31","s53"):
    checksig[method]=[(x['dirty'],x['id_hash']) for x in u]
    if c=='check' and method in ('d','broadcast','rebuild'):wall[m,method].append([x['wall_ns']/1e6 for x in u])
   r=dict(case=c,map=m,method=method,rep=i,core=core,position=j)
   r.update(init=init['cpu_ns']/1e9,update=total(u,'cpu_ns')/1e9,total=total(data,'cpu_ns')/1e9,p99=sorted(x['wall_ns'] for x in u)[math.ceil(.99*len(u))-1]/1e6,rss=(max(x['rss'] for x in data)-init['base'])/1024)
   r.update({k:total(u,k) for k in metrics})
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
 maps={};g={};ef=[];ladder=[]
 for c,(networks,n,reps,methods) in plans.items():
  for method in methods:
   for m in networks:
    rr=groups[c,m,method];assert len(rr)==reps
    maps[c,m,method]=dict(case=c,map=m,method=method,reps=reps,**{k:st.median(x[k] for x in rr) for k in keys})
   g[c,method]=dict(case=c,method=method,maps=len(networks),reps=reps,**{k:(st.median if k in ('p99','rss') else sum)(maps[c,m,method][k] for m in networks) for k in keys})
   assert all(r['total']>=r['update'] for r in groups[c,m,method])
  pairs=[(a,'d') for a in methods if a!='d']
  if c=='check':
   pairs+=[('rebuild','ro'),('rebuild','rp'),('ro','rp'),('gl','glo'),('rebuild','a'),('a','b'),('b','o'),('xonly','o'),('yonly','o'),('b','nox'),('b','noy'),('a','xonly'),('a','yonly'),('a','o'),('eager','p110')]
  ix=np.random.default_rng(292011).integers(len(networks),size=(10000,len(networks)))
  for a,b in pairs:
   for metric in ('update','total','scans','init','init_scans','arcs'):
    x,y=(np.array([maps[c,m,meth][metric] for m in networks]) for meth in [a,b])
    assert x.sum()>0 and y.sum()>0
    l,h=np.percentile(100*(1-y[ix].sum(1)/x[ix].sum(1)),[2.5,97.5])
    p=sum(r[metric]>t[metric] for m in networks for r,t in zip(groups[c,m,a],groups[c,m,b]))
    ef.append(dict(case=c,base=a,method=b,metric=metric,baseline=x.sum(),value=y.sum(),reduction=100*(1-y.sum()/x.sum()),speedup=x.sum()/y.sum(),low=l,high=h,wins=sum(x>y),paired=p,n=reps*len(networks)))
  if c=='check':
   for a,b in [('rebuild','ro'),('rebuild','rp'),('gl','glo'),('b','o'),('b','d')]:
    for metric in ('update','total','scans','init','init_scans','arcs'):
     x,y,z=[g[c,v][metric] for v in [a,b,'d']]
     u,v,w=1-y/x,1-z/y,1-z/x
     assert abs((1-u)*(1-v)-(1-w))<1e-12
     ladder.append(dict(base=a,variant=b,metric=metric,original=x,enhanced=y,BiCoR=z,first_pct=100*u,second_pct=100*v,overall_pct=100*w,identity_error=abs((1-u)*(1-v)-(1-w))))
 save('map',list(maps.values()));save('summary',list(g.values()));save('effects',ef);save('steps',ladder)
 ys={a:sorted(st.median(t) for m in run.M for t in zip(*wall[m,a])) for a in ('d','broadcast','rebuild')}
 save('latency',[dict(rank=(i+1)/8,**{k:v[i] for k,v in ys.items()}) for i in range(800)])
 print('Completed',len(runs),'runs',len(verify),'inputs',checks,'query versions')
 print('Wall median and range',[(k,st.median(v),min(v),max(v)) for k,v in ys.items()])
 for m in run.M:
  for r in read('tables/fixed_map.csv'):
   if r['map']==m and r['method']=='d' and r['subset']=='all':
    assert int(r['scans'])==maps['check',m,'d']['repair_scans']
    assert int(r['stopped'])==maps['check',m,'d']['stops']
 for r in read(Path(os.environ['REF'])/'previous.csv'):
  c,m=r['case'],r['map']
  a={'opt':'d','d':'eager','off':'p110'}[r['method']]
  if (c,m,a) in maps:
   for k in set(metrics).intersection(r):assert float(r[k])==maps[c,m,a][k],(c,m,a,k)
 for (c,m,a),x in maps.items():
  if a=='broadcast':
   for k in metrics: assert x[k]==maps[c,m,'d'][k],(c,m,k)
  if a in ('ro','rebuild','gl','rp','glo'):assert x['late']==x['probes']==0
 assert len(runs)==3340
 for c in ['check','s31','s53']:
  for a in ['eager','p110']:
   assert not sum(v['differences'] for v in audit if v['other']==a and v['map'] in run.M and v['rep']==0 and v['case']==c)
 print('Verified probe, original controls, broadcast and fixed-input counters')
def fixed():
 ff=[];out=[]
 for m in run.M:
  rows=read(f'fixed/{m}-check.csv')
  for subset in ('all','multi','single'):
   sets=defaultdict(list)
   for r in rows:
    if subset=='all' or (int(r['runs'])>1)==(subset=='multi'):sets[r['method']].append(r)
   assert len(sets)==12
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
