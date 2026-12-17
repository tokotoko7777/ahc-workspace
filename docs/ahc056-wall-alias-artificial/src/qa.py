"""Independent replay of official operation semantics on frozen artificial inputs."""
import copy
import itertools
import json
import sys
from collections import deque,Counter
from pathlib import Path

V={"U":(-1,0),"D":(1,0),"L":(0,-1),"R":(0,1),"S":(0,0)}

def bset(f):return {frozenset((a,b)) for a,b in f["edges"]}

def raw_colors(f,p):
    n=f["N"]
    assert p["C"]>=1 and p["Q"]>=1 and len(p["rules"])<=f["T"]
    if "flat_init" in p:
        tiles=[list(p["flat_init"][i*n:(i+1)*n]) for i in range(n)]
    else:
        tiles=[[0]*n for _ in range(n)]
        for a,c in p["init"].items():
            x,y=f["cells"][a];tiles[x][y]=c
    assert all(len(r)==n and all(0<=x<p["C"] for x in r) for r in tiles)
    for a,q,ap,qp,d in p["rules"]:
        assert 0<=a<p["C"] and 0<=ap<p["C"] and 0<=q<p["Q"] and 0<=qp<p["Q"] and d in V
    return tiles

def graph(f,p,artificial_wrong_update=False):
    # Named-edge literal reference. Destination considered by labels only.
    adj=bset(f)
    by_coord={tuple(v):a for a,v in f["cells"].items()}
    color={a:v for a,(r,c) in f["cells"].items() for v in [raw_colors(f,p)[r][c]]}
    rules={(a,b):(c,d,e) for a,b,c,d,e in p["rules"]}
    assert len(rules)==len(p["rules"])
    place=f["targets"][0]; goal=1;q=0
    trace=[]
    for i in range(f["T"]):
        if goal==len(f["targets"]):break
        cx=color[place]
        if (cx,q) not in rules:break
        a,s,d=rules[cx,q]
        r,c=f["cells"][place];dr,dc=V[d]
        nxt=by_coord.get((r+dr,c+dc))
        dst=nxt if frozenset((place,nxt)) in adj else place
        if artificial_wrong_update and dst==place and d!="S":
            a,s=cx,q
        color[place]=a
        if dst==f["targets"][goal]:goal+=1
        trace.append([place,cx,q,d,a,s,dst,goal])
        place,q=dst,s
    return (goal,trace)

def walls(f,p):
    # Independent simulator: build physical wall matrices, and store colours
    # as the live square grid. No calls to graph() or named-edge movement.
    n=f["N"]
    v=[[True]*(n-1) for _ in range(n)]
    h=[[True]*n for _ in range(n-1)]
    for x,y in f["edges"]:
        i,j=f["cells"][x];a,b=f["cells"][y]
        if i==a:
            assert abs(j-b)==1
            v[i][min(j,b)]=False
        else:
            assert j==b and abs(i-a)==1
            h[min(i,a)][j]=False
    current=raw_colors(f,p)
    lookup={tuple(v):k for k,v in f["cells"].items()}
    ids=[tuple(f["cells"][x]) for x in f["targets"]]
    r,c=ids[0];q=0;k=1
    out=[]
    for _ in range(f["T"]):
        if k>=len(ids):break
        old=current[r][c]
        lines=[z for z in p["rules"] if z[0]==old and z[1]==q]
        if not lines:break
        assert len(lines)==1
        _,_,a,s,act=lines[0]
        start=lookup[r,c]
        nr,nc=r,c
        if act=="U" and r>0 and not h[r-1][c]:nr-=1
        elif act=="D" and r<n-1 and not h[r][c]:nr+=1
        elif act=="L" and c>0 and not v[r][c-1]:nc-=1
        elif act=="R" and c<n-1 and not v[r][c]:nc+=1
        current[r][c]=a
        if (nr,nc)==ids[k]:k+=1
        out.append([start,old,q,act,a,s,lookup[nr,nc],k])
        r,c,q=nr,nc,s
    return (k,out)

def two(f,p):
    a,b=graph(f,p),walls(f,p)
    assert a==b
    return a

def structural(f):
    """Pure graph BFS/length enumeration, not a measurement of an old solver."""
    e={x:set() for x in f["cells"]}
    for a,b in f["edges"]:e[a].add(b);e[b].add(a)
    rows=[];points=[f["targets"][0]]
    for u,v in zip(f["targets"],f["targets"][1:]):
        dist={u:0};w=deque([u])
        while w:
            z=w.popleft()
            for a in e[z]:
                if a not in dist:dist[a]=dist[z]+1;w.append(a)
        d=dist[v]
        r=[]
        def walk(p,n):
            if not n:
                return [p] if p[-1]==v else []
            return sum([walk(p+[x],n-1) for x in sorted(e[p[-1]])],[])
        t,u1=walk([u],d),walk([u],d+1)
        assert len(t)==1 and not u1
        points+=t[0][1:]
        rows.append({"from":u,"to":v,"X":d,"exact_X_routes":len(t),"exact_X_plus_1_routes":len(u1)})
    assert points==f["move_projection"] and len(points)-1==f["X"] and f["T"]-f["X"]==1
    return {"per_segment":rows,"total_real_paths_within_T":1,"plus_two_trial_budget":0}

def path_or_stay(f,wait=None):
    p=f["move_projection"].copy()
    if wait is not None:p.insert(wait+1,p[wait])
    return p

def masks(f,path,use_alias):
    adj=bset(f)
    tags={tuple(v):k for k,v in f["cells"].items()}
    out=[]
    for x,y in zip(path,path[1:]):
        a,b=f["cells"][x]
        opts=[]
        for d,(dr,dc) in V.items():
            z=tags.get((a+dr,b+dc))
            nxt=z if frozenset((x,z)) in adj else x
            if y==nxt and (x!=y or use_alias or d=="S"):opts.append(d)
        assert opts and (x==y or len(opts)==1)
        out.append(tuple(opts))
    return out

def exact_le4(f,path,use_alias):
    mask=masks(f,path,use_alias)
    explored=Counter()
    fully=True
    for C,Q in [(1,1),(1,2),(2,1),(1,3),(2,2),(3,1)]:
        initial={}
        curcolor={}
        rule={}
        def tup(co):
            return {"C":C,"Q":Q,"init":dict(initial),
                    "rules":[[a,b,x,y,d] for (a,b),(x,y,d) in sorted(rule.items())]}
        def dfs(i,q):
            if i==len(mask):return tup(curcolor)
            if sum(explored.values())>=2000000:raise TimeoutError("artificial search-node ceiling")
            explored[f"{C},{Q}"]+=1
            at=path[i]
            previous=curcolor.get(at,-1)
            opts=range(C) if previous<0 else (previous,)
            for c in opts:
                if previous<0:initial[at]=c
                key=c,q
                old=rule.get(key)
                cmds=((old,) if old is not None and old[2] in mask[i] else () if old is not None else
                      itertools.product(range(C),range(Q),mask[i]))
                for a,s,d in cmds:
                    if old is None:rule[key]=(a,s,d)
                    curcolor[at]=a
                    one=dfs(i+1,s)
                    if one is not None:return one
                    if old is None:del rule[key]
                    if previous<0:del curcolor[at]
                    else:curcolor[at]=previous
                if previous<0:del initial[at]
            return None
        try:
            sol=dfs(0,0)
        except TimeoutError:
            fully=False
            return (None,dict(explored),fully)
        if sol is not None:return (sol,dict(explored),fully)
    return (None,dict(explored),fully)

def save_old_input(f,path):
    k=lambda a: f["cells"][a][0]*5+f["cells"][a][1]
    all0=masks(f,f["move_projection"],False)
    lines=[f"{f['N']} {len(f['targets'])} {f['T']} {len(f['edges'])} {f['X']}"]
    lines+=[" ".join(map(str,[k(a),k(b)])) for a,b in f["edges"]]
    lines+=[" ".join(str(k(z)) for z in f["targets"])]
    lines+=[" ".join(str("UDLR".index(d[0])) for d in all0)]
    Path(path).write_text("\n".join(lines)+"\n")

def derive_alias(t):
    used=collections_keys={}
    for p,a,q,d,_,_,z,_ in t:
        if d!="S":used.setdefault((a,q,d),set()).add("blocked" if p==z else "moved")
    return [[a,q,d] for (a,q,d),tag in used.items() if tag=={"blocked","moved"}]

def main(f,past,out):
    doc=json.loads(Path(f).read_text())
    trace={}
    for k,p in doc["arms"].items():
        g,t=two(doc,p);assert g==len(doc["targets"])
        expected=path_or_stay(doc,None if k=="no_pause" else doc["wait_before_move_index"])
        assert [x[0] for x in t]+[t[-1][-2]]==expected
        assert len(t)==len(expected)-1
        trace[k]={"cost":[p["C"],p["Q"]], "goals":g,"trace":t, "alias":derive_alias(t)}
    assert trace["wall"]["alias"]==[[0,0,"R"]]
    assert trace["no_pause"]["alias"]==trace["explicit_S"]["alias"]==[]
    search={}
    sol,n,done=exact_le4(doc,path_or_stay(doc),False)
    assert done and sol is None
    search["no_pause"]={"sub4":False,"nodes":n,"min":5}
    st={}
    for i in range(doc["X"]):
        sol,n,done=exact_le4(doc,path_or_stay(doc,i),False)
        assert done and sol is None,(i,sol,n)
        st[str(i)]={"sub4":False,"nodes":n}
    search["explicit_S"]={"no_pause_also":True,"all_pauses":st,"min":5}
    wpath=path_or_stay(doc,doc["wait_before_move_index"])
    sol,n,done=exact_le4(doc,wpath,True)
    assert done and sol is not None
    gg,tt=two(doc,sol);assert gg==len(doc["targets"])
    assert [x[0] for x in tt]+[tt[-1][-2]]==wpath and derive_alias(tt)
    assert sol["C"]+sol["Q"]==4
    search["alias"]={"lower_CQ_table_bound":4,"sub4_solution":sol,"trace":tt,"nodes":n,"min":4}
    search["old_slack_real_projection"]=structural(doc)
    oldlist=[json.loads(l) for l in Path(past).read_text().splitlines()]
    uu=Counter()
    assert len(oldlist)==7*min(doc["X"],2+int(2*doc["X"]**0.5))
    for band in oldlist:
        old=band["program"]
        g,m=two(doc,old)
        assert g==len(doc["targets"]) and len(m)==doc["X"]
        assert [x[0] for x in m]+[m[-1][-2]]==doc["move_projection"]
        uu[old["C"]+old["Q"]]+=1
    search["old_40_fixed"]={"counts":dict(uu),"replays":len(oldlist),"min":min(uu)}
    assert min(uu)>=5
    broken=copy.deepcopy(doc);broken["edges"].append(doc["negatives"]["open_edge"])
    g,t=two(broken,doc["arms"]["wall"])
    d=doc["wait_before_move_index"]
    assert t[d][0]=="B" and t[d][3]=="R" and t[d][-2]=="z"
    assert g<len(doc["targets"])
    worse=copy.deepcopy(doc);worse["T"]=doc["negatives"]["t_no_slack"]
    s,w=two(worse,doc["arms"]["wall"])
    assert s<len(doc["targets"])
    small=doc["blocked_changes_color_and_state"]
    h,k=two(small,small["program"])
    assert h==2 and k[0]==["u",0,0,"R",1,1,"u",1]
    assert graph(small,small["program"],artificial_wrong_update=True)[0]==1
    trace["negative_open_B_right"]={"goals":g,"trace":t}
    trace["negative_slack0"]={"goals":s,"trace":w}
    trace["blocked_paints_and_updates"]={"goals":h,"trace":k,"if_wrongly_skip_both":1}
    trace["comparisons"]=search
    Path(out).write_text(json.dumps(trace,ensure_ascii=False,sort_keys=True,indent=2)+"\n")
    print(json.dumps({k:v["min"] for k,v in search.items() if "min" in v},sort_keys=True))

if __name__=="__main__":
    assert len(sys.argv) in (3,4)
    f=sys.argv[1]
    if len(sys.argv)==3:save_old_input(json.loads(Path(f).read_text()),sys.argv[2])
    else:main(*sys.argv[1:])
