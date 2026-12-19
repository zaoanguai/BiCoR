from auxrun import *
cpus=ast.literal_eval(Path('logs/other').read_text())
jobs=[('NW-check',512)]+[(m+'-check',512) for m in maps if m!='NW']+[(a,32) for a in road]
q=queue.Queue()
for j in jobs:q.put(j)
os.chdir('aux')
def lane(cpu):
 while True:
  try:name,n=q.get_nowait()
  except queue.Empty:return
  cmd=['taskset','-c',str(cpu),'../probe',name,str(n),'d','1']
  with open('free/'+name+'.out','w') as out,open('logs/free_'+name,'w') as log:
   print(*cmd,file=log,flush=True);subprocess.run(cmd,stdout=out,stderr=log,check=True)
  print(name,cpu,time.time(),flush=True)
with ThreadPoolExecutor(len(cpus)) as pool:list(pool.map(lane,cpus))
print('done')
