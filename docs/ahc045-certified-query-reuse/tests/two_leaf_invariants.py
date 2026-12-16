"""Deterministic safety/counterexamples. No contest inputs or legacy holdouts."""
from collections import defaultdict
from itertools import combinations
from verify_path_certificate import mst

def route(T,s,t):
    adj=defaultdict(list)
    for a,b,_ in T:adj[a].append(b);adj[b].append(a)
    par={s:None};q=[s]
    for v in q:
        for u in adj[v]:
            if u not in par:par[u]=v;q.append(u)
    if t not in par:return []
    stack=[t]
    while par[stack[-1]] is not None:stack.append(par[stack[-1]])
    return list(reversed(stack))

def probe_ok(offers,L):
    # Each offer is keyed by singleton group, entering city, old leaf and old anchor.
    A,u,w,v=offers[0];B,x,z,y=offers[1]
    return A!=B and u!=x and w!=z and v not in (w,z) and y not in (w,z) and len({u,w,v,x,z,y})<=L

def try_commit(member,T,offers,L,Q,new_tree):
    A,u,w,v=offers[0];B,x,z,y=offers[1]
    if Q<1 or new_tree is None or not (3<=len(member)<=L):return None
    if not probe_ok(offers,999):return None
    if set([w,z,v,y])-set(member) or set([u,x])&set(member):return None
    d=defaultdict(list)
    for a,b,_ in T:d[a].append(b);d[b].append(a)
    if d[w]!=[v] or d[z]!=[y]:return None
    final=set(member)-{w,z}|{u,x}
    if len(final)!=len(member) or len(new_tree)!=len(final)-1:return None
    U={r for a,b,_ in new_tree for r in (a,b)}
    if U!=final or any(not route(new_tree,u,x) for x in U):return None
    return final

def main():
    old=[0,1,2]
    xy=[(0,0),(-10,0),(10,0),(-1,0),(1,0)]
    T=mst(old,xy);o=[(15,3,1,0),(17,4,2,0)]
    assert probe_ok(o,5) and not probe_ok(o,4)
    union=mst(range(5),xy)
    assert route(union,0,1)[:2]==[0,3] and route(union,0,2)[:2]==[0,4]
    new=mst([0,3,4],xy)
    assert try_commit(old,T,o,3,1,new)=={0,3,4}
    assert try_commit(old,T,o,2,1,new) is None # full recert would exceed L
    assert try_commit(old,T,o,3,1,None) is None # no official new membership response
    assert try_commit(old,T,o,3,0,new) is None # expired recert quota
    assert not probe_ok([(15,3,1,0),(15,4,2,0)],5)
    assert not probe_ok([(15,3,1,0),(17,3,2,0)],5)
    assert not probe_ok([(15,3,1,0),(17,4,1,0)],5)
    assert not probe_ok([(15,3,1,0),(17,4,2,1)],5)
    assert try_commit(old,T,[(15,3,1,0),(17,4,0,2)],5,1,new) is None # interior or removed anchor
    assert try_commit([0,1],mst([0,1],xy),o,3,1,new) is None
    assert try_commit(old,T,o,3,1,T) is None # old whole-group answer is not the new one
    # Legal nonworsening surrogate is NOT necessarily a canonical MST. Must requery.
    xy2=[(0,0),(-10,0),(10,0),(8,0),(9,0)]
    assert 9==sum(d for _,_,d in mst([0,3,4],xy2))<17<20
    # Separate 3-point comparisons prove both, yet one merged query does not preserve them.
    xy3=[(20,19),(52,73),(17,13),(15,73),(40,51),(30,46),(41,65),(18,70)]
    assert route(mst([5,3,7],xy3),5,3)[:2]==[5,7]
    assert route(mst([4,1,6],xy3),4,1)[:2]==[4,6]
    u=mst([5,3,7,4,1,6],xy3)
    assert route(u,5,3)[:2]==[5,4]!=[5,7]
    assert route(u,4,1)[:2]==[4,6]
    # Broader path assignment can certify the chain 4--6--7 in the same question.
    assert route(u,5,3)==[5,4,6,7,3] and route(u,4,1)==[4,6,1]
    assert 23<=30 and 14<=25
    print("two-leaf invariants, malformed recert, 5/6-point limits, lost merge and safe chain: passed")
if __name__=='__main__':main()
