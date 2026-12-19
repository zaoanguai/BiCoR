"""Format the eight numerical tables from unrounded aggregated records."""
from pathlib import Path
import csv
import sys

root = Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[1]/'results'
def data(folder,name,*keys):
    path = root/folder
    if (path/'tables').is_dir():
        path /= 'tables'
    with open(path/(name+'.csv')) as f:
        return {tuple(row[k] for k in keys):row for row in csv.DictReader(f)}

def table(n,name,header,rows):
    print(f'## Table {n} · {name}\n')
    print('| '+' | '.join(header)+' |')
    print('|:---|'+'---:|'*(len(header)-1))
    for row in rows:
        assert len(row)==len(header)
        print('| '+' | '.join(str(k) for k in row)+' |')
    print()

def fmt(x,n=3):
    return f'{float(x):.{n}f}'
def metrics(x):
    return [fmt(x[k],n) for k,n in zip(('init','update','total','p99','rss'),(3,3,3,2,1))]
def saved(b,d):
    return 100*(1-float(d)/float(b))

online=data('main','summary','case','method')
extra=data('extended','summary','method')
solvers=data('main','common_summary','method')
bounds=data('bounds','ablation','method')
multi=data('main','multi_summary','panel','method')
micro=data('main','micro','case')
main={m:r for (c,m),r in online.items() if c=='check'}
assert metrics(main['d'])==metrics(extra['d',])
print('# Paper tables\n\nCPU times in seconds unless indicated. P99 is batch wall time in ms. RSS is incremental memory in MiB.\n')
source=root/'figures/networks.tex'
if not source.exists():source=Path(__file__).resolve().parents[1]/'figures/networks.tex'
table(1,'Network summaries',['Map','Vertices','Edges','Mean','Max','Routed','Multi','Update R','Update L2','Update BiCoR','Total R','Total L2','Total BiCoR'],
      [s.rstrip('\\').split(' & ') for s in source.read_text().splitlines() if ' & ' in s])
hdr=['Method','Init','Updates','Total','P99','RSS']
table(2,'Eight networks',hdr,[[name,*metrics(r)] for name,r in [
    ('Recompute',main['rebuild']),('Grouped L2',main['gl']),('BOBA*',extra['b',]),
    ('Grouped BOBA* + Outer',extra['go',]),('Adaptive A* (bi-objective)',extra['a',]),('BiCoR',main['d'])]])
transfer=[]
for m,label in zip('rebuild ro rp gl glo d'.split(),['Recompute','Recompute + Outer','Recompute + Projection','Grouped L2','Grouped L2 + Outer','BiCoR']):
    x=main[m]
    transfer.append([label,fmt(float(x['scans'])/1e6),fmt(x['sweeps'],0),fmt(x['update']),fmt(x['total']),
                     '—' if m=='d' else fmt(saved(x['update'],main['d']['update']),2)])
table(3,'Transfer of pruning rules',['Method','Scans (M)','Prep','Updates','Total','Saved (%)'],transfer)
table(4,'Three networks',hdr,[[label,*metrics(solvers[m,])] for m,label in
    zip(['l2','mp','old','rebuild','d'],['BOS-A* L2','MP+','Pairwise repair','Recompute','BiCoR'])])
stress=[]
for c in 's31 s53 base far age safe5 safe10 safe30'.split():
    x=online[c,'d']
    stress.append([c,fmt(100*float(x['dirty'])/float(x['notify']),2),fmt(online[c,'rebuild']['update']),fmt(x['update'])])
table(5,'Deletion profiles',['History','Routed (%)','Recompute','BiCoR'],stress)
ablations=[]
for m in 'd current trivial clip nox noy o defer idorder nofloor goal p011 p101 p110 broadcast'.split():
    x=bounds[m,]
    ablations.append([m,fmt(float(x['scans'])/1e6),fmt(x['sweeps'],0),fmt(x['update']),fmt(x['delta'],2)])
table(6,'Removal of one mechanism at a time',['Mode','Scans (M)','Prep','Updates','Change (%)'],ablations)
table(7,'Matched calls with separated failures',['History','Calls','BiCoR (ms)','BiCoR-P (ms)','Saved (%)'],
    [[m,micro[m,]['attempts'],*[fmt(micro[m,][k],1) for k in ['d','p','saving']]] for m in
      'check s31 s53 far age safe30 native iid neg long'.split()])
table(8,'Controlled failures',['Runs','Saved 1 source (%)','Saved 4 sources (%)','BiCoR retries','BiCoR-P retries'],
    [[k,*[fmt(multi[f'K{k}_{n}','d']['saved'],2) for n in (4,16)],*[fmt(multi[f'K{k}_16',m]['retry'],0) for m in ('d','bounded')]] for k in (2,4,8)])
