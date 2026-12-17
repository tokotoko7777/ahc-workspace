#!/usr/bin/env python3
"""Small AHC056 fixed traces only. No official or solver assets are read."""
import argparse
import itertools
import json
from pathlib import Path

DIRS="UDLRS"
DELTA=dict(U=(-1,0),D=(1,0),L=(0,-1),R=(0,1),S=(0,0))
EDGES=((0,1),(0,2),(1,3),(2,3))


def full_grid(n,mask=None):
    moves=[]
    for p in range(n*n):
        r,c=divmod(p,n)
        row={}
        for d,(a,b) in DELTA.items():
            i,j=r+a,c+b
            q=i*n+j
            if not(0<=i<n and 0<=j<n):q=p
            if mask is not None and p!=q and not (mask>>EDGES.index(tuple(sorted((p,q))))&1):q=p
            row[d]=q
        moves.append(row)
    return moves


def connected(adj):
    seen={0};todo=[0]
    while todo:
        for p in adj[todo.pop()].values():
            if p not in seen:seen.add(p);todo.append(p)
    return len(seen)==len(adj)


def positions(adj,start,cmds):
    out=[];p=start
    for d in cmds:
        out.append(p);p=adj[p][d]
    return out,p


def words_and_visits(m,ps,dirs):
    ts=[[] for _ in range(m)]
    wr=[[] for _ in range(m)]
    for i,(p,d) in enumerate(zip(ps,dirs)):
        ts[p].append(i);wr[p].append(d)
    return tuple("".join(w) for w in wr),ts


def q1_program(words):
    tails={w[i:] for w in words for i in range(len(w))}
    leaves=sorted(w for w in tails if not any(v.startswith(w) and v!=w for v in tails))
    if not leaves:return ["S"],[0],[0]*len(words),leaves
    def tag(s):return next(i for i,v in enumerate(leaves) if v.startswith(s))
    return [w[0] for w in leaves],[tag(w[1:]) for w in leaves],[tag(w) for w in words],leaves


def partitions(n):
    if n==0:yield ();return
    def gen(a,k):
        if len(a)==n:yield a;return
        for x in range(k+2):yield from gen(a+(x,),max(x,k))
    yield from gen((0,),0)


PARTITIONS=dict((m,list(partitions(m))) for m in range(5))


def independent_unary_event_partition(ts,dirs):
    n=len(dirs);nv=[-1]*n
    for v in ts:
        for t,u in zip(v,v[1:]):nv[t]=u
    best=max(1,n)
    for label in PARTITIONS[n]:
        k=max(label,default=0)+1
        if k>best:continue
        bound={}
        for t,c in enumerate(label):
            wanted=-1 if nv[t]<0 else label[nv[t]]
            old=bound.get(c)
            if old is not None and (old[0]!=dirs[t] or (-1 not in (old[1],wanted) and old[1]!=wanted)):
                break
            if old is None or old[1]<0:bound[c]=(dirs[t],wanted)
        else:
            best=k
    return best


def synthetic_all_short_traces():
    total=explicit=topologies=0
    command_sets=[list(itertools.product(DIRS,repeat=n)) for n in range(5)]
    for wmask in range(16):
        adj=full_grid(2,wmask)
        if not connected(adj):continue
        topologies+=1
        for start,commands in itertools.product(range(4),itertools.chain.from_iterable(command_sets)):
            ps,end=positions(adj,start,commands)
            local,ts=words_and_visits(len(adj),ps,commands)
            d,paint,colour,want=q1_program(local)
            board=colour.copy();p=start
            for i,command in enumerate(commands):
                c=board[p]
                assert p==ps[i] and d[c]==command
                board[p]=paint[c];p=adj[p][d[c]]
            assert p==end and independent_unary_event_partition(ts,commands)==max(1,len(want))
            total+=1;explicit+="S" in commands
    assert (total,explicit,topologies)==(15620,8800,5)
    return total,explicit,topologies


def z_dual(sequence):
    x=sequence[::-1]
    z=[0]*len(x)
    l=r=0
    for i in range(1,len(x)):
        if i<r:z[i]=min(z[i-l],r-i)
        while i+z[i]<len(x) and x[i+z[i]]==x[z[i]]:z[i]+=1
        if i+z[i]>r:l,r=i,i+z[i]
    return max(1,len(x)-max(z,default=0))


def explicit_cycle_oracle(x):
    hits=[len(x)]
    for start in range(len(x)):
        for p in range(1,len(x)-start):
            if all(x[t]==x[t-p] for t in range(start+p,len(x))):
                hits.append(start+p)
    return max(1,min(hits))


def test_dual():
    n=0
    for m in range(11):
        for x in itertools.product("RL",repeat=m):
            assert z_dual(x)==explicit_cycle_oracle(x)
            n+=1
    return n


def tags_exact_relaxed(groups):
    union=0
    for bits in groups:union|=bits
    return min(s.bit_count() for s in range(union+1) if s&~union==0 and
               all((x&~s).bit_count()<=1 for x in groups))


def keeper_oracle(groups):
    def one(x):return [1<<k for k in range(x.bit_length()) if x>>k&1]
    best=99
    for keeps in itertools.product(*(one(x) for x in groups)):
        u=0
        for x,y in zip(groups,keeps):u|=x^y
        best=min(best,u.bit_count())
    return best


def test_tags():
    for gs in itertools.product(range(1,16),repeat=3):
        assert tags_exact_relaxed(gs)==keeper_oracle(gs)
    tri=[3,5,6]
    assert tags_exact_relaxed(tri)==2 and max(x.bit_count()-1 for x in tri)==1
    return 15**3


def grid_fixture(trace,run):
    g=full_grid(4)
    col=run["row"]+[0]*12
    C,Q=run["C"],run["Q"]
    table={}
    for c,q,a,s,d in run["rules"]:
        assert (c,q) not in table and 0<=c<C and 0<=a<C and 0<=q<Q and 0<=s<Q
        table[c,q]=a,s,d
    goals=trace["row_goals"];k=1;p=goals[0];q=0
    events=[]
    for j in range(len(trace["moves"])):
        c=col[p]
        a,s,d=table[(c,q)]
        dest=g[p][d]
        events.append((j,p,c,q,a,s,d,dest))
        col[p]=a;p=dest;q=s
        if p==goals[k]:k+=1
        if k==len(goals):
            assert j+1==len(trace["moves"]);break
    assert k==len(goals)
    assert "".join(e[6] for e in events)==trace["moves"]
    assert len(events)==sum(abs(a-b) for a,b in zip(goals,goals[1:]))
    return events


def fixture_checks():
    data=json.loads(Path("fixtures.json").read_text())
    result={}
    for name,trace in data.items():
        old=grid_fixture(trace,trace["old"]); new=grid_fixture(trace,trace["new"])
        assert [x[1] for x in old]==[x[1] for x in new]
        w,ts=words_and_visits(4,[e[1] for e in old],trace["moves"])
        minimum=len(q1_program(w)[-1])
        assert minimum==2
        totals=[trace[k]["C"]+trace[k]["Q"] for k in ("old","new")]
        assert totals[0]>totals[1]==3
        result[name]={"path":trace["moves"],"old_C_plus_Q":totals[0],"new_C_plus_Q":totals[1],
                      "Q1_exact_min_C":minimum,"C1_exact_min_Q":z_dual(trace["moves"]),
                      "local_words":list(w),"leaf_words":q1_program(w)[-1]}
        if name=="tag_cluster":
            assert trace["old"]["Q"]==3 and z_dual(trace["moves"])==3
            assert old[2][1]==old[4][1] and new[2][4]==new[4][2]==0 and new[2][2]==1
        if name=="rebind_old_key":
            sig={(e[2],e[3]):e[6] for e in old}
            assert len(sig)==4
            assert sig[0,0]!=sig[0,1] and sig[0,1]!=sig[1,1]
            # These two old-key occurrences have different compatible local suffixes.
            assert (old[2][2],old[2][3])==(old[4][2],old[4][3])
        if name=="static_bound_not_sufficient":
            assert old[0][2]==old[1][2]==0 and old[0][6]==old[1][6]=="R"
            assert old[0][4]==old[4][2]==1 and old[1][4]==old[3][2]==2
            by_colour={}
            for ev in old:
                by_colour.setdefault(ev[2],set()).add(ev[6])
            assert all(len(signatures)==1 for signatures in by_colour.values())
            result[name]["zero_static_tags_but_writes_conflict"]=True
    adj=full_grid(4)
    pa,end_a=positions(adj,0,"LRRL")
    pb,end_b=positions(adj,0,"SRRL")
    assert pa==pb==[0,0,1,2] and end_a==end_b==1
    assert len(q1_program(words_and_visits(4,pa,"LRRL")[0])[-1])==2
    assert len(q1_program(words_and_visits(4,pb,"SRRL")[0])[-1])==3
    assert q1_program(("","R","R","RLR","RL","LR"))[-1]==["LR","RLR"]
    assert q1_program(("RLRL",))[-1]==["LRL","RLRL"]
    return result,{"same_positions_blocked_left_vs_S":[2,3],"shortest_excludes_both_stays":True,
                   "alternating_fails_if_repaint_forbidden":True,"repeated_prefix_empty_word_preserved":True}


def main():
    p=argparse.ArgumentParser(); p.add_argument("--out",type=Path)
    a=p.parse_args()
    traces,explicit,graphs=synthetic_all_short_traces()
    fixtures,edges=fixture_checks()
    result={"artificial_only":True,"connected_2x2_wall_topologies":graphs,"command_traces_length_0_to_4":traces,
            "with_explicit_S":explicit,"exact_replays":traces,"event_partition_oracle_matches":traces,
            "C1_dual_binary_words_length_0_to_10":test_dual(),"tag_static_group_triples":test_tags(),
            "tag_triangle_min":2,"named_grid_fixtures":fixtures,"edge_conditions":edges}
    x=json.dumps(result,indent=2,sort_keys=True)+"\n"
    if a.out:a.out.write_text(x)
    print(x,end="")


if __name__=="__main__":
    main()
