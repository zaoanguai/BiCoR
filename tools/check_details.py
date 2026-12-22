from pathlib import Path
import sys,csv,itertools,statistics as st,os,collections,math
p=Path(sys.argv[1])/'main'
v=p/'tables'
def read(name):
 with open(name) as f:return list(csv.DictReader(f))
def raw(name):return [{k:int(i) for k,i in r.items()} for r in read(name)]
t=lambda rows,k:sum(z[k] for z in rows)
def pct(x,y):return 100*(1-y/x)
maps="NY BAY COL FLA NW NE CAL LKS".split()
T=collections.Counter()
for m,s in itertools.product(maps,('check','s31','s53')):
 count={}
 for a in ('rebuild','d'):
  for r in range(6):
   rr=raw(p/f'raw/{m}-{s}_{a}_{r}.csv')
   assert len(rr)==101
   assert all(q['reachable']>=z['reachable'] for q,z in zip(rr,rr[1:]))
   keep=[z for q,z in zip(rr,rr[1:]) if q['reachable']==z['reachable']]
   sig=[(i['z'],i['reachable'],i['reverse'],i['dirty'],i['id_hash']) for i in keep]
   assert count.setdefault(a,sig)==sig
   assert count.setdefault('idx',[i['z'] for i in keep])==[i['z'] for i in keep]
   if r==0:
    T[a+'-rev']+=t(keep,'reverse');T[a+'-dirty']+=t(rr[1:],'dirty')
    T[a+'-groups']+=t(rr[1:],'groups')
    T[a+'-batches']+=len(keep);T[a+'-active']+=sum(i['dirty']>0 for i in keep)
print(T, pct(T['rebuild-rev'],T['d-rev']),T['d-dirty']/T['d-groups'])
assert T['d-rev']==40467488 and T['rebuild-rev']==442220337 and T['d-batches']==2290 and T['d-dirty']==15922
for panel in ['rand','frag']:
 g=[r for r in read(v/'geometry.csv') if r['panel']==panel]
 print(panel,'multi',len(g),'positive area',sum(float(i['area'])>0 for i in g),'strict scans',sum(float(i['drop'])>0 for i in g))
 assert all(int(x['drop'])>=0 and (int(x['drop'])==0 or float(x['area'])>0) for x in g)
 h=[r for r in read(v/'multi_histories.csv') if r['panel']==panel]
 for a in ('d','bounded','rebuild'):
  z=[r for r in h if r['method']==a]; assert len(z)==12
  per=[]
  for r in z:
   times=[];tail=[]
   for j in range(6):
    u=raw(p/('aux/raw/'+r['history']+'_32_'+str(j)+'_'+a+'.csv'))[1:];assert len(u)==96
    times.append(t(u,'cpu_ns')/1e9);tail.append(max(i['wall_ns'] for i in u)/1e6)
    assert t(u,'retry')==float(r['retry']) and t(u,'sweeps')==float(r['sweeps'])
   assert abs(st.median(times)-float(r['update']))<1e-8 and abs(st.median(tail)-float(r['p99']))<1e-8
   per.append((st.median(times),st.median(tail),float(r['retry']),float(r['sweeps'])))
  summary,=[i for i in read(v/'multi_summary.csv') if i['panel']==panel and i['method']==a]
  for j,k in enumerate(('update','p99','retry','sweeps')):
   assert abs(float(summary[k])-(st.median if j==1 else sum)(x[j] for x in per))<1e-6
  print(a,[(st.median if j==1 else sum)(x[j] for x in per) for j in range(4)])
counts=collections.Counter()
for k in ('check','s31','s53'):
 rows=[i for i in read(v/'calls.csv') if i['panel']==k]
 print(k,'multi',len(rows),'positive area',sum(float(i['area'])>0 for i in rows))
import subprocess
subprocess.run([sys.executable, str(Path(__file__).with_name('query_summary.py')), '--verify'], check=True)
