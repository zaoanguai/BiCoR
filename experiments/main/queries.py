import itertools,random,subprocess,os,sys,queue,time
from affinity import cores
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
maps='NY BAY COL FLA NW NE CAL LKS'.split()
fresh=[m+'-q'+s for m in 'NW COL CAL'.split() for s in ['31','53']]
def main():
 jobs=fresh
 p=cores(min(6,int(os.environ.get('LANES', '2'))))
 assert p
 q=queue.Queue()
 for cpu in p:q.put(cpu)
 os.chdir('run')
 def run(job):
  c=q.get()
  try:
   m,s=job.split('-');n='512'
   prefix=['taskset','-c',str(c)]
   if job in fresh:
    with open('cases/'+job+'.ref','w') as f,open('logs/'+job+'.gen','w') as o:subprocess.run(prefix+['./draw',m,'512','32','100','100','32','5','17',s[1:]],stdout=f,stderr=o,check=True)
   order=['d','rebuild']
   random.Random('paired35'+job).shuffle(order)
   for r in range(6):
    for j,a in enumerate(order if r%2==0 else order[::-1]):
     path=f'raw/{job}_{a}_{r}.csv'
     with open(path,'w') as f:subprocess.run(prefix+['./joint',job,n,a,'0'],stdout=f,check=True)
     print(job,c,r,j,a,time.time(),flush=True)
  finally:q.put(c)
 with ThreadPoolExecutor(max_workers=len(p)) as ex:list(ex.map(run,sorted(jobs,key=lambda j:-Path('data/'+j.split('-')[0]+'-road-d.txt').stat().st_size)))
if __name__=='__main__':main()
