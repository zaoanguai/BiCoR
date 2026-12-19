import os,io,tarfile,csv,statistics as st,re
from pathlib import Path
from run import maps,modes,plan
import numpy as np
from collections import defaultdict
base=Path(os.environ['S'])
def read(p):
 with open(p) as f:return list(csv.DictReader(f))
def save(name,rows):
 with open('tables/'+name+'.csv','w',newline='') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
def total(v,k):return sum(x[k] for x in v)
def raw(f):return [{k:int(v) for k,v in r.items()} for r in csv.DictReader(f)]
def change(x,y):return 100*(x/y-1)
orig={}
with tarfile.open(base/'records.tar.gz','r|gz') as archive:
 for entry in archive:
  m=re.fullmatch('raw/([A-Z]+)-check_d_0.csv',entry.name)
  if m:orig[m[1]]=raw(io.StringIO(archive.extractfile(entry).read().decode()))
assert len(orig)==8
runs=[];sig={};groups=defaultdict(list)
for m,i,order in plan():
 core=None;prev=0
 for j,a in enumerate(order):
  tag=f'{m}_{i}_{a}'
  log=Path('logs/'+tag).read_text().split()
  assert int(log[1])==j and log[6:10]==[m+'-check','512',a,'0'] and log[-1]=='0' and float(log[0])>=prev
  prev=float(log[-2])
  if core is None:core=int(log[4])
  assert core==int(log[4])
  with open('raw/'+tag+'.csv') as f:rr=raw(f)
  assert len(rr)==101 and all(x['z']==z for z,x in enumerate(rr))
  for x,y in zip(rr,orig[m]):
   assert all(x[k]==y[k] for k in ['z','deleted','changed','points','reachable'])
   assert x['cpu_ns']>=x['reverse_ns']>=0
   if x['z']:
    assert x['sweeps']<=x['groups']
    if a=='current':assert x['sweeps']==x['prepared'] and x['reused_for_retry']<=x['sweeps']
    else:assert x['prepared']==x['reused_for_retry']==0
  u=rr[1:]
  stable=[tuple(x[k] for k in x if k not in ('wall_ns','cpu_ns','reverse_ns','base','peak','rss')) for x in rr]
  assert sig.setdefault((m,a),stable)==stable
  mismatch=sum(x['dirty']!=y['dirty'] or x['id_hash']!=y['id_hash'] for x,y in zip(u,orig[m][1:]))
  r=dict(map=m,method=a,rep=i,pos=j,cpu=core,update=total(u,'cpu_ns')/1e9,reverse_s=total(u,'reverse_ns')/1e9,total=total(rr,'cpu_ns')/1e9,mismatch=mismatch)
  r.update({k:total(u,k) for k in 'dirty groups sweeps reverse scans arcs retry stops repair_scans late probes prepared reused_for_retry'.split()})
  runs.append(r);groups[m,a].append(r)
assert len(runs)==192
save('runs',runs);rows=[]
for m in maps:
 for a in modes:
  vals=groups[m,a];assert len(vals)==12 and total(vals,'pos')==6
  rows.append(dict(map=m,method=a,**{k:st.median(t[k] for t in vals) for k in list(vals[0])[5:]}))
save('maps',rows)
summ=[dict(method=a,**{k:total([r for r in rows if r['method']==a],k) for k in list(rows[0])[2:]}) for a in modes]
save('new',summ)
for v in summ:print(v)
old=read(base/'map.csv')
data={(r['map'],r['method']):r for r in old if r['case']=='check'}
data.update({(r['map'],r['method']):r for r in rows})
order='d current trivial clip nox noy o defer idorder nofloor goal p011 p101 p110 broadcast b eager'.split()
fx={r['method']:float(r['ms']) for r in read(base/'fixed.csv') if r['subset']=='all'}
out=[]
idx=np.random.default_rng(292011).integers(8,size=(10000,8))
for a in order:
 t=dict(method=a,source='additional' if a in modes else 'original')
 for k in ('update','sweeps','scans','reverse','arcs','retry','groups','dirty'):
  x,y=[np.array([float(data[m,method][k]) for m in maps]) for method in (a,'d')]
  t[k]=x.sum()
  if k=='update':
   t.update(delta=change(x.sum(),y.sum()),ratio=x.sum()/y.sum(),saving=100*(1-y.sum()/x.sum()),slower=int((x>y).sum()))
   t['low'],t['high']=np.percentile(change(x[idx].sum(1),y[idx].sum(1)),[2.5,97.5])
 t['fixed_delta']=change(fx[a],fx['d']) if a in fx else ''
 out.append(t)
 print(a,*[round(t[k],3) for k in ['update','delta','ratio','saving','low','high','slower']],t['fixed_delta'])
save('ablation',out)
print('Verified 192 runs,',len(runs)*512*101,'pair-versions. Only the two new controls were timed.')
