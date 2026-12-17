#!/usr/bin/env python3
"""Separate exploratory diagnostic: how hard is it for a freshly earned layer to survive?
Only previously scored development tapes are accepted. No deployment or holdout I/O.
"""
import csv,math,statistics,json,sys
from collections import defaultdict
from pathlib import Path
from board_history import adj,history

def summarize(frame,u):
    owner,level,V=frame['cells']
    pos=frame['pieces'];m=len(pos)
    # Analyse one legal candidate at a time as if its owner's pawn had moved.
    # Other occupied foreign targets remain blocked for this static proxy.
    # 'top' compares ONLY within the same greedy attack category. It does
    # not assert the cell will be selected over other categories.
    header=[0]*100; reachable=[0]*100
    occupied=set(pos)
    spare=[0]*m;neutral=[0]*m;expand=[0]*m;attack=[0]*m
    for p,t in enumerate(pos):
        q=[t];comp={t};boundary=set()
        for i in q:
            for v in adj[i]:
                if owner[v]!=p:boundary.add(v)
                elif v not in comp:q.append(v);comp.add(v)
        spare[p]=sum(V[i] for i in comp if level[i]<u)
        empty=[V[i] for i in boundary if owner[i]<0]
        neutral[p]=sum(empty)
        expand[p]=max(empty,default=0)
        choices=[i for i in boundary if owner[i]>=0]
        high=[0,0]
        attack[p]=max((V[i] for i in choices if level[i]==1 and i not in occupied),default=0)
        for i in choices:
            if i not in occupied:
                high[level[i]>1]=max(high[level[i]>1],V[i])
        for i in choices:
            reachable[i]+=1
            header[i]+=V[i]>=high[level[i]>1]
    area=[0]*m;contact=[0]*m;sole=[0]*m;many=[0]*m
    for i,p in enumerate(owner):
        if p<0:continue
        area[p]+=V[i]*level[i]
        if reachable[i]:contact[p]+=V[i]
        if header[i]==1:sole[p]+=V[i]
        if header[i]>1:many[p]+=V[i]
        assert header[i]<=reachable[i]
    assert area[0]==frame['us'] and max(area[1:])==frame['top']
    return reachable,header,(area,contact,sole,many,spare,neutral,expand,attack)
def utility(scores):return math.log1p(scores[0]/max(scores[1:]))*1e5/math.log(2)
def example_features(raw):
    area,*values=raw
    plain=utility(area)
    def adjust(v,strength):
        return utility([p+strength*d for p,d in zip(area,v)])-plain
    # A single prospective loss discounted on each exposed cell. The
    # nonlinear max rival is re-evaluated even for these perturbations.
    return [plain]+[adjust(v,k) for v,k in zip(values,[-.45,-.45,-.45,.32,.32,1.,1.])]
def paths(d,logs,z):
    arm=z['arm'];n=z['file'];m=int(z['M']);u=int(z['U'])
    path=history(d,logs,n,arm,m,True)
    assert path[-1]['raw']==int(z['score'])
    features={};events=[]
    for i in range(9,100):
        step=path[i]
        claim,top,vals=summarize(step,u)
        features[i]=example_features(vals)
        if not 10<=i<=89:continue
        o,l,V=step['cells'];oo,ll,_=path[i-1]['cells']
        a=step['pieces'][0]
        if not(o[a]==0 and l[a]>(ll[a] if oo[a]==0 else 0)):continue
        age=next((h for h in range(1,11) if path[i+h]['cells'][0][a]!=0 or path[i+h]['cells'][1][a]<l[a]),11)
        assert age>=2
        departed=path[i+1]['pieces'][0]!=a
        if not departed:assert age>2
        events.append((V[a],claim[a],top[a],int(l[a]<u),departed,age))
    return events,features
def collect(d):
    result=[]
    for cohort,arms in [('pilot',('old44','eps')),('front',('strong','eps'))]:
        group=sorted(d.glob('runs/'+cohort+'*/cases.csv'))
        games=defaultdict(dict)
        for file in group:
            for r in csv.DictReader(file.open()):
                if r['arm'] not in arms:continue
                assert r['file'] not in games or r['arm'] not in games[r['file']]
                games[r['file']][r['arm']]=paths(d/'inputs'/cohort,file.parent,r)
        assert len(games)==(36 if cohort=='pilot' else 32)
        for game,x in sorted(games.items()):result.append((cohort,game,x[arms[0]],x[arms[1]]))
    return result
def energy(data):
    # Denominator: V, by layer, not number of affected boards.
    den=sum(v for v,*_ in data)
    removed2=sum(v for v,*_,h in data if h<=2)
    removed10=sum(v for v,*_,h in data if h<=10)
    return {'eligible':len(data),'value':den,'lost2':removed2,'lost10':removed10,
            'rate2':removed2/den if den else None,'rate10':removed10/den if den else None}
def bins(events):
    rows={}
    for cat,c in [('inside',lambda e:e[1]==0),('contact',lambda e:e[1]>0),
                  ('shielded',lambda e:e[1]>0 and not e[2]),('one',lambda e:e[2]==1),
                  ('many',lambda e:e[2]>1)]:
        part=[e for e in events if c(e)]
        for name,fn in [('all',lambda e:True),('vacated',lambda e:e[4]),('can_add',lambda e:e[3]),('full',lambda e:not e[3])]:
            rows[cat+'_'+name]=energy([e for e in part if fn(e)])
    return rows
def partitions(e,k):
    simple=int(e[1]>0)
    if k==0:return (1,)
    if k==1:return (simple,)
    if k==2:return (simple,e[3])
    if k==3:return (simple,e[3],min(2,e[1]))
    return (simple,e[3],min(2,e[1]),min(2,e[2]))
def fit(rows,h):
    # No map IDs, time, generated parameters or future positions as features.
    total=sum(e[0] for e in rows)
    overall=sum(e[0]*(e[-1]<=h) for e in rows)/total
    models=[]
    for k in range(5):
        sums=defaultdict(lambda:[40000.,40000.*overall])
        for e in rows:
            p=partitions(e,k)
            sums[p][0]+=e[0]
            sums[p][1]+=e[0]*(e[-1]<=h)
        models.append({p:b/a for p,(a,b) in sums.items()})
    def predict(e,k):
        while k>0 and partitions(e,k) not in models[k]:k-=1
        return models[k][partitions(e,k)]
    return predict
def assess(data):
    train=[x for x in data if x[0]=='pilot'];test=[x for x in data if x[0]=='front']
    report={};pergame=[]
    for h in (2,10):
        model=fit([e for x in train for side in (2,3) for e in x[side][0]],h)
        res=[]
        for _,game,*pair in test:
            rows=[e for series,_ in pair for e in series]
            total=sum(e[0] for e in rows)
            brier=[sum(e[0]*(int(e[-1]<=h)-model(e,k))**2 for e in rows)/total for k in range(5)]
            res.append([total,*brier])
            pergame.append([game,h,total,*brier])
        report[h]={'briers':[sum(v[0]*v[j+1] for v in res)/sum(v[0] for v in res) for j in range(5)],
              'vs_contact':[sum(v[5]<v[2] for v in res),sum(v[5]>v[2] for v in res)],
              'vs_higher_count':[sum(v[5]<v[4] for v in res),sum(v[5]>v[4] for v in res)]}
    return report,pergame
def main():
    import numpy as np
    d=Path(sys.argv[1]);out=d/'runs'
    data=collect(d)
    grouped={c+'_'+label:bins([e for v in data if v[0]==c for e in v[side][0]]) for c in ('pilot','front') for label,side in [('old',2),('eps',3)]}
    for role,label in [('old','old'),('new','eps')]:
        prior=json.loads((out/'lifetimefixed.json').read_text())['eps_'+role]
        now=grouped['pilot_'+label]
        for a,b in [('contact','front'),('inside','inside')]:
            assert now[a+'_all']['value']==prior[b+'_eligible10']
            assert now[a+'_all']['lost10']==prior[b+'_out10']
    risk,pergame=assess(data)
    with (out/'frontier_brier.csv').open('w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow('file future value mean contact can_add count top'.split())
        w.writerows(pergame)
    matrices={}
    cuts=[19,29,39,49,59,69,79,89]
    for cohort in ('pilot','front'):
        pair=[];model=[];y=[];term=[]
        for c,game,p,q in data:
            if c!=cohort:continue
            F=np.asarray([q[1][i] for i in cuts])-np.asarray([p[1][i] for i in cuts])
            score=[q[1][i+10][0]-p[1][i+10][0] for i in cuts]
            pair.extend([game]*len(cuts));model.extend(F);y.extend(score)
            term.extend([q[1][99][0]-p[1][99][0]]*len(cuts))
        matrices[cohort]=[np.array(x) for x in (pair,model,y,term)]
    results={}
    names=['plain','calibration','contact','greedy','reserve','full']
    for task in ['10','terminal']:
        src,fitx,fit10,fitlast=matrices['pilot']
        dst,X,t10,tlast=matrices['front']
        truth,check=(fit10,t10) if task=='10' else (fitlast,tlast)
        preds={}
        for name,n in zip(names,[0,1,2,4,6,8]):
            if n==0:
                pred=X[:,0];coef=[1.]
            else:
                # Ordinary ridge on between-trajectory differences (no intercept).
                train=fitx[:,:n];scale=np.maximum(np.std(train,axis=0),1.)
                u=train/scale
                coef=np.linalg.solve(u.T@u+12*np.eye(n),u.T@truth)/scale
                pred=X[:,:n]@coef
            preds[name]={'n_pairs':len(pred),'mae':float(np.mean(abs(pred-check))),
                          'rmse':float(np.sqrt(np.mean((pred-check)**2))),'coeff':list(coef),
                          'direction':int(np.sum((pred*check)>0)),
                          'exact_ties':int(np.sum((pred==check)&(check==0))),
                          'games_mae_better':int(np.sum(np.mean(abs(pred-check).reshape(-1,8),axis=1)<np.mean(abs(X[:,0]-check).reshape(-1,8),axis=1)))}
        results[task]=preds
    obj={'grouped':grouped,'risk':risk,'value':results}
    (out/'frontier.json').write_text(json.dumps(obj,indent=2)+'\n')
    for arm,r in grouped.items():print(arm,[(k,r[k]['eligible'],round(100*r[k]['rate10'],2)) for k in ('inside_all','shielded_all','one_all','many_all') if r[k]['eligible']])
    print(risk)
    for task,v in results.items():print(task,[(k,round(x['mae']),round(x['rmse']),x['direction']) for k,x in v.items()])
if __name__=='__main__':main()
