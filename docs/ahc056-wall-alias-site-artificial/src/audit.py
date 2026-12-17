"""Independent physical and live-colour replay of every completed artificial arm."""
import collections,itertools,json,sys
from pathlib import Path
from regression_ref import two as replay_tiny

N=3
V=tuple(divmod(i,N) for i in range(9))
D=((-1,0),(1,0),(0,-1),(0,1),(0,0))

def coord(x):return (x//N,x%N)
def id(p):return p[0]*N+p[1]
def make(f):
    edge={frozenset(e) for e in f["edges"]}
    R=[[True]*(N-1) for _ in range(N)]
    B=[[True]*N for _ in range(N-1)]
    for u,v in f["edges"]:
        r,c=coord(u);rr,cc=coord(v)
        if r==rr:
            assert abs(c-cc)==1;R[r][min(c,cc)]=False
        else:
            assert c==cc and abs(r-rr)==1; B[min(r,rr)][c]=False
    return edge,R,B

def new_by_wall(p,d,R,B):
    x,y=coord(p)
    if d==0 and x>0 and not B[x-1][y]:return p-N
    if d==1 and x+1<N and not B[x][y]:return p+N
    if d==2 and y>0 and not R[x][y-1]:return p-1
    if d==3 and y+1<N and not R[x][y]:return p+1
    return p

def printed_path(ds,f,ctx):
    _,R,B=ctx
    p=[f["goals"][0]]
    for d in ds:
        q=new_by_wall(p[-1],d,R,B)
        assert p[-1]!=q
        p.append(q)
    return p

def all_targets(path,go):
    at=1; hit=[0]
    for i,v in enumerate(path[1:],1):
        if at>=len(go):raise AssertionError("post-final steps not allowed")
        if go[at]==v:at+=1;hit.append(i)
    assert at==len(go)
    return [b-a for a,b in zip(hit,hit[1:])],hit

def lex_path(u,v,ctx):
    e,_,_=ctx
    q=collections.deque([v]);d={v:0}
    while q:
        fid=q.popleft()
        for n in range(9):
            if frozenset((fid,n)) in e and n not in d:
                d[n]=d[fid]+1;q.append(n)
    out=[]
    pos=u
    while pos!=v:
        r,c=coord(pos)
        for k,(a,b) in enumerate(D[:4]):
            x=r+a,c+b
            if x in V and frozenset((pos,id(x))) in e and d[id(x)]==d[pos]-1:
                out.append(k);pos=id(x);break
        else:raise AssertionError("unreachable synthetic point")
    return out

def replay(f,ctx,path,z):
    C,Q,col,rules=z
    assert C>0 and Q>0 and len(col)==9 and all(0<=c<C for c in col)
    positions,paired=[],[]
    e,R,B=ctx
    q=0; p=f["goals"][0]; g=1
    paints=list(col); rule={}
    for c,s,a,b,d in rules:
        assert 0<=c<C and 0<=a<C and 0<=s<Q and 0<=b<Q and 0<=d<5 and (c,s) not in rule
        rule[c,s]=a,b,d
    assert len(rules)<=f["T"]
    for _ in range(f["T"]):
        if g==len(f["goals"]):break
        c=paints[p];a,s,d=rule[c,q]
        r,j=coord(p);dr,dc=D[d]
        want=(r+dr,j+dc)
        dest=new_by_wall(p,d,R,B)
        alt=id(want) if want in V and frozenset((p,id(want))) in e else p
        assert dest==alt
        paired.append((p,c,q,a,s,d,dest))
        paints[p]=a;q=s
        positions.append(p);p=dest
        if dest==f["goals"][g]:g+=1
    assert g==len(f["goals"])
    assert positions+[p]==path
    for i,(u,c,q,a,s,d,v) in enumerate(paired):
        if i+1<len(paired):assert s==paired[i+1][2]
        nn=next((j for j in range(i+1,len(paired)) if paired[j][0]==u),None)
        if nn is not None:assert a==paired[nn][1]
    return paired

def declared_slots(f,ctx,trace,Q):
    _,R,B=ctx
    keys=collections.defaultdict(list)
    for i,(p,c,q,a,s,d,u) in enumerate(trace):
        assert p!=u
        keys[(c,q,d)].append(i)
    seen=set(); raw=[]
    for i,(p,c,q,a,s,d,u) in enumerate(trace):
        usable=[(k,occ) for k,occ in keys.items() if new_by_wall(p,k[2],R,B)==p]
        if usable:
            seen.update((k[0], k[1]) for k,_ in usable)
            desc,group=min(usable,key=lambda kv:(-len(kv[1]),kv[0][2],kv[1][0]))
            j0=group[0]
            live=any(r[0]==p for r in trace[i+1:])
            raw.append((i,j0,desc[2],len(usable),len(group),Q*desc[0]+desc[1],p,int(live)))
    selected=[];seats=set()
    for w in sorted(raw,key=lambda x:(-x[3],-x[-1],x[0])):
        if w[6] not in seats:
            seats.add(w[6]);selected.append(w)
        if len(selected)==6:break
    return len(raw),len(seen),selected

def inject(path,indices):
    res=[]
    for i,p in enumerate(path):
        res.extend([p]*(1+indices.count(i)))
    return res

def cost(p):return p[0]+p[1]

def audit(catalogue,body,tiny_file,dest):
    f0=json.loads(Path(catalogue).read_text())
    comp=[]
    wins=[]
    checked=0
    slots=collections.Counter()
    work=collections.Counter()
    hist=collections.Counter()
    with open(body) as file:
      for f,line in itertools.zip_longest(f0,file):
        assert f is not None and line is not None
        r=json.loads(line)
        assert f["name"]==r["name"]
        ctx=make(f)
        b0=sum((lex_path(u,v,ctx) for u,v in zip(f["goals"],f["goals"][1:])),[])
        assert f["classic"]==b0 and len(b0)==f["X"]
        orig=printed_path(f["classic"],f,ctx)
        legs,_=all_targets(orig,f["goals"])
        assert legs==f["leg_lengths"]
        baseline=replay(f,ctx,orig,r["old"])
        checked+=1
        xn,yn,mine=declared_slots(f,ctx,baseline,r["old"][1])
        assert xn==r["hit_i"] and yn==r["keys_with_hit"]
        assert mine==[tuple(a["item"])for a in r["slots"]]
        assert len(mine)<=6 and len({x[6]for x in mine})==len(mine)
        old=cost(r["old"])
        top=min(6,old-1)
        assert r["top"]==top
        trial={k:old for k in "DSR"}
        alive={k:0 for k in "DSR"}
        bounds={k:[] for k in "DSR"}
        per={}
        slots["requested"]+=len(mine)
        slots["unavailable_from_six"]+=6-len(mine)
        for k,so in enumerate(r["slots"]):
            for which in "DSR":
                y=so[which]; ob=y["program"]
                assert y["nodes"]<=50000 and y["through"]<=max(1,top)
                work[which+"_nodes"]+=y["nodes"];work[which+"_checks"]+=y["checked"]
                work[which+"_old_reuse_checks"]+=y["hits"];work[which+"_n_full"]+=y["full"]
                if which=="D":
                    vi=inject(orig,[mine[k][0]])
                    i,j,d,*rest=mine[k]
                    jj=j+(j>=i)
                    assert so["mapped"]==[i,jj] and so["shadow_alias_nodes"]==y["nodes"]
                elif which=="S":
                    ex=[mine[k][0]]
                    if f["slack"]==2 and k%2:ex.append(mine[(k+1)%len(mine)][0])
                    assert ex==so["S_pauses"]
                    vi=inject(orig,ex)
                else:
                    alt=k<len(f["alt"])
                    assert so["R_new"]==int(alt)
                    slots["R_new_distinct"]+=int(alt)
                    slots["R_fallback_same_route"]+=not alt
                    vi=printed_path(f["alt"][k],f,ctx) if alt else orig
                    rr,when=all_targets(vi,f["goals"])
                    assert (sum(rr)-f["X"])in (0,2) and sum(rr)<=f["T"]
                    assert sum(x!=y for x,y in zip(rr,legs))<=1
                    oldparts=[orig[x:y+1] for x,y in zip(itertools.accumulate([0]+legs[:-1]),
                                                         itertools.accumulate(legs))]
                    realparts=[vi[x:y+1]for x,y in zip(when,when[1:])]
                    assert sum(x!=y for x,y in zip(realparts,oldparts))<=1
                assert y["path"]==vi and len(vi)-1<=f["T"]
                if ob is not None:
                    live=replay(f,ctx,vi,ob)
                    v=cost(ob)
                    assert v<old and v<=top and y["through"]==v-1 and y["full"]
                    checked+=1
                    trial[which]=min(trial[which],v)
                    alive[which]+=1
                    bounds[which].append(v-1)
                    if which=="D":
                        a,b=live[i],live[jj]
                        assert a[0]==a[-1] and b[0]!=b[-1] and a[1:6]==b[1:6] and a[-2]==mine[k][2]
                        assert any(t[0]!=t[-1] and t[1:3]==a[1:3] for t in live)
                        per[k]={"source_and_wait":so["mapped"],"dir":d,"rule":a[1:6],"trace":live}
                    if which=="S":
                        assert all((t[0]==t[-1])==(t[-2]==4) for t in live)
                    if which=="R":
                        assert all(t[0]!=t[-1] for t in live)
                else:
                    bounds[which].append(y["through"])
                    if y["full"]:assert y["through"]==max(1,top)
        shadow=old
        x=trial["D"]
        win0=x<min(trial["S"],trial["R"],shadow)
        unsure=win0 and any(y<x for k in "SR" for y in bounds[k])
        win=win0 and not unsure
        verdict="strict" if win else "unproven" if unsure else "no_strict"
        hist[verdict]+=1
        mx={"name":f["name"],"shape":f["shape"],"slack":f["slack"],"X":f["X"],
            "old":old,"best":trial,"shadow":shadow,"verdict":verdict,"solved":alive,"nodes_unfinished":{
                a:sum(not k[a]["full"] for k in r["slots"])for a in "DSR"},"slots":len(mine)}
        comp.append(mx)
        if win:wins.append({"meta":mx,"model":f,"source":r,"alias":per})
    guard=json.loads(Path(tiny_file).read_text())
    main=guard["arms"]["wall"]
    gg,tt=replay_tiny(guard,main)
    assert gg==len(guard["targets"])
    bad=dict(guard);bad["edges"]=[*guard["edges"],guard["negatives"]["open_edge"]]
    g2,b= replay_tiny(bad,main)
    assert g2<gg and b[6][0:4]==["B",0,0,"R"] and b[6][-2]=="z"
    # Both shares refer to actual departures on this replay. Deliberately
    # corrupt only one declared NEXT read: directions still agree.
    sameD=[i for i,x in enumerate(tt) if x[1:4]==[0,1,"D"]]
    l,r=sameD[0],sameD[1]
    assert tt[l][0]=="A" and tt[r][0]=="B"
    nxt=[next(i for i in range(j+1,len(tt)) if tt[i][0]==tt[j][0]) for j in (l,r)]
    assert [tt[i][1] for i in nxt]==[0,0]
    inconsistent=[1,0]
    assert tt[l][3]==tt[r][3]=="D" and len(set(inconsistent))>1
    # Requiring the real R key to ALSO wait at S collapses its legal set.
    pairs={frozenset(e)for e in guard["edges"]}
    assert frozenset(("S","A")) in pairs and frozenset(("B","z")) not in pairs
    forced_R_at_B={"R"}
    allowed_stationary_at_S={d for d,(dr,dc) in zip("UDLRS",D)
      if not any(tuple(guard["cells"][x])==(guard["cells"]["S"][0]+dr,guard["cells"]["S"][1]+dc)
                 and frozenset(("S",x)) in pairs for x in guard["cells"])}
    assert not (forced_R_at_B & allowed_stationary_at_S)
    negative={"open_B":b,"goals_open_B":g2,"stay_requirement_at_open_S_rejected":True,
       "allowed_stationary_S":sorted(allowed_stationary_at_S),"direction_still_D_for_next_read_guard":True,
       "declared_next_read_conflict":{"source_events":[l,r],"next_read_events":nxt,"colour_demands":inconsistent}}

    def summary(a):
        if not a:return {}
        # S/R keep the valid old if none of their proposals beats it, as does D.
        diff=[o["best"]["D"]-min(o["old"],o["best"]["R"],o["best"]["S"]) for o in a]
        return {"n":len(a),"slots":sum(x["slots"] for x in a),"without_slots":sum(x["slots"]==0 for x in a),
                "accept_candidate":dict(collections.Counter(x["verdict"]for x in a)),
                "sum":{k:sum(x["best"][k] for x in a) for k in "DSR"},
                "old":sum(x["old"] for x in a),
                "D_vs_old_control_union":{"delta":sum(diff),"worst":max(diff),"best":min(diff),
                                           "exclude_one_max_gain":sum(diff)-min(0,min(diff))}}
    groups=collections.Counter(x["shape"]for x in comp)
    wins_shape=sorted({x["meta"]["shape"]for x in wins})
    result={"summary":summary(comp),"comparison_by_shape":{n:summary([x for x in comp if x["shape"]==n]) for n in groups},
            "comparison_by_slack":{k:summary([x for x in comp if x["slack"]==k])for k in (1,2)},
            "strong_strict_shapes":wins_shape,"gate_artificial":len(wins_shape)>=2,"independent_replays":checked,
            "same_slots_and_counters":dict(slots),"fixed_work":dict(work),
            "negative_guard":negative}
    d=Path(dest);d.mkdir()
    for k,v in (("summary",result),("cases",comp),("witnesses",wins)):
        (d/(k+".json")).write_text(json.dumps(v,indent=2,sort_keys=True)+"\n")
    print(json.dumps({k:v for k,v in result.items()if k!="negative_guard"},sort_keys=True))
if __name__=="__main__":
    assert len(sys.argv)==5
    audit(*sys.argv[1:])
