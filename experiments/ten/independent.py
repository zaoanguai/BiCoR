from run import *
import numpy as np
timings=np.zeros((10,3,6,len(methods),2))
for i,m in enumerate(maps):
 for j,s in enumerate(seeds):
  for k,a in enumerate(methods):
   for r in range(6):
    file=f'raw/{case(m,s)}_{a}_{r}.csv'
    t=np.loadtxt(file,skiprows=1,delimiter=',',usecols=(12,),dtype=np.int64)
    assert len(t)==101
    timings[i,j,r,k]=t[1:].sum(),t.sum()
estimates=np.median(timings,axis=2).mean(axis=1).sum(axis=0)*1e-9
rows=list(csv.DictReader(open('tables/summary.csv')))[:len(methods)]
for row,(u,t),a in zip(rows,estimates,methods,strict=True):
 assert row['method']==a and abs(float(row['update'])-u)<1e-9 and abs(float(row['total'])-t)<1e-9
print('PASS independent timing reduction',estimates)
