from pathlib import Path
import json,csv,statistics,collections,hashlib,sys
P=Path('.');logs=P/'runs'
G={};F={}
for g in ('natural','forced'):
 F[g]={};G[g]={}
 for i in range(12):
  a=logs/f'speed114-197512143-{g}-{i}'/'cases.csv'
  R=list(csv.DictReader(a.open()));J={r['file']for r in R};assert len(J)==1;f=next(iter(J))
  full=[r for r in R if int(r['telemetry'].split()[3])==0]
  assert full and len({(r['moves'],r['score'],r['telemetry']) for r in full})==1
  F[g][f]=full[0]
  p=logs/f'speed115-197512143-{g}-{i}'
  S=list(csv.DictReader((p/'cases.csv').open()))
  assert len(S)==4 and {r['file']for r in S}==J
  Z={x['arm']:x for x in S}
  assert set(Z)=={'oldA','oldB','fastA','fastB'}
  for r in S:
   r.update(g=g,i=i,score=int(r['score']),wall=float(r['wall']),cpu=float(r['cpu']),self=float(r['self']),
       full_moves=(r['moves']==full[0]['moves']),full_visits=(r['telemetry']==full[0]['telemetry']),
       visit=int(r['telemetry'].split()[0]),short=int(r['telemetry'].split()[3]),full_score=int(full[0]['score']),
       meta_sha=hashlib.sha256((p/'meta.json').read_bytes()).hexdigest())
  G[g][f]=Z
M={};cells=[]
for g,X in G.items():
 d=M[g]={}
 for n in ('oldA','oldB','fastA','fastB'):
  a=[p[n] for p in X.values()];cells+=a
  d[n]={'games':len(a),'sum':sum(q['score']for q in a),'full_moves':sum(q['full_moves']for q in a),
    'full_visits':sum(q['full_visits']for q in a),'cutoffs':sum(q['short']for q in a),
    'cutoff_cases':[q['file']for q in a if q['short']],
    'runtime_max':max(q['wall']for q in a),'cpu':sum(q['cpu']for q in a),'wall':sum(q['wall']for q in a),
    'solver_cpu':sum(q['self']for q in a)}
 for k in ('old','fast'):
  d[k+'AA']=[dict(case=f,scores=[x[k+i]['score']for i in ('A','B')],synthetic_visits=[x[k+i]['visit'] for i in ('A','B')],
    trunc=[x[k+i]['short']for i in ('A','B')],moves_agree=x[k+'A']['moves']==x[k+'B']['moves'])
    for f,x in X.items() if x[k+'A']['telemetry']!=x[k+'B']['telemetry']or x[k+'A']['moves']!=x[k+'B']['moves']]
 diff={f:(p['fastA']['score']+p['fastB']['score']-p['oldA']['score']-p['oldB']['score'])/2 for f,p in X.items()}
 d['difference']={'raw_deltas':diff,'sum':sum(diff.values()),'max_game_removed':sum(diff.values())-max(0,max(diff.values())),
    'worst':min((v,f)for f,v in diff.items()),'best':max((v,f)for f,v in diff.items()),
    'parts':{a:sum(x['fast'+a]['score']-x['old'+a]['score'] for x in X.values())for a in ('A','B')}}
 d['restored']=[(f,k,x['old'+k]['short'],x['old'+k]['score'],x['fast'+k]['score'])for f,x in X.items()for k in ('A','B')
        if not x['old'+k]['full_moves'] and x['fast'+k]['full_moves']]
 d['new_differs_from_full']=[(f,k,x['fast'+k]['short'],x['fast'+k]['full_score'],x['fast'+k]['score'])for f,x in X.items()for k in ('A','B')if not x['fast'+k]['full_moves']]
M['total']={'rows':len(cells),'cpu':sum(r['cpu']for r in cells),'wall':sum(r['wall']for r in cells),'max':max(r['wall']for r in cells)}
Path('speed115-summary.json').write_text(json.dumps(M,indent=2)+'\n')
with open('speed115-cases.csv','w')as f:
 z=csv.DictWriter(f,fieldnames=list(cells[0]),lineterminator='\n');z.writeheader();z.writerows(cells)
print(M['total'])
for g in G:
 x=M[g]
 for a in ('oldA','oldB','fastA','fastB','oldAA','fastAA','difference','restored','new_differs_from_full'):
  print(g,a,x[a])
