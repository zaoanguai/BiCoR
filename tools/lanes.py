import os,sys
from pathlib import Path
sys.path.insert(0,os.environ['base']+'/experiments/main')
from affinity import cores
p=cores(int(os.environ.get('LANES','32')))
assert p
b=max(1,min(5,len(p)//6))
a=max(1,len(p)-b)
Path('main/logs/primary').write_text(str(p[:a]))
Path('main/logs/other').write_text(str(p[a:] or p))
Path('geometry/logs/cpus').write_text(str(p[a:] or p))
Path('main/logs/all').write_text(str(p))
print(p)
