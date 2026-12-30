"""Use verified supporting observations and the ten-map replay for the V41 layout."""
from pathlib import Path
import csv,shutil,subprocess,sys
repo,work=map(Path,sys.argv[1:])
rows=work/'rows'
fig=rows/'figures'
support=repo/'results/support/rows'
for k in ['ablationrows','microrows','runrows','stressrows']:
 shutil.copyfile(support/(k+'.tex'),rows/(k+'.tex'))
solver=(support/'solverrows.tex').read_text().splitlines(keepends=True)
s=''.join(line for line in solver if not line.startswith('Recompute &'))
for label,cite in [('BOS-A* L2',r'~\cite{deeper}'),('MP+',r'~\cite{mopbd}'),('Pairwise repair',r'~[\S\ref{sec:pairwise}]')]:
 s=s.replace(label+' &',label+cite+' &')
(rows/'solverrows.tex').write_text(s)
with open(repo/'results/main/tables/multi_summary.csv') as f:
 multi={(r['panel'],r['method']):r for r in csv.DictReader(f)}
with open(rows/'historyrows.tex','w') as f:
 for case,label in [('rand','Random'),('frag','Targeted')]:
  d,p=[multi[case,k] for k in ('d','bounded')]
  x,y=float(d['update']),float(p['update'])
  print(f"{label} & {float(d['retry']):.0f} / {float(p['retry']):.0f} & {x:.3f} & {y:.3f} & {100*(1-y/x):.2f}"+r'\%\\',file=f)
 print(r'\bottomrule',file=f)
subprocess.run([sys.executable,'tables_tex.py',str(rows)],cwd=work,check=True,stdout=open('manuscript.log','w'))
subprocess.run([sys.executable,str(repo/'figures/plotdata.py'),str(rows)],cwd=fig,check=True)
expected=work/'figures-expected'
expected.mkdir(exist_ok=True)
for name in ['latency.csv','networks.tex','workload-data.tex','runs-data.tex']:
 shutil.copyfile(repo/'figures'/name,expected/name)

# The Markdown view uses the same rounded rows as the manuscript.
import re
def parse(file):
 for line in file.read_text().splitlines():
  if ' & ' not in line:continue
  line=line.rstrip('\\').replace(r'~[\S\ref{sec:pairwise}]','').replace(r'$_{\rm enh}$','enh')
  line=re.sub(r'~\\cite\{[^}]+\}', '',line)
  line=re.sub(r'\\textbf\{([^}]+)\}',r'\1',line)
  yield line.replace(r'\%','%').replace('$','').replace('---','—').replace('--','–').replace('*',r'\*').split(' & ')
def table(head,data):
 report.append('| '+' | '.join(head)+' |')
 report.append('|---|'+'---:|'*(len(head)-1))
 for line in data:
  assert len(line)==len(head),line
  report.append('| '+' | '.join(line)+' |')
 report.append('')
def section(txt):report.extend(['## '+txt,''])
report=['# BiCoR results for V41','',
 '[Experiment guide](EXPERIMENTS.md) · [Per-history measurements](results/ten/tables/histories.csv) · [Paired intervals](results/ten/tables/effects.csv) · [Routing audit](results/ten/tables/audit.csv)','',
 'Run `./reproduce.sh records` to verify these rows from the archived observations. Tables 1, 2 and 4(a) use the same 1,440 timed runs. Tables 3, 4(b) and 5 use separate experiments.','']
section('Table 1 · Initial skylines and affected updates')
net=list(parse(fig/'networks.tex'))
assert len(net)==10
table(['Map','Vertices','Arcs','Mean','Max','Hits (seed 17)','Multi (seed 17)'],[r[:7] for r in net])
for i,title in enumerate(['Update CPU (s)','Registration and update CPU (s)']):
 section('Table 1 · '+title)
 table(['Map','Grouped L2',r'BOBA\*',r'BOA\*enh','T-BDA','BDA+','Adaptive','BiCoR'],[[r[0]]+r[7+i::2] for r in net])
cpu=['Method','Init (s)','Update (s)','Total (s)','P99 (ms)','RSS (MiB)']
section('Table 2 · Ten-network comparison')
report.extend(['Adaptive denotes our bi-objective adaptation of Adaptive A*. CPU totals use independent medians for each metric. P99 and RSS are medians across maps.',''])
table(cpu,parse(rows/'mainrows.tex'))
byid={r['method']:r for r in csv.DictReader(open(work/'tables/summary.csv')) if r['group']=='all'}
table(['BiCoR savings against','Update CPU','Total CPU'],[[name]+[f"{float(byid[k][metric+'_saving_pct']):.2f}%" for metric in ['update','total']] for name,k in zip([r[0] for r in parse(rows/'mainrows.tex')][:-1],['gl','boba','enh','tbda','plus','adaptive'],strict=True)])
section('Table 3 · Pairwise comparisons on NY, BAY and COL')
table(cpu,parse(rows/'solverrows.tex'))
section('Table 4(a) · Internal recomputation control on ten maps')
table(['Method','Fresh preparations','Reverse visits (M)','Update (s)','Total (s)'],parse(rows/'controlrows.tex'))
section('Table 4(b) · Paired component removals on eight maps')
report.extend(['The denominator is full BiCoR in this eight-map campaign. Positive changes indicate higher CPU after removal.',''])
table(['Component removed','Scans (M)','Preparations','Update (s)','Change (%)','Paired 95% interval (%)'],parse(rows/'ablationrows.tex'))
section('Table 5(a) · Matched repairs with separated failures')
table(['Workload','Calls','BiCoR (ms)','BiCoR-P (ms)','Saved'],parse(rows/'microrows.tex'))
section('Table 5(b) · Full updates over 12 histories per workload')
table(['Workload','Fallbacks (BiCoR / BiCoR-P)','BiCoR (s)','BiCoR-P (s)','Saved'],parse(rows/'historyrows.tex'))
(work/'RESULTS.md').write_text('\n'.join(report))
