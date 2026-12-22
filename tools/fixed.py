from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import ast,os,subprocess,sys
base=Path(os.environ['base'])
cpus=ast.literal_eval(Path('logs/fixed').read_text())
jobs=[['matched/matched',m+'-check',512,'d','fixed/'+m+'.out'] for m in 'NW NY BAY COL FLA NE CAL LKS'.split()]
jobs += [['solver',m+'-h',n,a,f'aux/store_{m}_{n}_{a}.csv'] for m in ['NY','FLA'] for n in (32,128,512,1024) for a in ['bounded','single']]
def lane(i):
 for exe,name,n,a,output in jobs[i::len(cpus)]:
  with open(output,'w') as f:subprocess.run(['taskset','-c',str(cpus[i]),base/'bin'/exe,name,str(n),a,str(int(exe=='solver'))],stdout=f,check=True)
with ThreadPoolExecutor(len(cpus)) as pool:list(pool.map(lane,range(len(cpus))))
