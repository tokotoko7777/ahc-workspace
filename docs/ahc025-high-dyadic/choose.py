from pathlib import Path
from analyze import bench
import json,sys
A=bench('A');B=bench('B')
scores={}
for k in A:
 if k=='solver'or k not in B:continue
 entries=[g[k]for g in (A,B)]
 scores[k]=dict(absolute=sum(r['candidate']for r in entries),trim=sum(r['trim']for r in entries),
   wins=sum(r['win']for r in entries),cpu=sum(r['cpu_new']for r in entries))
print(json.dumps(scores,indent=2))
if len(sys.argv)>1:
 which=sys.argv[1];allcpu=scores[which]['cpu']
 ops={};arms=[bench(t,'controls')for t in ('A','B')]
 for name in ['cw55','cp55','cp35','cdepth']:
  rr=[x[name]for x in arms]
  ops[name]=dict(cpu_ratio=sum(z['cpu_new']for z in rr)/allcpu,absolute=sum(z['candidate']for z in rr))
 ok=[k for k,v in ops.items()if abs(1-v['cpu_ratio'])<=.15]
 chosen=min(ok,key=lambda s:ops[s]['absolute'])if ok else min(ops,key=lambda s:abs(ops[s]['cpu_ratio']-1))
 print(ops);print('chosen',which,chosen)
 Path('checks/choice.txt').write_text(which+' '+chosen+'\n')
