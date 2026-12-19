from aggregate import *
def compare(m):
 rows=read(f'fixed/{m}-check.csv')
 pair=[[r for r in rows if r['method']==x] for x in ('clip','d')]
 out=dict(map=m,calls=0,completed=0,fewer=0,equal=0,scans_saved=0,only_shared=0,only_clipped=0,neither=0)
 for i,j in zip(*pair,strict=True):
  assert all(i[k]==j[k] for k in ['z','id','runs','limit'])
  out['calls']+=1
  if i['stopped']==j['stopped']=='0':
   diff=int(i['scans'])-int(j['scans'])
   assert diff>=0
   out['completed']+=1;out['fewer']+=int(diff>0);out['equal']+=int(diff==0);out['scans_saved']+=diff
  elif i['stopped']==j['stopped']:out['neither']+=1
  else:out['only_shared' if i['stopped']=='1' else 'only_clipped']+=1
 return out
rows=[compare(m) for m in run.M]
tot=dict(map='all',**{k:total(rows,k) for k in rows[0] if k!='map'})
save('clipping',rows+[tot]);print(tot)
