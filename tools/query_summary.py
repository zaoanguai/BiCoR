from pathlib import Path
import sys,csv,itertools,statistics as st,os,collections,math
def read(name):
 with open(name) as f:return list(csv.DictReader(f))
def raw(name):return [{k:int(i) for k,i in r.items()} for r in read(name)]
t=lambda rows,k:sum(z[k] for z in rows)
def pct(x,y):return 100*(1-y/x)
logs=[i.split() for i in Path('order.txt').read_text().splitlines()]
assert len(logs)==72
for s in [31,53]:
 totals=[0.,0.]
 for m in ['NW','COL','CAL']:
  order=[r for r in logs if r[0]==f'{m}-q{s}']
  assert len(order)==12 and len({r[1] for r in order})==1
  assert [r[4] for r in order]==[order[0][4],order[1][4],order[1][4],order[0][4]]*3
  assert {r[4] for r in order}=={'d','rebuild'}
  tt=[];sig=None
  for a in ['rebuild','d']:
   elapsed=[]
   for j in range(6):
    u=raw(f'run/raw/{m}-q{s}_{a}_{j}.csv')
    assert len(u)==101 and u[0]['reachable']==512
    versions=[(z['z'],z['points'],z['reachable'],z['deleted']) for z in u]
    if sig is None:sig=versions
    assert sig==versions
    elapsed.append(t(u[1:],'cpu_ns')/1e9)
   tt.append(st.median(elapsed))
  print(m,s,tt,pct(*tt))
  totals=[x+y for x,y in zip(totals,tt)]
 if '--verify' in sys.argv: assert round(pct(*totals),2)=={31:87.17,53:52.71}[s]
 print('all',s,totals,pct(*totals))
