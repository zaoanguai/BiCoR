import os,sys,time,subprocess,resource,random,threading
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
def cores(k):
 def busy():
  r={}
  for line in Path('/proc/stat').read_text().splitlines():
   if line.startswith('cpu') and line[3].isdigit():
    a,*b=line.split();b=list(map(int,b[:8]));r[int(a[3:])]=sum(b)-b[3]-b[4]
  return r
 x=busy();time.sleep(1);y=busy()
 g={}
 for i in sorted(os.sched_getaffinity(0)):
  f=Path(f'/sys/devices/system/cpu/cpu{i}/topology/core_cpus_list')
  g.setdefault(f.read_text() if f.exists() else str(i),[]).append(i)
 d=lambda i:y[i]-x[i]
 return [min(v,key=d) for v in sorted(g.values(),key=lambda v:sum(map(d,v)))][:k]
