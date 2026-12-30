import csv,statistics as st
from pathlib import Path
from run import *
def read(f):return list(csv.DictReader(open(f)))
def index(r):return r['map'],r['seed'],r['method']
curr={index(r):r for r in read('tables/histories.csv')}
prev={index(r):r for r in read('old_work.csv')+read('extra_work.csv')}
assert set(prev)==set(curr) and len(curr)==240
for k,r in curr.items():
 for c in ('dirty','groups','sweeps','reverse','scans','arcs','clean_count'):
  assert float(r[c])==float(prev[k][c]),(k,c,r[c],prev[k][c])
print('PASS: all 240 solver × map × seed combinations reproduce the archived non-timing counters.')
s=read('tables/runs.csv')
assert len(s)==1440 and len({tuple(r[i] for i in ['map','seed','method','rep']) for r in s})==1440
for a in methods:
 for m in maps:
  for seed in seeds:
   r=[t for t in s if (t['map'],t['seed'],t['method'])==(m,str(seed),a)]
   assert sum(int(t['position']) for t in r)==21
   for c in ['update','total','init','p99','rss']:
    assert st.median(float(t[c]) for t in r)==float(curr[m,str(seed),a][c])
print('PASS: per-block pinned runs, reverse order pairs and all timing medians.')
