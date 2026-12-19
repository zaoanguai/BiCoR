import itertools,csv,random
# Independently check all masks, step functions and integer cost-space areas.
def check(x,y,bits):
 n=len(x);lost=[j for j in range(n) if bits>>j&1]
 runs=[]
 for j in lost:
  if not runs or j>runs[-1][1]+1:runs.append([j,j])
  else:runs[-1][1]=j
 a,b=lost[0],lost[-1]
 live=[j for j in range(n) if j not in lost]
 gaps=[(u+1,v-1) for (w,u),(v,z) in zip(runs,runs[1:])]
 sizes=[q-p+1 for p,q in gaps]
 r=len(runs);l=len(lost)
 assert 1<=r<=min(l,n-l+1)
 formula=sum((x[j+1]-x[j])*(y[j]-y[q]) for p,q in gaps for j in range(p,q))
 rank=sum(g*(g-1)//2 for g in sizes)
 assert (formula>0)==(max(sizes,default=0)>1)==(rank>0)
 if r>1:
  d=r-1;G=sum(sizes);h,t=divmod(G,d)
  assert (d-t)*h*(h-1)//2+t*h*(h+1)//2<=rank<=(G-d+1)*(G-d)//2
 if x==list(range(1,n+1)):assert rank==formula
 # finite sentinels beyond every actual secondary value. Differences vanish at both ends.
 inf=max(y)+1;right=x[-1]+1
 area=0
 for X in range(right+1):
  o=(y[a-1] if a else inf) if X<(x[b+1] if b+1<n else right) else -1
  d=min([o]+[y[i] for i in live if x[i]<=X])
  c=max([y[i-1] if i else inf for i,j in runs if X<(x[j+1] if j+1<n else right)]+[-1])
  assert c<=d
  area+=d-c
 assert area==formula
 return r,formula>0
rng=random.Random(123)
with open('tables/exhaustive.csv','w') as f:
 w=csv.writer(f);w.writerow(['spacing','front','masks','strict','maxruns'])
 for spacing in ['unit','varied']:
  for n in range(1,14):
   grid=lambda:list(itertools.accumulate([1 if spacing=='unit' else rng.randint(1,5) for _ in range(n)]))
   x=grid();y=grid()[::-1]
   rr=[check(x,y,bits) for bits in range(1,2**n)]
   assert max(i for i,b in rr)==(n+1)//2
   w.writerow((spacing,n,len(rr),sum(b for i,b in rr),max(i for i,b in rr)))
