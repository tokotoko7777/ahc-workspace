from pathlib import Path
import csv,hashlib,sys,tempfile
sys.path.insert(0,str(Path('publication').resolve()))
from replay import record
root=Path(sys.argv[1]);vis=Path(sys.argv[2]);cpu=int(sys.argv[3])
table=list(csv.DictReader((root/'official/input').open()))
choices=[]
for d in range(1,5):
    rr=[r for r in table if int(r['d'])==d]
    rr.sort(key=lambda r:hashlib.sha256(('post-freeze-drift/'+r['seed']).encode()).digest())
    choices+=rr[:6]
choice=sorted(choices,key=lambda r:int(r['file']))
with open(f'run/drift/check-{cpu}.csv','w',newline='') as f,tempfile.TemporaryDirectory() as tmp:
    w=None
    for r in choice[cpu::2]:
        out=record(root/'run/system/in',r['file']+'.txt',str(Path('run/drift/old').resolve()),vis,Path(tmp))
        out.pop('diagnostics')
        z={'file':r['file'],'seed':r['seed'],'d':r['d'],**out}
        if w is None:w=csv.DictWriter(f,list(z),lineterminator='\n');w.writeheader()
        w.writerow(z);f.flush()
