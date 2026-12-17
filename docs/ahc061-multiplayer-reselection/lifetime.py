"""How quickly the levels accumulated after the ten-ply cut were removed.
Includes repeated repairs as separate gains. No solver invokes this program."""
import sys,math,csv,json
from collections import Counter,defaultdict
from trajectory import adj,history,trace,out
def challenge(frame,tile):
    own,lv,val=frame['cells']
    positions=frame['pieces']
    # On the turn immediately following a successful move, the piece itself
    # protects its cell. Measure only whether the cell borders that AI's
    # connected component, ignoring this temporary occupancy.
    count=0
    for p in range(1,len(positions)):
        q=[positions[p]];seen=set(q)
        for v in q:
            for u in adj[v]:
                if u not in seen and own[u]==p:q.append(u);seen.add(u)
        count+=any(v in seen for v in adj[tile])
    return count
def lifetime(path,start):
    owner,level,V=path[start]['cells']
    stacks=[[None]*(lv if p==0 else 0) for p,lv in zip(owner,level)]
    oldcost=0;gains=[]
    previous=set()
    for t in range(start+1,100):
        old,old_lv,_=path[t-1]['cells']
        new,new_lv,_=path[t]['cells']
        for a in range(100):
            old_value=old_lv[a] if old[a]==0 else 0
            new_value=new_lv[a] if new[a]==0 else 0
            diff=new_value-old_value
            if not diff:continue
            assert abs(diff)==1
            if diff>0:
                kind='repair' if old[a]==0 else 'settle' if old[a]<0 else 'capture'
                status=challenge(path[t],a)
                event=dict(t=t,v=V[a],x=a,kind=kind,challengers=status,removed=0,age=None,revisited=a in previous)
                previous.add(a);gains.append(event);stacks[a].append(event)
            else:
                event=stacks[a].pop()
                if event is None:oldcost+=V[a]
                else:
                    event['removed']=1;event['age']=t-event['t']
                    assert event['age']>=2
            assert len(stacks[a])==new_value
    gross=sum(e['v'] for e in gains)
    cost=sum(e['v'] for e in gains if e['removed'])
    assert path[start]['us']+gross-cost-oldcost==path[-1]['us']
    return gains,oldcost
cases=defaultdict(dict)
for r in csv.DictReader((out/'safety.csv').open()):cases[r['file']][r['arm']]=r
per=[];summ=defaultdict(Counter)
fixed_start=bool(int(__import__('os').environ.get('AHC061_FIXED_CUT','0')))
for name,arms in cases.items():
    m=int(arms['eps']['M'])
    old=history(name,'old44',m,True)
    for arm,v in arms.items():
        if not fixed_start and (int(v['horizon_score_diff'])<=0 or int(v['final_score_diff'])>=0):continue
        if fixed_start and arm!='eps':continue
        new=history(name,arm,m,True)
        for label,path in [('old',old),('new',new)]:
            events,cost0=lifetime(path,9 if fixed_start else int(v['start']))
            assert fixed_start or cost0==int(v[label+'_lost'])
            assert fixed_start or sum(e['v'] for e in events if e['removed'])==int(v[label+'_new_cost'])
            stats=Counter()
            for e in events:
                v0=e['v'];kind=e['kind'];group='front' if e['challengers'] else 'inside'
                stats['gross']+=v0;stats['gains']+=1;stats[group+'_gross']+=v0
                if e['removed']:
                    stats['lost']+=v0;stats[kind+'_lost']+=v0;stats[group+'_lost']+=v0
                    stats['repeat_lost']+=v0*e['revisited']
                    if e['age']<=4: stats['soon4']+=v0
                    if e['age']<=10: stats['soon10']+=v0
                    if e['age']==2: stats['soon2']+=v0
                if e['t']<=89:
                    stats[group+'_eligible10']+=v0
                    if e['removed'] and e['age']<=10:stats[group+'_out10']+=v0
            summ[arm+'_'+label].update(stats)
            per.append({'file':name,'arm':arm,'label':label,**stats})
fields=['file','arm','label']+sorted(set.union(*(set(t) for t in summ.values())))
suffix='fixed' if fixed_start else ''
with (out/f'lifetime{suffix}.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n',restval=0)
    w.writeheader();w.writerows(per)
(out/f'lifetime{suffix}.json').write_text(json.dumps(summ,indent=2)+'\n')
for arm in (['eps'] if fixed_start else ['eps','root','both']):
    a=summ[arm+'_new'];b=summ[arm+'_old']
    print(arm,{k:a[k]-b[k] for k in sorted(set(a)|set(b))})
    print('conditional loss rates',[(group,a[group+'_out10']/a[group+'_eligible10'],b[group+'_out10']/b[group+'_eligible10']) for group in ('front','inside')])
