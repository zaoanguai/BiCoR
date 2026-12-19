from design import *
def inspect(cpu,t):
 name,n=t
 path=Path(f'audit/{name}.csv')
 if path.exists():return
 with open(str(path)+'.part','w') as f:subprocess.run(['taskset','-c',str(cpu),'./inspect',name,str(n)],stdout=f,check=True)
 os.replace(str(path)+'.part',path)
 with loglock:print(name,cpu,time.time(),flush=True)
if __name__=='__main__':par(inspect,[(name,16) for name,*_ in dataset()],CPUS)
