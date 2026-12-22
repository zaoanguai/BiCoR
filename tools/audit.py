"""Validate the published measurements after rebuilding their summaries."""
from pathlib import Path
from collections import defaultdict
import csv, statistics, sys
data=Path(sys.argv[1])
def read(key,kind='main'):
 with (data/kind/'tables'/(key+'.csv')).open() as stream:
  return list(csv.DictReader(stream))
runs=read('runs')
counts=[len(runs),len(read('common_runs')),len(read('multi_runs')),len(read('timings','geometry'))]
assert counts==[3360,75,792,7344]
blocks=defaultdict(list)
for r in runs:
 if r['case'] in ('check','s31','s53'):
  blocks[r['case'],r['map'],r['rep']].append(r)
assert len(blocks)==144
algs=set('d rebuild gl adaptive boba current trivial frozen clip nox noy o b defer idorder goal p110 broadcast eager'.split())
for block in blocks.values():
 assert len(block)==19 and {r['method'] for r in block}==algs and len({r['core'] for r in block})==1
print('Online runs',counts,sum(counts),'primary blocks',len(blocks),'same core and 19 configurations per block')
g=defaultdict(list)
for group in blocks.values():
 for r in group:g[r['map'],r['case'],r['method']].append(r)
S={r['method']:r for r in read('summary') if r['case']=='combined'}
for m in algs:
 for f in ['init','update','total','scans','reverse','groups','sweeps','retry','visited','raised']:
  x=sum(statistics.median(float(i[f]) for i in rows) for k,rows in g.items() if k[2]==m)/3
  assert abs(x-float(S[m][f]))<1e-5,(m,f)
print('Reaggregated main metrics and counters from all 2,736 primary measurements.')
diam=read('diamond','geometry')
assert len(diam)==147
for r in diam:
 assert 2**int(r['n'])==int(r['M'])
 assert int(r['diamond'])==(0 if r['rule']=='c' else 1+4*sum(2**i for i in range(int(r['n']))))
print('Diamond family verified for 49 layouts and 3 rules.')
a=read('chain_predictions','geometry')
assert len(a)==13056 and all(r['predicted_'+k]==r['observed_'+k] for r in a for k in ('scans','edges'))

sample=[q for q in read('geometry') if q['panel']=='check']
assert len(sample)==631 and sum(float(i['area'])>0 for i in sample)==423 and sum(float(i['drop'])>0 for i in sample)==342
assert 5452-len(sample)==4821
ge=read('geometry')
for k,a0,a1 in [('rand',2282,2273),('frag',4927,4917),('check',631,618)]:
 subset=[i for i in ge if i['panel']==k]
 assert len(subset)==a0 and all(int(i['runs'])>=2 for i in subset)
 assert sum(int(i['limit'])>0 for i in subset)==a1
multi={i['label'] for i in read('summary','geometry') if int(i['runs'])>=2}
assert len(multi)==33 and len([r for r in read('chain_predictions','geometry') if r['case'].split('-')[-1] in multi])*4==50688

assert len([x for x in read('calls') if float(x['runs'])>=2])==12729
for field,expected in [('update',88.33),('total',78.58),('reverse',94.10)]:
    value=100*(1-float(S['d'][field])/float(S['rebuild'][field]))
    assert round(value,1 if field=='reverse' else 2)==expected
    print(field,round(value,3))
with open(Path(__file__).resolve().parents[1]/'results/verify/queue.csv') as src:
    queue=list(csv.DictReader(src))
assert len(queue)==24
assert [sum(int(row[k]) for row in queue) for k in ('d','defer')]==[11602656,12489280]
print('Verified recorded enqueue counters, 12,729 matched calls and 50,688 multi-run chain cases.')
