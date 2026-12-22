"""Typeset the numerical tables directly from full-precision summaries."""
import csv,sys,statistics
from pathlib import Path
root=Path(sys.argv[1]).resolve()
out=root/'rows';out.mkdir(exist_ok=True)
def read(name):
    with open(root/'main'/'tables'/(name+'.csv')) as f:return list(csv.DictReader(f))
S={(x['case'],x['method']):x for x in read('summary')}
C={x['method']:x for x in read('common_summary')}
T={(x['case'],x['base'],x['metric']):x for x in read('effects')}
M={x['case']:x for x in read('micro')}
A={(x['panel'],x['method']):x for x in read('multi_summary')}
def f(x,k):return float(x[k])
def cell(x,k,p=3):return f'{f(x,k):,.{p}f}'
def save(k,rows):
    with (out/(k+'.tex')).open('w') as file:
        for row in rows:print((' & '.join(row)+r'\\') if isinstance(row,list) else row,file=file)
        print(r'\bottomrule',file=file)
def mainrow(label,r):return [label]+[cell(r,k,p) for k,p in [('init',3),('update',3),('total',3),('p99',2),('rss',1)]]
labels={'d':'BiCoR','rebuild':'Recompute','gl':'Grouped L2','boba':'BOBA*','adaptive':'Adaptive A*','l2':'BOS-A* L2','mp':'MP+','old':'Pairwise repair'}
order=['rebuild','gl','boba','adaptive','d']
save('mainrows',[mainrow(labels[a],S['combined',a]) for a in order])
save('solverrows',[mainrow(labels[a],C[a]) for a in ['l2','mp','old','rebuild','d']])
cases={'check':'Seed 17','s31':'Seed 31','s53':'Seed 53','base':r'32--64 hops, 1\%','far':r'96--128 hops, 1\%','long':r'80--112 hops, 2\%','age':r'32--64 hops, 5\%','safe5':'6 hits per batch','safe10':'13 hits per batch','safe30':'38 hits per batch'}
rows=[]
for c,label in cases.items():
    if c in ['base','long','safe5']:rows.append(r'\midrule')
    r=S[c,'d']
    rows.append([label,f"{100*f(r,'dirty')/f(r,'notify'):.2f}"+r'\%',cell(S[c,'rebuild'],'update'),cell(r,'update'),cell(T[c,'rebuild','update'],'saved',1)+r'\%'])
save('stressrows',rows)
mods={'d':'Full BiCoR','current':'version reuse','trivial':'distance guidance','frozen':'fallback refresh','clip':'shared cutoffs','nox':'primary limit $X$','noy':'secondary limit $Y$','o':'interior dominance','b':'both limits','defer':'enqueue test','idorder':'$h_v$ ordering','goal':'early settlement','p110':'traversal checks','broadcast':'posting index'}
rows=[]
for a,label in mods.items():
    if a in ['current','nox','defer','p110']:rows.append(r'\midrule')
    x=S['combined',a]
    rows.append([r'\textbf{Full BiCoR}' if a=='d' else label,f"{f(x,'scans')/1e6:.3f}",cell(x,'sweeps',1),cell(x,'update'),'---' if a=='d' else f"{f(T['combined',a,'update'],'delta'):+.2f}"])
    if a=='d': rows[-1].append('---')
    else:
        t=T['combined',a,'update']
        rows[-1].append(f"$[{f(t,'delta_low'):.2f},{f(t,'delta_high'):.2f}]$")
save('ablationrows',rows)
micros={'rand':'Random','frag':'Targeted','check':'Seed 17','s31':'Seed 31','s53':'Seed 53','far':'96--128 hops','long':'80--112 hops','age':r'5\% deletion','safe30':'38 hits','native':'Road','iid':'Independent','neg':'Negative'}
rows=[]
for c,label in micros.items():
    if c in ('check','far','native'): rows.append(r'\midrule')
    rows.append([label,cell(M[c],'attempts',0),cell(M[c],'d',2),cell(M[c],'p',2),cell(M[c],'saving',2)+r'\%'])
save('microrows',rows)
save('runrows',[[str(k)]+[cell(A[f'K{k}_{n}','d'],'saved',2) for n in (4,16)]+[cell(A[f'K{k}_16',a],'retry',0) for a in ('d','bounded')] for k in (2,4,8)])
history_rows=[]
for key,label in [('rand','Random'),('frag','Targeted')]:
    group=[A[key,m] for m in ('rebuild','d','bounded')]
    saved=100*(1-f(group[2],'update')/f(group[1],'update'))
    history_rows.append([label]+[cell(x,'update') for x in group]+[f'{saved:.2f}'+r'\%'])
save('historyrows',history_rows)
print('# BiCoR measurement results\n')
print('All CPU entries use seconds except for fixed repair calls. Batch P99 uses milliseconds. Memory uses MiB. Negative changes in the ablation table mean less CPU when disabled.\n')
pairs=[('Network inputs and results','networks','Map | V | E | Mean | Max | Hits | Multi | R update | L2 update | BiCoR update | R total | L2 total | BiCoR total'),('Main results','mainrows','Method | Init | Updates | Total | P99 | RSS'),('Per-query comparison','solverrows','Method | Init | Updates | Total | P99 | RSS'),('Workloads','stressrows','History | Routed | Recompute | BiCoR | Saved'),('Component ablations','ablationrows','Removed | Scans (M) | Preparations | Updates | Change (%) | 95% interval'),('Matched multi-run calls','microrows','History | Calls | BiCoR (ms) | BiCoR-P (ms) | Saved'),('Complete online histories','historyrows','Workload | Recompute (s) | BiCoR (s) | BiCoR-P (s) | Saved'),('Controlled failures','runrows','Runs | One source (%) | Four sources (%) | BiCoR fallbacks | BiCoR-P fallbacks')]
for i,(title,name,header) in enumerate(pairs,1):
    number=['1','2','3','4','5','6(a)','6(b)','7'][i-1]
    print(f'## Table {number}. {title}\n\n| {header} |')
    print('|'+'---|'*(1+header.count('|')))
    for line in ((root/'figures' if name=='networks' else out)/(name+'.tex')).read_text().splitlines():
        if ' & ' in line:print('| '+line.rstrip('\\').replace(' & ',' | ').replace(r'\%','%').replace(r'\textbf{Full BiCoR}','Full BiCoR').replace('---','—').replace('--','–')+' |')
    print()
print('## Savings relative to each baseline\n\n| Method | Update CPU saved | Paired 95% interval | Total CPU saved |\n|---|---|---|---|')
for a in order[:-1]:
    x=T['combined',a,'update']
    print(f"| {labels[a]} | {cell(x,'saved',2)}% | [{cell(x,'low',2)}, {cell(x,'high',2)}]% | {cell(T['combined',a,'total'],'saved',2)}% |")
