from pathlib import Path
import csv,json,statistics,math,hashlib,collections,sys,gzip,re
D=Path('.');runs=D/'runs'
windows={
 '98':('opening98-study',('natural','stress'),'old44',('old52','old88','greedy','shadow'),8,1),
 '99':('root99',('front','dev'),'old44',('old52','old88','shadow'),6,1),
 '100':('opening100',('natural','forced'),'old88',('old132','more88','nogeo','shadow'),6,1),
 '103':('model103',('natural','forced'),'old44',('old88','grid','transport','shadow'),6,1),
 '114':('speed114',('natural','forced'),'old',('old',),4,2),
}
for k in sys.argv[1:]:
 prefix,groups,old,compare,n,reps=windows[k]
 B={'stage':k,'total_rows':0,'cpu':0.,'wall':0.,'max_wall':0.,'groups':{},'configuration_mismatch':[],'timing_shortened':[],'metadata_hashes':{}}
 raw=[]
 for g in groups:
  R={}
  for i in range(12):
   f=runs/f'{prefix}-197512143-{g}-{i}'
   assert f.exists()
   B['metadata_hashes'][g+'/'+str(i)]=hashlib.sha256((f/'meta.json').read_bytes()).hexdigest()
   for x in csv.DictReader((f/'cases.csv').open()):
    b=int(x['rep']);key=x['file'],b
    x.update(panel=g,score=int(x['score']),wall=float(x['wall']),cpu=float(x['cpu']))
    assert x['arm']not in R.setdefault(key,{})
    R[key][x['arm']]=x;raw.append(x)
    B['total_rows']+=1;B['cpu']+=x['cpu'];B['wall']+=x['wall'];B['max_wall']=max(B['max_wall'],x['wall'])
  assert len(R)==12*reps and all(len(v)==n for v in R.values())
  v=next(iter(R.values()))
  base=old
  if 'shadow'in v:
   assert all(x['shadow']['moves']==x[base]['moves'] for x in R.values())
  C=B['groups'][g]={}
  for a in v:
   S=[q[a]for q in R.values()]
   W=sorted(q['wall']for q in S)
   b0=C[a]={'score':sum(q['score']for q in S),'cpu':sum(q['cpu']for q in S),'wall':sum(W),'max_wall':W[-1],
           'p90_wall':W[math.ceil(.9*len(W))-1],
           'work':sum(int(q['telemetry'].split()[0])for q in S),
           'changed_games':sum(q[a]['moves']!=q[old]['moves']for q in R.values()),
           'shortfall':sum(int(q['telemetry'].split()[3])for q in S)}
   b0['diag_sum']=tuple(map(sum,zip(*(map(int,q['consensus'].split()[:4] if k in ('99','103')else q['consensus'].split())for q in S if q['consensus']))))
   for r in (old,*compare):
    d=[q[a]['score']-q[r]['score']for q in R.values()];worst=min((q[a]['score']/q[r]['score']-1,q[a]['file'])for q in R.values())
    b0['versus_'+r]={'delta':sum(d),'max_removed':sum(d)-max(0,max(d)),'wtl':[sum(z>0 for z in d),sum(z==0 for z in d),sum(z<0 for z in d)],'worst':worst}
   if k=='114':
    E=[q for q in R.values() if not any(int(z['telemetry'].split()[3]) for z in q.values())]
    assert all(q[a]['telemetry']==q[old]['telemetry'] and q[a]['moves']==q[old]['moves'] for q in E)
    for q in R.values():
     if q[a]['telemetry']!=q[old]['telemetry']:
      assert int(q[a]['telemetry'].split()[3])>0 or int(q[old]['telemetry'].split()[3])>0
      B['timing_shortened'].append([g,q[a]['file'],q[a]['rep'],a,q[a]['telemetry'],q[old]['telemetry'],q[a]['moves']==q[old]['moves']])
    q1=[q[a]for q in E];q0=[q[old]for q in E]
    b0['identical_work']={'n':len(E),'solver_cpu':sum(float(q['self'])for q in q1),'older_solver_cpu':sum(float(q['self'])for q in q0),
      'solver_cpu_ratio':sum(float(q['self'])for q in q1)/sum(float(q['self'])for q in q0),
      'tester_cpu_ratio':sum(q['cpu']for q in q1)/sum(q['cpu']for q in q0),
      'wall_ratio':sum(q['wall']for q in q1)/sum(q['wall']for q in q0),
      'cpu_wins':sum(float(p['self'])<float(q['self'])for p,q in zip(q1,q0))}
 Path(f'recent{k}-summary.json').write_text(json.dumps(B,indent=2)+'\n')
 with open(f'recent{k}-cases.csv','w')as f:
  w=csv.DictWriter(f,fieldnames=list(raw[0]));w.writeheader();w.writerows(raw)
 print(k,B['total_rows'],B['wall'],B['cpu'],B['max_wall'])
