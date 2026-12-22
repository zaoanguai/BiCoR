from design import *
from statistics import median,mean
from collections import defaultdict,Counter
import numpy as np
def read(file):
 with open(file) as f:return list(csv.DictReader(f))
def ints(file):return [{k:int(v) for k,v in r.items()} for r in read(file)]
def save(name,rows):
 with open('tables/'+name+'.csv','w') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
def group(rr,*keys):
 out=defaultdict(list)
 for r in rr:out[tuple(r[k] for k in keys)].append(r)
 return out
def pct(y,x):return 100*(1-y/x) if x else 0
def total(rr,k):return sum(v[k] for v in rr)
def rank(a):
 _,idx,n=np.unique(a,return_inverse=True,return_counts=True)
 return (np.cumsum(n)-(n-1)/2)[idx.reshape(-1)]
def rho(x,y):
 x=rank(x);y=rank(y)
 if min(x.std(),y.std())<1e-10:return ''
 return float(np.corrcoef(x,y)[0,1])
def boot(x,y):
 x=np.array(x);y=np.array(y)
 ii=np.random.default_rng(42778).integers(len(x),size=(20000,len(x)))
 return np.percentile(100*(1-y[ii].sum(1)/x[ii].sum(1)),[2.5,97.5])
def synthetic():
 schedule={}
 for l in Path('logs/runs').read_text().splitlines():
  name,n,rep,pos,m,cpu,t,dt=l.split()
  idx=(name,int(n),int(rep),m);assert idx not in schedule;schedule[idx]=int(cpu),int(pos)
 assert len(schedule)==7344
 for name,n,rep,order in tasks():
  assert len({schedule[name,n,rep,m][0] for m in order})==1
  assert all(schedule[name,n,rep,m][1]==i for i,m in enumerate(order))
 runs=[];series=[];summary=[];bybatch=[]
 fields='scans arcs retry sweeps discard'.split()
 for name,label,n,k,g,seed in dataset():
  obs=ints(f'audit/{name}.csv')
  assert len(obs)==16*16
  for a in obs:
   assert (a['front'],a['failed'],a['runs'],a['inner'],a['maxgap'],a['rankarea'],a['excess'])==(n,k,len(g)+1,sum(g),max(g,default=0),sum(v*(v-1)//2 for v in g),sum(v-1 for v in g))
   if a['z']==2:assert a['area']==128**2*a['rankarea']
  for nq in [4,16]:
   events=[a for a in obs if a['id']<nq]
   base=dict(label=label,seed=seed,queries=nq,front=n,failed=k,runs=len(g)+1,span=k+sum(g),maxgap=max(g,default=0),rankarea=events[0]['rankarea'],excess=events[0]['excess'],area=mean(x['area'] for x in events),d_free=total(events,'d'),p_free=total(events,'p'))
   batches=group(events,'z')
   seriesrow=base.copy();allm={}
   for m in ['o','d','bounded']:
    copies=[]
    for rep in range(6):
     whole=ints(f'raw/{name}_{nq}_{rep}_{m}.csv')
     assert [r['z'] for r in whole]==list(range(18))
     assert whole[1]['deleted']==4*n
     assert all(v['dirty']==nq and v['changed']==nq and v['points']==nq*n and v['reachable']==nq for v in whole)
     assert all(r['deleted']==4*k for r in whole[2:])
     sig=[tuple(v for key,v in r.items() if key not in ('cpu_ns','wall_ns','rss','base','peak')) for r in whole]
     if rep:assert sig==prior
     else:prior=sig
     elapsed=total(whole[2:],'cpu_ns')/1e6
     runs.append(dict(case=name,nq=nq,rep=rep,mode=m,cpu=schedule[name,nq,rep,m][0],pos=schedule[name,nq,rep,m][1],ms=elapsed,all17_ms=total(whole[1:],'cpu_ns')/1e6,init_ms=whole[0]['cpu_ns']/1e6))
     copies.append(whole[2:])
    code='p' if m=='bounded' else m
    seriesrow[code+'_ms']=median(v['ms'] for v in runs[-6:])
    seriesrow[code+'_17ms']=median(v['all17_ms'] for v in runs[-6:])
    for key in fields:seriesrow[code+'_'+key]=total(copies[0],key)
    allm[code]=copies
    # The exact strip audit fixes registration bounds. Online arms may
    # already have refreshed them during the initial exit deletion.
    seriesrow[code+'_setup_raised']=whole[1]['raised']
    if code in ('d','p') and not seriesrow[code+'_retry'] and not whole[1]['raised']:
     assert seriesrow[code+'_scans']==base[code+'_free']
   if not base['rankarea']:assert all(seriesrow['d_'+f]==seriesrow['p_'+f] for f in fields)
   series.append(seriesrow)
   for j in range(16):
    h=batches[j+2,];u={m:median(rr[j]['cpu_ns'] for rr in allm[m]) for m in 'dp'}
    bybatch.append(dict(label=label,seed=seed,nq=nq,z=j+2,rankarea=h[0]['rankarea'],area=mean(v['area'] for v in h),drop=total(h,'drop'),d_free=total(h,'d'),d_ns=u['d'],p_ns=u['p'],saved_ns=u['d']-u['p']))
 save('series',series);save('timings',runs);save('batch',bybatch)
 for (label,nq),rr in group(series,'label','queries').items():
  assert len(rr)==len(seeds)
  d=[v['d_ms'] for v in rr];p=[v['p_ms'] for v in rr]
  lo,hi=boot(d,p)
  header={k:v for k,v in rr[0].items() if k in 'label queries front failed runs span maxgap rankarea excess'.split()}
  sums={k:total(rr,k) for k in rr[0] if k.startswith(('d_','p_','o_'))}
  summary.append(dict(**header,area=mean(v['area'] for v in rr),ms_saved=pct(sum(p),sum(d)),low=lo,high=hi,wins=sum(y<x for x,y in zip(d,p)),ms_saved_vs_o=pct(sum(p),sums['o_ms']),all17_saved=pct(sums['p_17ms'],sums['d_17ms']),free_scan_saved=pct(sums['p_free'],sums['d_free']),scan_saved=pct(sums['p_scans'],sums['d_scans']),hits=16*nq*len(rr),**sums))
 save('summary',summary)
 print('verified',len(runs),'online replays and',sum(18*v['nq'] for v in runs),'query versions,',len(summary),'groups')
 print('synthetic diagnostic',sum(v['queries']*16 for v in series if v['queries']==16),'fixed hits')
if __name__=='__main__':synthetic()
