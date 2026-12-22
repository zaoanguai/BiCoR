"""Regenerate the evaluation table and batch latency chart from unified timing records and fixed inputs."""
from pathlib import Path
import csv,sys
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
d=Path.cwd()
fixed=root
r=root/'main'/'tables'
def rows(f):
 with open(f) as stream:return list(csv.DictReader(stream))
data={(a['map']+'-check',a['method']):a for a in rows(r/'map.csv') if a['case']=='combined'}
extra={a['map']:a for a in rows(r/'pairs.csv') if a['case']=='check'}
hits={a['map']:int(float(a['dirty'])) for a in rows(r/'map.csv') if a['case']=='check' and a['method']=='d'}
with open(d/'networks.tex','w') as out:
 for m in 'NY BAY COL FLA NW NE CAL LKS'.split():
  c=m+'-check'
  with open(root/'cases'/(c+'.ref')) as f:
   tag,n,k,v,e=f.readline().split()
   for _ in range(int(n)):next(f)
   assert int(next(f))==0
   sizes=[int(next(f).split()[1]) for _ in range(int(next(f)))]
  assert len(sizes)==512
  x=[m,int(v),int(e),sum(sizes)/512,max(sizes),hits[m],int(float(data[c,'d']['changed']))]
  a=extra[m]
  x=x[:-1]+[int(a['multi'])]
  x.extend(float(data[c,a][metric]) for metric in ('update','total') for a in ('rebuild','gl','d'))
  out.write('{} & {:,} & {:,} & {:.2f} & {} & {:,} & {} & {:.3f} & {:.3f} & {:.3f} & {:.3f} & {:.3f} & {:.3f}'.format(*x)+r'\\'+'\n')
 out.write(r'\bottomrule'+'\n')
with open(d/'latency.csv','w',newline='') as stream:
 out=csv.writer(stream)
 keys=['rank','d','rebuild']
 out.writerow(keys)
 for row in rows(r/'latency.csv'):out.writerow([row[k] for k in keys])
data={(a['map'],int(a['n']),a['method']):a for a in rows(fixed/'storage.csv')}
matched={(a['map'],a['case'],a['method']):a for a in rows(r/'map.csv') if a['case'] in ('h32','h128','h512')}
matched.update({(a['map'],a['case'],a['method']):a for a in rows(r/'map.csv') if a['case']=='h'})
def write(f,values):
 with open(d/f,'w',newline='') as stream:csv.writer(stream).writerows(values)
for m in ['NY','FLA']:
 series=[['n','rep','cpu','bcast','rebuild','private','sharedmem','privmem','sharedrss','privrss']]
 for n in (32,128,512,1024):
  def v(a,c):
   if c=='bounds_MiB':return data[m,n,a]['mem']
   rec=matched[m,'h' if n==1024 else 'h'+str(n),'d' if a=='bounded' else a]
   return rec[{'rep':'reps','delta_RSS_MiB':'rss'}.get(c,c)]
  series.append([n,min(int(v(a,'rep')) for a in ('bounded','broadcast','rebuild','single'))]+[v(a,'total') for a in ('bounded','broadcast','rebuild','single')]+[v(a,c) for c in ('bounds_MiB','delta_RSS_MiB') for a in ('bounded','single')])
 write(m+'.csv',series)
