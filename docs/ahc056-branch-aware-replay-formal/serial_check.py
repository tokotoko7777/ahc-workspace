import argparse,csv,hashlib,json,statistics
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('formal',type=Path);p.add_argument('--summarize',action='store_true');a=p.parse_args()
root=a.formal
if not a.summarize:
 r=list(csv.DictReader((root/'generated.csv').open()));assert len(r)==2000
 long=sorted(r,key=lambda x:(int(x['X']),-int(x['file'])),reverse=True)[:12]
 keep={int(r['file'])for r in long}
 eligible=[x for x in r if int(x['file'])not in keep]
 chosen=sorted(eligible,key=lambda x:hashlib.sha256(f"ahc056-serial-frozen/{x['seed']}".encode()).digest())[:12]
 ids=sorted(keep|{int(x['file'])for x in chosen})
 (root/'runtime/serial_indices.txt').write_text(''.join(f'{i}\n'for i in ids))
 print('serial indices preselected: 12 longest X + 12 hash-chosen',len(ids))
else:
 split=list(csv.DictReader((root/'runtime/serial.csv').open()));assert len(split)==48
 used={(r['case'],r['arm']):r for f in (root/'results').glob('shard-*.csv')for r in csv.DictReader(f.open())}
 out={}
 for k in ('old','new'):
  entries=[(r,used[r['case'],k])for r in split if r['arm']==k]
  t=[float(x['wall'])for x,_ in entries]
  out[k]=dict(cases=len(entries),max_wall=max(t),median_wall=statistics.median(t),
      all_legal=sum(int(r['legal']) for r,_ in entries),within_limit=sum(int(r['within_limit'])for r,_ in entries),
      same_score=sum(x['score']==y['score']for x,y in entries),
      same_bytes=sum(x['output_sha']==y['output_sha']for x,y in entries),
      max_formal_wall_on_same_subset=max(float(y['wall'])for _,y in entries))
 (root/'runtime/serial-summary.json').write_text(json.dumps(out,indent=2)+'\n')
 print(json.dumps(out,indent=2))
