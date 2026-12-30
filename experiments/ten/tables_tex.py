"""Build main tables, ablation panel, latency ECDF, seed rows and in-text results from this run."""
import sys,csv,statistics as st
from pathlib import Path
from run import methods,case,maps,seeds
base=Path(__file__).resolve().parent
paper=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else base.parent/'paper'
def read(p):
 with (base/p).open() as f:return list(csv.DictReader(f))
def nums(r):
 return {k:float(v) for k,v in r.items() if k not in ('method','group','map','metric','seed')}
M={(r['map'],r['method']):nums(r) for r in read('tables/maps.csv')}
H={(r['map'],int(r['seed']),r['method']):nums(r) for r in read('tables/histories.csv')}
G={(r['group'],r['method']):nums(r) for r in read('tables/summary.csv')}
T={a:G['all',a] for a in methods}
E={(r['method'],r['metric']):nums(r) for r in read('tables/effects.csv')}
assert len(M)==80 and len(H)==240
mult={r['map']:int(r['multi']) for r in read('tables/witnesses.csv')}
assert all(int(r['hits'])==int(H[r['map'],17,'d']['dirty']) for r in read('tables/witnesses.csv'))
assert sum(mult.values())==821
names=dict(gl=r'Grouped L2~\cite{deeper}',boba=r'BOBA*~\cite{boba}',enh=r'BOA*$_{\rm enh}$~\cite{boba}',tbda=r'T-BDA~\cite{tmda}',plus=r'BDA+~\cite{bdaplus}',adaptive=r'Bi-objective Adaptive A*~\cite{adaptive}',d=r'\textbf{BiCoR}')
def row(vals):return ' & '.join(map(str,vals))+r'\\'+'\n'
def bf(v,yes):return r'\textbf{'+v+'}' if yes else v
def write(target,lines):(paper/target).write_text(''.join(lines))
lines=[];initial=0
for m in maps:
 for s in seeds:
  with (base/'cases'/(case(m,s)+'.ref')).open() as f:
   tag,n,k,v,e=f.readline().split();assert tag==m and n=='512' and k=='100'
   od=[next(f) for _ in range(512)];assert int(next(f))==0 and int(next(f))==512
   size=[int(next(f).split()[1]) for _ in range(512)]
   if s==17:fixed=(od,size);initial+=sum(size)
   else:assert fixed==(od,size)
 vals=[m,f'{int(v):,}',f'{int(e):,}',f'{st.mean(size):.2f}',max(size),int(H[m,17,'d']['dirty']),mult[m]]
 for a in names:
  for k in ['update','total']:
   z=M[m,a][k]
   vals.append(bf(f'{z:.3f}',z==min(M[m,b][k] for b in names)))
 lines.append(row(vals))
assert initial==32112
write('figures/networks.tex',lines+['\\bottomrule\n'])
lines=[]
for a,name in names.items():
 if a in ('adaptive','d'):lines.append('\\midrule\n')
 vals=[name]
 for k,dec in [('init',3),('update',3),('total',3),('p99',2),('rss',1)]:
  z=T[a][k]
  vals.append(bf(f'{z:.{dec}f}',z==min(T[b][k] for b in names)))
 lines.append(row(vals))
write('mainrows.tex',lines+['\\bottomrule\n'])
p=paper/'stressrows.tex';rest=p.read_text().splitlines(keepends=True)[3:];lines=[]
for s in seeds:
 x,y=[sum(H[m,s,a]['update'] for m in maps) for a in ('rebuild','d')]
 h=sum(H[m,s,'d']['dirty'] for m in maps)
 lines.append(row([f'Seed {s}',f'{h/5120:.2f}\\%',f'{x:.3f}',f'{y:.3f}',f'{100*(1-y/x):.1f}\\%']))
write('stressrows.tex',lines+rest)
lat={}
for a in ('d','adaptive','plus'):
 times=[]
 for m in maps:
  for s in seeds:
   series=[[int(x['wall_ns']) for x in read(f'raw/{case(m,s)}_{a}_{r}.csv')[1:]] for r in range(6)]
   times.extend(st.median(vals)/1e6 for vals in zip(*series,strict=True))
 assert len(times)==3000
 lat[a]=sorted(times)
with (paper/'figures/latency.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['rank',*lat])
 for j,t in enumerate(zip(*lat.values())):w.writerow([(j+1)/30,*t])
print('Latency (min,median,max)',{k:(min(t),st.median(t),max(t)) for k,t in lat.items()})
c=T['rebuild'];d=T['d'];a=T['adaptive'];b=T['plus']
write('controlrows.tex',[row([label,f"{t['sweeps']:,.1f}",f"{t['reverse']/1e6:.2f}",f"{t['update']:.3f}",f"{t['total']:.3f}"]) for label,t in [('Recompute',c),('BiCoR',d)]]+['\\bottomrule\n'])
def pc(v):return f'{v:.2f}\\%'
def f3(v):return f'{v:.3f}'
out={}
for key,code in [('Adaptive','adaptive'),('BDA','plus'),('Grouped','gl'),('Boba','boba'),('Control','rebuild')]:
 for metric,suf in [('update','Update'),('total','Total')]:
  v=E[code,metric]
  out[key+suf]=pc(v['saving'])
  out[key+suf+'CI']=f"$[{v['lo']:.2f},{v['hi']:.2f}]\\%$"
  print(code,metric,v['wins'],v['hist_wins'],pc(v['saving']))
for key,t in [('Adaptive',a),('Bicor',d),('BDA',b)]:
 out[key+'CPU']=f3(t['update'])
for k,v in lat.items():out[{'d':'Bicor','adaptive':'Adaptive','plus':'BDA'}[k]+'Latency']=f'{st.median(v):.2f}'
for m in ('CTR','USA'):
 out[m+'Update']=pc(M[m,'adaptive']['update_saving_pct'])
 print(m,M[m,'adaptive']['update'],M[m,'d']['update'],M[m,'adaptive']['rss'],M[m,'d']['rss'])
out['LargeTotal']=pc(G['large','adaptive']['total_saving_pct'])
out['LargeBDA']=pc(G['large','plus']['update_saving_pct'])
out['BDAReverse']=pc(100*(1-d['reverse']/b['reverse']))
out['ControlReverse']=pc(100*(1-d['reverse']/c['reverse']))
out['AdaptiveMedian']=pc(E['adaptive','update']['map_median'])
out['AdaptiveRSS']=f"{M['USA','adaptive']['rss']:,.1f}"
out['BicorRSS']=f"{M['USA','d']['rss']:,.1f}"
out['AdaptiveEdges']=f"{3*a['arcs']/1e6:.2f}"
out['BicorEdges']=f"{3*d['arcs']/1e6:.2f}"
out['AdaptiveLearn']=f"{3*a['learn']/1e6:.2f}"
out['MinExternal']=pc(min(T[j]['update_saving_pct'] for j in list(names)[:5]))
out['MaxExternal']=pc(max(T[j]['update_saving_pct'] for j in list(names)[:5]))
out['MinExternalTotal']=pc(min(T[j]['total_saving_pct'] for j in list(names)[:5]))
out['MaxExternalTotal']=pc(max(T[j]['total_saving_pct'] for j in list(names)[:5]))
out['MatchCount']=f"{3000-sum(int(x['adaptive_different_routes']) for x in read('tables/audit.csv') if x['rep']=='0'):,}"
print('BiCoR, Control, Adaptive, BDA+',d,c,a,b)
print('Lowest map means:',[(m,k,min(names,key=lambda j:M[m,j][k])) for m in maps for k in ['update','total']])
print('Six large comparisons',[(m,s,H[m,s,'adaptive']['update_saving_pct']) for m in maps[-2:] for s in seeds])
write('results.tex',[r'\newcommand{\res'+k+'}{'+v+'}\n' for k,v in out.items()])
