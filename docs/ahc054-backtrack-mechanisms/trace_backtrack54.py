#!/usr/bin/env python3
"""AHC054 frozen static plans: audit backwards spine crossings, not a solver."""
import argparse, base64, collections, csv, hashlib, json, subprocess, sys
from pathlib import Path

# Selection only among already reported scores, before opening any mechanism trace.
ARCHIVED=(('E','0016'),('B','0006'),('A','0041'),('B','0026'))
ARMS=('old','shadow','candidate')
TAPES=('backtrack-mechanism054-v1-a','backtrack-mechanism054-v1-b')
DIR=(((-1,0),'U'),((1,0),'D'),((0,-1),'L'),((0,1),'R'))
sha=lambda x: hashlib.sha256(x).hexdigest()
def official_fields(b):
    a=b.splitlines()
    n,y,x=map(int,a[0].split())
    assert len(a)>=n+1 and all(len(l)==n and set(l)<=set(b'.T') for l in a[1:n+1])
    return n,n//2,y*n+x,bytes(x==84 for x in b''.join(a[1:n+1]))

def read_tape(b,n,start):
    q=[a*n+d for a,d in (map(int,x.split()) for x in b.splitlines()[n+1:])]
    assert len(q)==n*n-1 and set(q)==set(range(n*n))-{start}
    return q

def tape(n,start,salt):
    return sorted((i for i in range(n*n) if i!=start),
                  key=lambda x:hashlib.sha256(f'{salt}:{n}:{x}'.encode()).digest())

def render_input(n,g,terrain,q):
    return (f'{n} {g//n} {g%n}\n'+''.join(''.join('T' if terrain[r*n+x] else '.' for x in range(n))+'\n'
                                           for r in range(n))+
            ''.join(f'{v//n} {v%n}\n' for v in q)).encode()

def plants(b,n):
    u=b.splitlines()
    assert len(u)==2 and u[1].strip()==b'-1'
    w=list(map(int,u[0].split()))
    assert w[0]>=0 and len(w)==1+2*w[0]
    p=[a*n+x for a,x in zip(w[1::2],w[2::2]) if 0<=a<n and 0<=x<n]
    assert len(set(p))==w[0] and len(p)==w[0]
    return p

def directions(n):
    t=[]
    for v in range(n*n):
        y,x=divmod(v,n)
        t.append(tuple(((y+dy)*n+x+dx,letter) for (dy,dx),letter in DIR
                       if 0<=y+dy<n and 0<=x+dx<n))
    return t

def adj_rays(n):
    t=[]
    for v in range(n*n):
        y,x=divmod(v,n)
        t.append([])
        for (dy,dx),_ in DIR:
            t[-1].append([])
            a,b=y+dy,x+dx
            while 0<=a<n and 0<=b<n:
                t[-1][-1].append(a*n+b)
                a+=dy;b+=dx
    return t

def path_and_walls(n,S,T,terrain,planted,adj):
    assert S not in planted and T not in planted and not any(terrain[i] for i in planted)
    walls=bytearray(terrain)
    for i in planted:walls[i]=1
    par=[-1]*(n*n);par[S]=S;q=[S]
    edges=0
    for v in q:
        for w,_ in adj[v]:
            if walls[w]:continue
            edges+=1
            if par[w]<0:par[w]=v;q.append(w)
    assert par[T]>=0 and len(q)==n*n-sum(walls) and edges==2*(len(q)-1)
    path=[T]
    while path[-1]!=S:path.append(par[path[-1]])
    return path[::-1],walls

def run(n,S,T,terrain,planted,priority,include_snap=False):
    z=n*n
    adj=directions(n); rays=adj_rays(n)
    spine,walls=path_and_walls(n,S,T,terrain,planted,adj)
    sidx={v:i for i,v in enumerate(spine)}
    def sign(u,v):
        if u in sidx and v in sidx:
            b=sidx[v]-sidx[u];assert abs(b)==1
            return b
        return 0
    def dist(t,wall):
        d=[-1]*z
        if wall[t]:return d
        q=[t];d[t]=0
        for x in q:
            v=d[x]+1
            for u,_ in adj[x]:
                if not wall[u] and d[u]<0:d[u]=v;q.append(u)
        return d
    def best(x,d):
        if d is None or d[x]<=0: return None
        return next((v for v,_ in adj[x] if d[v]+1==d[x] and d[v]>=0),None)
    def fmt(v):
        return None if v is None else [v//n,v%n]
    def ssig(pos,imask,wall,target,next_in_tape):
        # Compact fingerprints are diagnostic only, never used to select or merge branches.
        return sha(f'{pos}:{imask}:{wall}:{target}:{next_in_tape}'.encode())[:20]

    known=bytearray(z);inview=bytearray(z);inview[S]=1
    km=0;seen_mask=1<<S;p=S;tgt=-1;d=None;cursor=0;turn=0;draws=0
    forward=reverse=off=0;goal_reveal=-1
    event=None;eid=-1;trace=[];events=[];backs=[]
    adjacency_hits=collections.Counter();following=collections.Counter();same_turn_no_reverse_witness=collections.Counter()
    direction_events=collections.Counter()
    
    while p!=T:
        assert turn<(z+1)*(z+1)
        t0=tgt;k0=km;r0=seen_mask;cursor0=cursor;d0=d
        prior=best(p,d)
        fresh_w=[];fresh=[]
        for ray in rays[p]:
            for u in ray:
                if not inview[u]:
                    inview[u]=1;seen_mask|=1<<u;fresh.append(u)
                    if walls[u]:
                        known[u]=1;km|=1<<u;fresh_w.append(u)
                if walls[u]:break
        if t0!=-1 and fresh_w:d=dist(t0,known)
        counter_old_after=best(p,d)
        reason=None
        if inview[T]:
            if goal_reveal<0:goal_reveal=turn
            if tgt!=T:
                tgt=T;d=dist(T,known);reason='flower'
        elif tgt<0 or inview[tgt] or d[p]<0:
            if tgt<0: reason='initial'
            elif inview[tgt]: reason='redraw_seen'
            else: reason='redraw_cut'
            pool=dist(p,known)
            tgt=-1
            while cursor<len(priority):
                u=priority[cursor];cursor+=1
                if not inview[u] and pool[u]>=0:
                    tgt=u;break
            assert tgt>=0
            d=dist(tgt,known);draws+=1
        after=best(p,d)
        assert after is not None and not walls[after]
        delta=sign(p,after)
        changed=(t0==tgt and bool(fresh_w) and prior is not None and prior!=after)
        if changed:
            assert reason is None
            reason='same_target_wall'
            assert d0 is not None
            # Revert *only* this turn's newly revealed walls in the provisional graph.
            # Observation status, physical board and target are not changed.
            recover=known.copy()
            for u in fresh_w:recover[u]=0
            assert best(p,dist(tgt,recover))==prior
        if reason is not None:
            eid+=1;event=reason
            direction_events[reason]+=1
            events.append(dict(turn=turn,reason=reason,position=fmt(p),actual_step=fmt(after),
                before_observing_old_target_step=fmt(prior),
                with_new_walls_keep_old_target_step=fmt(counter_old_after),
                new_walls=len(fresh_w),new_seen=len(fresh),
                old_cursor=cursor0,new_cursor=cursor,
                before_state=ssig(p,r0,k0,t0,cursor0),after_state=ssig(p,seen_mask,km,tgt,cursor),
                turn_spine_sign=delta,
                wall_revert_is_physical=bool(prior is not None and not walls[prior]),
                old_keep_is_physical=bool(counter_old_after is not None and not walls[counter_old_after])))
        if delta<0:
            reverse+=1
            following[event]+=1
            if reason=='same_target_wall' and sign(p,prior)>=0:
                label='same_target_wall_legal_alt' if not walls[prior] else 'same_target_wall_illegal_alt'
                same_turn_no_reverse_witness[label]+=1
            elif reason in ('redraw_seen','redraw_cut') and counter_old_after is not None and sign(p,counter_old_after)>=0:
                same_turn_no_reverse_witness['keep_old_reachable_changes_direction']+=1
            if reason is not None:adjacency_hits[reason]+=1
            if include_snap:
                backs.append([turn,p,after,eid,
                    ssig(p,r0,k0,t0,cursor0),ssig(p,seen_mask,km,tgt,cursor)])
        elif delta>0: forward+=1
        else: off+=1
        trace.append((p,seen_mask,km,tgt,cursor))
        p=after;turn+=1
    assert forward-reverse==len(spine)-1
    assert turn==len(spine)-1+2*reverse+off
    return dict(turn=turn,spine=len(spine)-1,forward=forward,back=reverse,off=off,
                draws=draws,goal_reveal=goal_reveal,following=following,
                at_event=adjacency_hits,same_turn_no_reverse_witness=same_turn_no_reverse_witness,
                event_counts=direction_events,event_log=events,
                backward_steps=backs,trace=trace)

# The official tester sees the full tape. The relay sees only public input and the
# same predetermined planting line. It never receives or infers the tape.
SHIM=r"""import base64,sys
data=base64.b64decode(sys.argv[1]).splitlines()
n=int(sys.stdin.buffer.readline().split()[0])
for _ in range(n+2):
    assert sys.stdin.buffer.readline()
for ln in data:print(ln.decode('ascii'),flush=True)
"""
def verify(root,in_bytes,out_bytes,expected):
    tester=root/'official/target/release/tester'
    u=subprocess.run([tester,sys.executable,'-B','-c',SHIM,base64.b64encode(out_bytes).decode('ascii')],
                     input=in_bytes,capture_output=True,check=True,timeout=10)
    out=u.stdout.split()
    assert out==out_bytes.split(), (u.returncode,u.stderr[:150],out[:3],out[-3:])
    assert u.stderr.strip()==f'Score = {expected}'.encode(),u.stderr[-400:]
    return int(u.stderr.strip().split()[-1])

def mirror_fixture(salt):
    n=20;S=10;T=18*n+18
    terrain=bytes(v==19*n for v in range(n*n))
    q=tape(n,S,salt)
    if salt.endswith('-forced'):
        first=11*n+7  # by construction, hidden at the entrance in both legal mirrors
        q.remove(first)
        q.insert(0,first)
    points=[(0,10),(13,10),(13,18),(18,18)]
    def trace(a):
        V={a[0][0]*n+a[0][1]}
        for (y,x),(u,v) in zip(a,a[1:]):
            assert y==u or x==v
            dy=(u>y)-(u<y);dx=(v>x)-(v<x)
            while (y,x)!=(u,v):
                y+=dy;x+=dx;V.add(y*n+x)
        return V
    def plan(b):
        V=trace(points)|trace([(4,10),(4,10+7*b),(11,10+7*b),(11,10+3*b)])
        p=[v for v in range(n*n) if not terrain[v] and v not in V]
        out=(str(len(p))+' '+ ' '.join(f'{v//n} {v%n}' for v in p)+'\n-1\n').encode()
        return out
    return render_input(n,T,terrain,q),{'old':plan(-1),'candidate':plan(1)}

def trial(root,inp,outs,mode,name,check,verbose,known=None,outbase=None):
    n,S,T,base=official_fields(inp);q=read_tape(inp,n,S)
    ans={}
    for a,b in outs.items():
        z=run(n,S,T,base,plants(b,n),q,include_snap=verbose)
        z['output_sha256']=sha(b)
        if known is not None:
            f=known[a]
            assert sha(b)==f['output_sha']
            if mode=='archived_diagnostic':
                for target,key in [('turn','score'),('spine','path'),('draws','draws'),('goal_reveal','goal_reveal')]:
                    assert z[target]==int(f[key]),(a,target,z[target],f[key])
                assert z['forward']+z['back']==int(f['spine_steps'])
                # This archived own transcript was already checked with the Rust tester.
                if outbase is not None:
                    P,O=outbase[a]
                    u=subprocess.run([root/'build/replay',P,O],capture_output=True,check=True,timeout=10)
                    assert int(u.stdout.split()[0])==z['turn']
        if check: z['official_replayed']=verify(root,inp,b,z['turn'])
        ans[a]=z
    compare={}
    if 'old' in ans and 'candidate' in ans:
        s=ans['candidate']['trace']
        for a,z in ans.items():
            if a=='candidate':continue
            stop=next((i for i,(u,v) in enumerate(zip(z['trace'],s)) if u!=v),min(len(z['trace']),len(s)))
            compare[a]=dict(equal_step_observation_and_target_prefix=stop,delta_turn=ans['candidate']['turn']-z['turn'],
                            delta_spine=ans['candidate']['spine']-z['spine'],
                            delta_2back=2*(ans['candidate']['back']-z['back']),
                            delta_off=ans['candidate']['off']-z['off'])
            j=compare[a];assert j['delta_turn']==j['delta_spine']+j['delta_2back']+j['delta_off']
    for u in ans.values():
        u.pop('trace')
        if not verbose: u.pop('event_log');u.pop('backward_steps')
    return dict(case=name,mode=mode,sha_input=sha(inp),arms=ans,pair=compare)

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('root',type=Path)
    a.add_argument('--archive',action='store_true')
    a.add_argument('--artificial',action='store_true')
    a.add_argument('--synthetic',action='store_true')
    a.add_argument('--official',action='store_true')
    a.add_argument('--detail',action='store_true')
    p=a.parse_args()
    root=p.root.resolve()
    rows=[]
    if p.archive or p.artificial:
        for layer,idx in ARCHIVED:
            off=root/'results/selector-held'/layer
            src=root/'newdev'/f'selector-{layer}'/'in'/f'{idx}.txt'
            src_bytes=src.read_bytes()
            old={r['arm']:r for r in csv.DictReader((off/'compare.csv').open()) if r['idx']==idx}
            f={a:off/f'{idx}.{a}.0.out' for a in ARMS}
            outs={a:f[a].read_bytes() for a in ARMS}
            assert sha(src_bytes)==old['old']['input_sha']
            assert set(x['input_sha'] for x in old.values())=={sha(src_bytes)}
            if p.archive:
                rows.append(trial(root,src_bytes,outs,'archived_diagnostic',layer+'-'+idx,p.official,p.detail,old,{a:(src,f[a]) for a in ARMS}))
            if p.artificial:
                n,S,T,terrain=official_fields(src_bytes)
                for i,k in enumerate(TAPES):
                    q=tape(n,S,k)
                    rows.append(trial(root,render_input(n,T,terrain,q),outs,'artificial_tape',layer+'-'+idx+'-'+str(i),p.official,p.detail,old))
    if p.synthetic:
        for i,k in enumerate((*TAPES,'backtrack-mechanism054-fixture-forced')):
            b,f=mirror_fixture(k)
            rows.append(trial(root,b,f,'mirror_synthetic','mirror-'+str(i),p.official,p.detail))
    assert rows
    print(json.dumps(rows,indent=2))
if __name__=='__main__':main()
