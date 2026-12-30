from run import methods,maps,seeds,order,case,exe,mode
from pathlib import Path
import statistics as st,csv,numpy as np,collections as co
def read(p):
 with open(p) as f:return list(csv.DictReader(f))
def save(k,a):
 with open('tables/'+k+'.csv','w') as f:
  w=csv.DictWriter(f,fieldnames=list(a[0]));w.writeheader();w.writerows(a)
Path('tables').mkdir(exist_ok=True)
old={(x['map'],int(x['seed'])):x for x in read('old_work.csv') if x['method']=='d'}
records=[];audit=[];per={};av={};md={};seen={};sig={}
def reduce(A,fun):
 return {k:fun([x[k] for x in A]) for k in metrics}
def percent(x,y):return 100*(1-y/x)
for m in maps:
 for s in seeds:
  name=case(m,s)
  for r in range(6):
   cpus=set();time0=0
   for j,a in enumerate(order(m,s,r)):
    tag=f'{name}_{a}_{r}'
    c,p,ts,*cmd=Path('logs',tag+'.log').read_text().splitlines()[0].split()
    assert int(p)==j and float(ts)>time0 and cmd==['taskset','-c',c,'bin/'+exe(a),name,'512',mode(a),'0']
    cpus.add(int(c));time0=float(ts)
    t=[{k:int(v) for k,v in x.items()} for x in read('raw/'+tag+'.csv')]
    assert len(t)==101 and all(x['z']==k and x['cpu_ns']>0 for k,x in enumerate(t)) and t[0]['dirty']==512
    for key,cols in [(name,'points reachable deleted changed'),(name+a,'dirty groups id_hash scans arcs reverse sweeps retry')]:
     w=[tuple(x[b] for b in cols.split()) for x in t]
     assert seen.setdefault(key,w)==w,(key,tag)
    u=t[1:];sig[a]=[(x['dirty'],x['id_hash']) for x in u]
    clean=[x for k,x in enumerate(u) if x['reachable']==t[k]['reachable']]
    def count(k,X=u):return sum(x[k] for x in X)
    z=dict(init=t[0]['cpu_ns']/1e9,update=count('cpu_ns')/1e9,total=count('cpu_ns',t)/1e9,
      p99=sorted(x['wall_ns'] for x in u)[98]/1e6,rss=(max(x['rss'] for x in t)-t[0]['base'])/1024,
      clean_cpu=count('cpu_ns',clean)/1e9,clean_count=len(clean),**{k:count(k) for k in 'dirty groups sweeps reverse scans arcs retry'.split()})
    z['prep_edges']=sum(x.get('prep_edges',0) for x in u)
    z['learn']=sum(x.get('learn',0) for x in u)
    z['clean_reverse']=count('reverse',clean)
    if a=='d':
     for k in 'dirty groups sweeps reverse scans arcs clean_count'.split():
      assert z[k]==float(old[m,s][k]),(name,k,z[k],old[m,s][k])
    metrics=list(z)
    records.append(dict(map=m,seed=s,rep=r,method=a,core=c,position=j,**z))
   assert len(cpus)==1
   audit.append(dict(map=m,seed=s,rep=r,core=int(c),checks=len(methods)*101*512,**{k+'_different_routes':sum(v!=w for v,w in zip(sig[k],sig['d'])) for k in sig if k!='d'}))
  for a in methods:
   rr=[x for x in records[-6*len(methods):] if x['method']==a];assert len(rr)==6
   per[m,s,a]=reduce(rr,st.median)
 for a in methods:av[m,a]=reduce([per[m,s,a] for s in seeds],st.mean)
def annotate(v,d):
 return dict(**v,**{k+'_saving_pct':percent(v[k],d[k]) for k in ('update','total','clean_cpu')})
save('runs',records);save('audit',audit)
save('histories',[dict(map=m,seed=s,method=a,**annotate(v,per[m,s,'d'])) for (m,s,a),v in per.items()])
save('maps',[dict(map=m,method=a,**annotate(v,av[m,'d'])) for (m,a),v in av.items()])
summary=[]
for group,M in [('all',maps),('large',maps[-2:]),('original',maps[:-2])]:
 for a in methods:
  v=reduce([av[m,a] for m in M],sum)
  for k in ('p99','rss'):v[k]=st.median(av[m,a][k] for m in M)
  md[group,a]=v
  summary.append(dict(group=group,method=a,**annotate(v,md[group,'d'])))
save('summary',summary)
ix=np.random.default_rng(292011).integers(10,size=(10000,10))
effects=[]
for a in methods[1:]:
 for k in ('update','total','clean_cpu','arcs','scans'):
  x,y=[np.array([av[m,b][k] for m in maps]) for b in (a,'d')]
  lo,hi=np.percentile(percent(x[ix].sum(1),y[ix].sum(1)),[2.5,97.5])
  effects.append(dict(method=a,metric=k,saving=percent(x.sum(),y.sum()),lo=lo,hi=hi,ratio=x.sum()/y.sum(),wins=int(sum(x>y)),hist_wins=sum(per[m,s,a][k]>per[m,s,'d'][k] for m in maps for s in seeds),map_median=st.median(percent(x,y))))
save('effects',effects)
print('PASS',len(records),'runs',sum(x['checks'] for x in audit),'query-version checks. BiCoR workload counters match all archived histories.')
for z in summary[:8]:
 print(z['group'],z['method'],*(f'{z[k]:.4f}' for k in 'init update total update_saving_pct total_saving_pct p99 rss clean_cpu dirty reverse'.split()))
for m in maps:
 print(m,*(f"{av[m,a]['update']:.4f}" for a in methods),*(f"{percent(av[m,a]['update'],av[m,'d']['update']):.2f}" for a in methods[1:]))
for z in effects:
 if z['metric'] in ('update','total'):print(z)
