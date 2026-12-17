#!/usr/bin/env python3
"""AHC056 distributed state reallocation. Windows share newly defined rules."""
import argparse,collections,itertools,json,random
from pathlib import Path
from tile_trace56 import parse_output,read_case,run
from state_window56 import from_trace,project

def gather(w):
    z=collections.defaultdict(list)
    shapes={}
    for t,(c,q,a,s,d) in enumerate(w):
        k=c,q
        assert shapes.setdefault(k,(a,s,d))==(a,s,d)
        z[k].append(t)
    return z,shapes

def option_list(A,B,w,n,colors):
    occur,shape=A,B
    L=len(w)
    pre={}
    for key,uses in occur.items():
        m=0
        for t in uses:
            for v in range(max(0,t-1),min(L,t+2)):m|=1<<v
        pre[key]=(m,len(uses))
    out=[]
    for i,j in itertools.combinations(range(n),2):
        MP=project(n,i,j)
        A=[]
        for c in range(colors):
            if (c,i) not in occur or (c,j) not in occur:continue
            x,q,d=shape[c,i];y,r,e=shape[c,j]
            if (x,MP[q],d)!=(y,MP[r],e):A.append((pre[c,i],pre[c,j]))
        lower=sum(min(n1,n2) for (_,n1),(_,n2) in A)
        simple=0
        for x,y in A:
            simple|=min((x,y),key=lambda z:(z[1],z[0].bit_count(),z[0]))[0]
        greedy=0;states=[]
        for x,y in sorted(A,key=lambda z:(-min(a[0].bit_count() for a in z),z[0][0],z[1][0])):
            f=min((x,y),key=lambda z:((greedy|z[0]).bit_count(),z[1],z[0]))
            greedy|=f[0]
            states.append([x[0],y[0],int(f==y)])
        # One fixed revisit for overlaps; retain equal working protocol in all cases.
        for k,s in enumerate(states):
            total=0
            for h,t in enumerate(states):
                if k!=h:total|=t[t[2]]
            x,y,jj=s; now=total|s[jj]
            other=total|s[1-jj]
            if other.bit_count()<now.bit_count():
                s[2]=1-jj;greedy=other
        assert lower<=min(simple.bit_count(),greedy.bit_count())
        out.append((lower,min(simple.bit_count(),greedy.bit_count()),i,j,simple,greedy))
    return sorted(out)

def ranges(mask):
    a=[]
    while mask:
        first=(mask&-mask).bit_length()-1
        end=first
        while mask>>end&1:end+=1
        mask&=~(((1<<(end-first))-1)<<first)
        a.append((first,end))
    return a

def problem(w,MP,segments):
    Q=max(MP)+1
    assert all(w[t][3]==w[t+1][1] for t in range(len(w)-1))
    assert all(l<r and (k==0 or segments[k-1][1]<l) for k,(l,r) in enumerate(segments))
    label=[MP[x[1]] for x in w]+[MP[w[-1][3]]]
    is_inner=[False]*len(w)
    for l,r in segments:
        for i in range(l,r):is_inner[i]=True
    rem={}
    for i,(c,q,a,s,d) in enumerate(w):
        if is_inner[i]:continue
        key=(c,label[i]);v=(a,label[i+1],d)
        if rem.setdefault(key,v)!=v:return 'outside',None
    desc=[]
    for l,r in segments:
        viable=[0]*(r-l+1);viable[-1]=1<<label[r]
        for i in range(r-1,l-1,-1):
            c,q,a,s,d=w[i]
            z=viable[i-l+1];f=0
            for u in range(Q):
                t=rem.get((c,u))
                if (t is None and z) or (t is not None and t[0]==a and t[2]==d and (z>>t[1]&1)):
                    f|=1<<u
            viable[i-l]=f
        if not (viable[0]>>label[l]&1):return 'relaxed-impossible',None
        desc.append((l,r,viable))
    desc.sort(key=lambda x:(sum(m.bit_count() for m in x[2]),x[1]-x[0],x[0]))
    return 'ready',(label,rem,desc)

def common_solution(w,MP,data,limit,only=None):
    Q=max(MP)+1
    label,rem,desc=data
    if only is not None:desc=[desc[only]]
    ans=label.copy()
    cnt=[0]*Q
    for (c,q),(a,s,d) in rem.items():cnt[q]+=1;cnt[s]+=1
    for l,r,v in desc:cnt[label[l]]+=1;cnt[label[r]]+=1
    extra={}
    memo=set()
    nodes=0;limited=False
    def go(j,k,cur):
        nonlocal nodes,limited
        if nodes>=limit:limited=True;return False
        nodes+=1
        if j==len(desc):return True
        lo,hi,viable=desc[j]
        if lo+k==hi:
            if cur!=label[hi]:return False
            return go(j+1,0,label[desc[j+1][0]] if j+1<len(desc) else 0)
        c,q,a,s,d=w[lo+k]
        tag=(c,cur)
        ext=rem.get(tag,extra.get(tag))
        opts=viable[k+1]
        if ext is not None:
            z,t,y=ext
            if z!=a or y!=d or not(opts>>t&1):return False
            ans[lo+k]=cur
            return go(j,k+1,t)
        key=(j,k,cur,tuple(sorted(extra.items())))
        if key in memo:return False
        O=sorted((s for s in range(Q) if opts>>s&1),key=lambda z:(z!=MP[w[lo+k][3]],z!=cur,cnt[z]==0,z))
        fresh=False
        for s in O:
            if cnt[s]==0 and s!=cur:
                if fresh:continue
                fresh=True
            extra[tag]=(a,s,d);cnt[s]+=1;cnt[cur]+=1
            ans[lo+k]=cur
            if go(j,k+1,s):return True
            del extra[tag];cnt[s]-=1;cnt[cur]-=1
            if limited:return False
        memo.add(key)
        return False
    yes=go(0,0,label[desc[0][0]] if desc else 0)
    if not yes:return ('cap' if limited else 'impossible'),None,nodes
    T=dict(rem,**{})
    for lo,hi,_ in desc:
        assert ans[lo]==label[lo] and ans[hi]==label[hi]
        for k in range(lo,hi):
            c,q,a,s,d=w[k]
            assert T.setdefault((c,ans[k]),(a,ans[k+1],d))==(a,ans[k+1],d)
    return 'success',(ans,T),nodes

def brute(w,MP,segments):
    p=[MP[z[1]] for z in w]+[MP[w[-1][3]]]
    S=[t for l,r in segments for t in range(l+1,r)]
    for a in itertools.product(range(max(MP)+1),repeat=len(S)):
        for t,x in zip(S,a):p[t]=x
        K={}
        for t,(c,q,x,z,d) in enumerate(w):
            v=x,p[t+1],d
            if K.setdefault((c,p[t]),v)!=v:break
        else:return True
    return False

def units():
    rng=random.Random(56097211)
    checked=0;successes=0;blocked=0;example=None
    for k in range(1500):
        C=rng.randrange(2,4);Q=rng.randrange(3,5)
        D=[[(rng.randrange(C),rng.randrange(Q),rng.randrange(4)) for q in range(Q)] for c in range(C)]
        w=[];q=0
        for i in range(rng.randrange(7,18)):
            c=rng.randrange(C);a,s,d=D[c][q];w.append((c,q,a,s,d));q=s
        o,b=gather(w)
        opts=option_list(o,b,w,Q,C)
        for lb,x,i,j,m,g in opts:
            if not lb:continue
            for z in sorted({m,g}):
                ss=ranges(z)
                if len(ss)<2 or sum(r-l-1 for l,r in ss)>9:continue
                MP=project(Q,i,j)
                state,U=problem(w,MP,ss)
                want=brute(w,MP,ss)
                checked+=1
                if U is None:
                    assert want is False
                    continue
                status,V,nn=common_solution(w,MP,U,300_000)
                assert status!='cap'
                assert (status=='success')==want
                successes+=want
                if want or example is not None:continue
                independent=True
                for k1 in range(len(U[2])):
                    if common_solution(w,MP,U,300_000,k1)[0]!='success':
                        independent=False;break
                if independent:
                    blocked+=1
                    example=dict(C=C,Q=Q,trace=w,merge=[i,j],windows=ss,
                                 outside_keys=len(U[1]),nodes=nn,
                                 per_window_states=[common_solution(w,MP,U,300_000,k1)[1][0]
                                                    for k1 in range(len(U[2]))])
    assert blocked
    return dict(checked=checked,successful=successes,multiple_locally_ok_but_joint_conflict=example)

def live(case,prog):
    trace=run(case,prog);w=from_trace(trace)
    C,Q,init,R=prog
    o,g=gather(w);O=option_list(o,g,w,Q,C)
    counts=collections.Counter();nn=0;feat=[]
    for low,eff,i,j,m,g in O[:8]:
        for z in sorted({m,g}):
            ss=ranges(z)
            if not ss or len(ss)<2 or z.bit_count()>96 or max(r-l for l,r in ss)>16:
                counts['outside_fixed_scope']+=1;continue
            MP=project(Q,i,j)
            k,V=problem(w,MP,ss)
            if V is None:counts[k]+=1;continue
            stat,rs,nodes=common_solution(w,MP,V,30000)
            counts[stat]+=1;nn+=nodes
            if rs:
                lab,rr=rs
                assert len(rr)<=len(trace)
                test=run(case,(C,Q-1,init,rr))
                assert [(p,r,c,a,d) for p,r,c,q,a,s,d in test]==[(p,r,c,a,d) for p,r,c,q,a,s,d in trace]
                feat.append(dict(pair=[i,j],real_windows=ss,R=len(rr),steps=len(test),labels=lab))
    return dict(C=C,Q=Q,steps=len(trace),pairs=len(O),min_events_low=O[0][0],min_expanded=min(x[1] for x in O),
       pair_bounds={B:sum(x[0]<=B for x in O) for B in [4,8,16,32,64,96]},
       tested=dict(counts),nodes=nn,solutions=feat)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('datasets',type=Path)
    a=p.parse_args()
    print(json.dumps(dict(synthetic=units()),separators=(',',':')),flush=True)
    for f in sorted((a.datasets/'corridor/in').glob('*.txt')):
        case=read_case(f)
        prog=parse_output((a.datasets/'corridor-fixed'/f'{f.stem}.base.out').read_text(),case[0])
        print(json.dumps(dict(case=f.stem,**live(case,prog)),separators=(',',':')),flush=True)
if __name__=='__main__':main()
