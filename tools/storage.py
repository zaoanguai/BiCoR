import csv
from pathlib import Path
with open('storage.csv','w') as f:
 writer=csv.writer(f)
 writer.writerow(['map','n','method','mem'])
 for m in ['NY','FLA']:
  for n in [32,128,512,1024]:
   for a in ['bounded','single']:
    with open(f'aux/store_{m}_{n}_{a}.csv') as s:
     rr=list(csv.DictReader(s))
    assert len(rr)==101 and len({r['bounds'] for r in rr})==1
    writer.writerow([m,n,a,int(rr[0]['bounds'])/2**20])
