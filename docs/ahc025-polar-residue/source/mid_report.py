import csv,math,statistics,gzip,json
from pathlib import Path
t=list(csv.DictReader(Path('results/d2-mid.csv').open()))
x=[r for tag in ('d2-dev-04','d2-B')for r in csv.DictReader(Path('results',tag+'.csv').open())if r['arm']=='second'and r['band']=='high']
assert len(x)==113 and len(t)==339
rows=[]
for r in t:
 ref=x[int(r['file'])]
 assert r['input_sha256']==ref['input_sha256']
 log=gzip.open(Path('out','d2-mid',r['arm'],'0-'+r['file']+'.log.gz'),'rb').read().decode()
 a=next(q for q in log.splitlines()if q.startswith('CHAIN '))
 groups,paths,strict,one,multi,mids,ends,zero=map(int,a.split()[1:])
 rows.append(dict(file=r['file'],seed=r['seed'],arm=r['arm'],input_sha256=r['input_sha256'],output_sha256=r['output_sha'],score=int(r['score']),
   ref_score=int(ref['score']),delta=int(r['score'])-int(ref['score']),matches=ref['output_sha']==r['output_sha'],Q=int(r['Q']),distinct=int(r['Q'])-int(r['repeat']),
   groups=groups,paths=paths,strict=strict,one=one,multi=multi,mids=mids,ends=ends,zero=zero))
with Path('checks/mid-diagnostic.csv').open('w')as f:
 w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
out={}
for arm in ('mid0','mid1','mid2'):
 part=[r for r in rows if r['arm']==arm]
 z={k:sum(r[k]for r in part) for k in ('Q','distinct','groups','paths','strict','multi','mids','ends','zero','score','matches','ref_score')}
 z.update(win=sum(r['delta']<0 for r in part),tie=sum(r['delta']==0 for r in part),loss=sum(r['delta']>0 for r in part),
    geo=math.exp(statistics.mean(math.log(r['score']/r['ref_score'])for r in part)),worst=max(r['delta']for r in part))
 z['query_per_commit']=(z['mids']+z['ends'])/max(1,z['strict'])
 out[arm]=z;print(arm,z)
Path('checks/mid-diagnostic.json').write_text(json.dumps(out,indent=2)+'\n')
