from aggregate import *
from auxrun import plans,micro,road
import itertools
from statistics import median
def pc(a,b):return 100*(1-b/a)
def summary(kind):
 rows=[];ins={};work={};times=defaultdict(list)
 for name,n,r,methods in plans(kind):
  g=name.split('-')[0];case=name.split('-')[1]
  panel='common' if kind=='common' else ('frag' if 'frag' in case else 'rand') if n==32 else case+'_'+str(n)
  last=None;prev=0
  for j,m in enumerate(methods):
   tag=f'{name}_{n}_{r}_{m}'
   l=Path('aux/logs/'+kind+'_'+tag).read_text().split()
   assert l[4:9]==[name,str(n),m,'0',str(j)] and float(l[9])>=prev
   cpu=l[2];prev=float(l[9])
   if last is None:last=cpu
   assert last==cpu
   data=raw('aux/raw/'+tag+'.csv')
   assert len(data)==(101 if kind=='common' else 97 if n==32 else 18 if 'G32' in name else 65)
   assert all(z==x['z'] for z,x in enumerate(data))
   sig=[(x.get('deleted',x.get('edges')),x['changed'],x['points']) for x in data]
   assert ins.setdefault((name,n),sig)==sig
   if 'verified' in data[0]:assert all(x['verified']==n for x in data)
   u=data[(2 if case=='G32' else 1):];init=data[0]
   t=dict(panel=panel,history=name,map=g,n=n,rep=r,method=m,core=cpu,position=j)
   t.update(init=init['cpu_ns']/1e9,update=total(u,'cpu_ns')/1e9,total=total(data,'cpu_ns')/1e9,p99=sorted(x['wall_ns'] for x in u)[math.ceil(.99*len(u))-1]/1e6,rss=(max(x.get('rss',x.get('rss_kb')) for x in data)-init.get('base',init.get('base_kb')))/1024)
   for k in 'dirty retry stops sweeps scans arcs reverse probes excluded late unreachable'.split():t[k]=total(u,k) if k in init and 'verified' not in init else None
   if 'verified' not in init:
    z=[tuple(x[k] for k in ['id_hash','scans','arcs','retry','dirty','sweeps','reverse','repair_scans']) for x in data]
    assert work.setdefault((name,n,m),z)==z
   rows.append(t);times[panel,name,m].append(t)
 save(kind+'_runs',rows)
 keys=list(rows[0])[8:];hist=[];allrows=defaultdict(list)
 for (p,h,m),v in times.items():
  assert len(v)==(5 if kind=='common' else 6)
  t=dict(panel=p,history=h,map=h.split('-')[0],method=m,**{k:median(x[k] for x in v) if v[0].get(k) is not None else None for k in keys})
  hist.append(t);allrows[p,m].append(t)
 save(kind+'_histories',hist)
 overall=[]
 for (p,m),v in allrows.items():
  t=dict(panel=p,method=m,histories=len(v),**{k:(median if k in ['rss','p99'] else sum)(x[k] for x in v) if v[0].get(k) is not None else None for k in keys})
  if kind=='multi':
   x=allrows[p,'bounded'];assert all(i['history']==j['history'] for i,j in zip(x,v))
   assert all(i['dirty']==j['dirty'] for i,j in zip(x,v)) or m=='rebuild'
   t.update(saved=pc(t['update'],total(x,'update')),scan_saved=pc(t['scans'],total(x,'scans')),wins=sum(i['update']<j['update'] for i,j in zip(x,v)))
   a,b=[np.array([sum(k['update'] for k in z if k['map']==name) for name in sorted({k['map'] for k in z})]) for z in [v,x]]
   ix=np.array(list(itertools.product(range(4),repeat=4))) if len(a)==4 else np.random.default_rng(719).integers(6,size=(20000,6))
   t['low'],t['high']=np.percentile(pc(a[ix].sum(1),b[ix].sum(1)),[2.5,97.5])
  overall.append(t)
 save(kind+'_summary',overall)
 print(kind,len(rows),'runs',len(ins),'inputs')
def rho(rows,k,j):
 def ranks(key):
  a={};i=0
  for value,vs in itertools.groupby(sorted(x[key] for x in rows)):
   n=len(list(vs));a[value]=i+(n+1)*.5;i+=n
  return [a[x[key]] for x in rows]
 return st.correlation(ranks(k),ranks(j))
def fixedcalls():
 calls=[];full=[];pairs=[];panels=defaultdict(list)
 for name,n in micro:
  m,c=name.split('-')
  panel=('frag' if 'frag' in c else 'rand') if n==32 else c
  rows=read('aux/micro/'+name+'.csv')
  observed=raw('aux/micro/'+name+'.out')
  if n==32:ref=raw('aux/raw/'+name+'_32_0_d.csv')
  else:ref=raw('raw/'+name+'_d_0.csv')
  assert len(observed)==len(ref) and all(all(i[k]==j[k] for k in i) for i,j in zip(observed,ref)),name
  for r in rows:
   assert int(r['runs'])>=2 and int(r['limit'])>0
   x=dict(history=name,map=m,panel=panel,**{k:float(v) for k,v in r.items()})
   x['norm']=x['area']/max(1,x['box']);x['pct']=pc(x['d_ns'],x['p_ns'])
   calls.append(x);panels[panel].append(x)
  if n!=32 and c!='check':continue
  assert observed==raw('aux/free/'+name+'.out')
  rr=raw('aux/free/'+name+'.csv')
  events={(r['z'],r['id']):r for r in rr if r['runs']>1}
  assert {(int(r['z']),int(r['id'])) for r in rows}=={k for k,r in events.items() if r['limit']>0}
  for r in events.values():full.append(dict(history=name,map=m,panel=panel,drop=r['d']-r['p'],**r))
  if c=='check':
   reachable=[r for r in rr if r['reachable']]
   y=dict(case='check',map=m,reachable=len(reachable),multi=len(events))
   for mode in ['b','d']:
    y[mode+'_fixed']=total(reachable,mode)
    y[mode+'_online']=total(raw('raw/'+name+'_'+mode+'_0.csv')[1:],'scans')
   pairs.append(y)
 save('pairs',pairs);save('geometry',full);save('calls',calls)
 out=[]
 for p,v in panels.items():
  u,w=total(v,'d_ns'),total(v,'p_ns')
  out.append(dict(case=p,attempts=len(v),d=u/1e6,p=w/1e6,saving=pc(u,w),wins=sum(total([x for x in v if x['history']==h],'p_ns')<total([x for x in v if x['history']==h],'d_ns') for h in set(r['history'] for r in v))))
 save('micro',out)
 results=[]
 for key,ps in [('main',['check']),('road',['frag','rand'])]:
  data=[r for r in full if r['panel'] in ps];timed=[r for r in calls if r['panel'] in ps]
  positive=sorted((r for r in timed if r['area']>0),key=lambda r:r['norm'])
  q=lambda a:pc(total(a,'d_ns'),total(a,'p_ns'))
  results.append(dict(panel=key,n=len(data),calls=len(timed),area=rho(data,'area','drop'),count=rho(data,'runs','drop'),norm=rho(timed,'norm','pct'),lower=q(positive[:len(positive)//4]),upper=q(positive[3*len(positive)//4:])))
 save('corr',results)
 print('uninterrupted',len(full),'matched',len(calls),'B and D',total(pairs,'b_fixed'),total(pairs,'d_fixed'))
if __name__=='__main__':
 for k in sys.argv[1:]:
  if k=='micro':fixedcalls()
  else:summary(k)
