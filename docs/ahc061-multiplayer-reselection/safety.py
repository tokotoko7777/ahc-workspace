"""Separate offline diagnostic: ownership value remaining vs value built later."""
import csv,json,math,sys,statistics as st
from pathlib import Path
from heapq import heappop,heappush,heapify
from trajectory import adj,history,trace,src,tapes,branch,out
def lower_bounds(graph,o,l,value,m,owner,h):
    # Relax connectivity and initiative. Every foreign owned vertex is a source,
    # even if isolated. Unclaimed costs 1, defender-owned cells cost their level.
    dist=[0 if j!=owner and j>=0 else 10**8 for j in o]
    q=[(0,i) for i,d in enumerate(dist) if d==0];heapify(q)
    while q:
        d,u=heappop(q)
        if d!=dist[u]:continue
        for v in graph[u]:
            nd=d+(l[v] if o[v]==owner else 1)
            if nd<dist[v]:dist[v]=nd;heappush(q,(nd,v))
    release=[[] for _ in range(h+1)]
    original=0
    for i,p in enumerate(o):
        if p!=owner:continue
        original+=l[i]*value[i]
        for j in range(l[i]):
            t=dist[i]-l[i]+1+j
            assert t>=1
            if t<=h:release[t].append(-value[i])
    bounds=[original]
    waiting=[];cost=0
    for t in range(1,h+1):
        for v in release[t]:heappush(waiting,v)
        for _ in range(min(len(waiting),m-1)):cost-=heappop(waiting)
        bounds.append(original-cost)
    return bounds
def retained(path,start,h,owner,m):
    o,l,values=path[start]['cells']
    ongoing=[l[i] if p==owner else 0 for i,p in enumerate(o)]
    bounds=lower_bounds(adj,o,l,values,m,owner,h)
    result=[]
    for d,frame in enumerate(path[start:start+h+1]):
        oo,ll,_=frame['cells']
        permanent=0;endpoint=0;total=0
        for i,j in enumerate(oo):
            if j==owner:
                total+=values[i]*ll[i]
                ongoing[i]=min(ongoing[i],ll[i])
                permanent+=ongoing[i]*values[i]
                if o[i]==owner:endpoint+=min(ll[i],l[i])*values[i]
            else:ongoing[i]=0
        assert bounds[d]<=permanent<=endpoint<=total
        result.append((permanent,endpoint,total,bounds[d]))
    return result
def activity(path,start):
    gross=cost=reinforced=empty=conquest=n=0
    for before,after in zip(path[start:],path[start+1:]):
        own,level,values=before['cells']
        nxt,lvl,_=after['cells']
        for a,v in enumerate(values):
            delta=v*((lvl[a] if nxt[a]==0 else 0)-(level[a] if own[a]==0 else 0))
            if delta>0:
                n+=1;gross+=delta
                if own[a]==0:reinforced+=delta
                elif own[a]==-1:empty+=delta
                else:conquest+=delta
            else:cost-=delta
    assert gross-cost==path[-1]['us']-path[start]['us']
    assert reinforced+empty+conquest==gross
    return dict(positive=n,gross=gross,cost=cost,reinforce=reinforced,empty=empty,conquest=conquest)
def evaluate():
    rows=[]
    checked=0
    for name in sorted(trace):
        cases=trace[name]
        m=int(cases['eps']['M'])
        old=history(name,'old44',m,True)
        for arm,r in cases.items():
            i=int(r['t'])+9
            if i>=100:continue
            z={'file':name,'arm':arm,'M':m,'U':r['U'],'start':i,
               'horizon_score_diff':None,'final_score_diff':None}
            new=history(name,arm,m,True)
            z['horizon_score_diff']=new[i]['raw']-old[i]['raw']
            z['final_score_diff']=new[-1]['raw']-old[-1]['raw']
            z['final_leader_diff']=new[-1]['top']-old[-1]['top']
            z['leader_swapped']=int(new[-1]['leader']!=old[-1]['leader'])
            for label,target in (('old',old),('new',new)):
                k=99-i
                v=retained(target,i,k,0,m)
                z[label+'_held']=v[0][0]
                z[label+'_kept']=v[-1][0]
                z[label+'_endpoint']=v[-1][1]
                z[label+'_lost']=v[0][0]-v[-1][0]
                z[label+'_built']=v[-1][2]-v[-1][0]
                z[label+'_final']=v[-1][2]
                z[label+'_safe3']=v[min(3,k)][3]
                z[label+'_effective3']=v[min(3,k)][0]
                z[label+'_safe10']=v[min(10,k)][3]
                z[label+'_effective10']=v[min(10,k)][0]
                flow=activity(target,i)
                for label2,amount in flow.items():z[label+'_'+label2]=amount
                z[label+'_new_cost']=flow['gross']-z[label+'_built']
                assert z[label+'_new_cost']==flow['cost']-z[label+'_lost'] and z[label+'_new_cost']>=0
                # Also test the validity of the lower bound for the other players,
                # not only the one whose action is being optimized.
                checked+=k+1
                for p in range(1,m):
                    retained(target,i,k,p,m);checked+=k+1
            for tag in ['gross','cost','reinforce','empty','conquest','positive','new_cost','held','kept','endpoint','lost','built','final','safe3','effective3','safe10','effective10']:
                z['d_'+tag]=z['new_'+tag]-z['old_'+tag]
            assert z['d_final']==z['d_kept']+z['d_built']
            rows.append(z)
    with (out/'safety.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=rows[0].keys(),lineterminator='\n');w.writeheader();w.writerows(rows)
    summary={'checks_including_repeated_prefixes':checked}
    for arm in ('root','eps','both'):
        allrows=[r for r in rows if r['arm']==arm]
        z=[r for r in allrows if r['horizon_score_diff']>0 and r['final_score_diff']<0]
        summary[arm]=dict(n=len(z),leader_changed=sum(r['leader_swapped'] for r in z),
            mean={k:st.mean(r[k] for r in z) for k in ['d_gross','d_cost','d_reinforce','d_empty','d_conquest','d_positive','d_new_cost','d_held','d_kept','d_built','d_final','d_lost','final_leader_diff','d_endpoint']},
            fewer_gross=sum(r['d_gross']<0 for r in z),higher_new_cost=sum(r['d_new_cost']>0 for r in z),
            fewer_kept=sum(r['d_kept']<0 for r in z),fewer_built=sum(r['d_built']<0 for r in z),
            both_bad=sum(r['d_built']<0 and r['d_kept']<0 for r in z),
            worse_us_stronger_lead=sum(r['d_final']<0 and r['final_leader_diff']>0 for r in z),
            safe3_share=sum(r['new_safe3'] for r in allrows)/sum(r['new_held'] for r in allrows),
            safe10_share=sum(r['new_safe10'] for r in allrows)/sum(r['new_held'] for r in allrows))
    (out/'safety.json').write_text(json.dumps(summary,indent=2)+'\n')
    print(json.dumps(summary,indent=2))
if __name__=='__main__':evaluate()
