from pathlib import Path
import argparse,csv,json
p=argparse.ArgumentParser()
p.add_argument('holdout',type=Path);p.add_argument('stress',type=Path)
p.add_argument('--outfile',type=Path);p.add_argument('--candidate',default='challenger')
a=p.parse_args()
def rows(f):
    data={}
    for row in csv.DictReader(f.open()):data.setdefault(row['file'],{})[row['arm']]=row
    return list(data.values())
sets=(rows(a.holdout),rows(a.stress));assert tuple(map(len,sets))==(36,18)
candidate=[r[a.candidate] for s in sets for r in s]
max_time=max(float(x['wall']) for x in candidate)
legal=all(x['disconnected']=='0' and int(x['score'])>0 for x in candidate)
report=dict(all_outputs_legal_and_connected=legal,candidate_max_s=max_time,arms={})
passed=legal and max_time<=5.2
for baseline in ('old','cache'):
    groups=[[int(r[baseline]['score'])-int(r[a.candidate]['score']) for r in s] for s in sets]
    ds=groups[0]+groups[1]
    orig=sum(int(r[baseline]['score']) for group in sets for r in group)
    wins=sum(x>0 for x in ds);ties=ds.count(0)
    report['arms'][baseline]=dict(absolute=[orig,orig-sum(ds)],improvement_pct=100*sum(ds)/orig,
         wtl=[wins,ties,len(ds)-wins-ties],groups=list(map(sum,groups)),
         after_largest=sum(ds)-max(0,max(ds)),maximum_delta=max(ds),minimum_delta=min(ds))
    passed &= sum(ds)*100>=orig and wins>len(ds)//2 and all(sum(g)>0 for g in groups) and sum(ds)>max(0,max(ds))
report['passed']=passed
out=json.dumps(report,indent=2)+'\n'
if a.outfile:a.outfile.write_text(out)
print(out,end='')
