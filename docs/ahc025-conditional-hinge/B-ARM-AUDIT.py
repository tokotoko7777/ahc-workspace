"""Reproduce each arm's exact aggregate and source binding for natural B."""
import csv,hashlib,pathlib,json
from pathlib import Path
from evidence import *
d=data(['naturalB','naturalB-c'])
impl={'base':('incumbent.cpp','base'),'old220':('build/ep.cpp','ep')}
rows=[]
for arm,table in d.items():
 src,b=impl.get(arm,((arm+'.cpp',arm)if arm in ['solver','short','shadow','oldwork'] else('build/wd.cpp','wd')))
 active=[x for x in table.values()if eligible(x)]
 assert len(table)==156 and len(active)==147
 r=dict(arm=arm,source=src,binary=b,source_sha256=sha(Path(src).read_bytes()),binary_sha256=sha(Path('build',b).read_bytes()),
        total_156=sum(int(x['score'])for x in table.values()),active_147=sum(int(x['score'])for x in active),
        max_wall=max(float(x['wall'])for x in table.values()),same_as_solver=sum(x['output_sha']==d['solver'][k]['output_sha']for k,x in table.items()))
 rows.append(r)
with open('checks/naturalB-arms.csv','w')as f:
 w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
assert dict((x['arm'],x['active_147'])for x in rows)['solver']==61865395
print('naturalB verified',sha(Path('results/naturalB-c.csv').read_bytes()))
