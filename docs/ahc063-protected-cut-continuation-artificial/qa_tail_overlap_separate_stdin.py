#!/usr/bin/env python3
"""Separate invariant witness; does not execute the QR comparison or extend its cohort."""
from collections import Counter
from dataclasses import replace
import json
import runpy
import sys

if sys.argv[1] == "-":
    import types
    module = types.ModuleType("sealed_tail_replay_v2")
    sys.modules[module.__name__] = module
    exec(compile(sys.stdin.read(),"fixed_protected_cut_replay_v2.py","exec"),module.__dict__)
    m = module.__dict__
else:
    m = runpy.run_path(sys.argv[1])
initial, with_target, root, dense, oracle, check = (m[x] for x in (
    "initial","with_target","root","dense_replay","oracle","state_check"))
n = 10
main_items = [((4,2),2),((5,1),3),((5,3),4),((3,9),3)]
main_items += [((7+i//10,i%10),(2,3,4,1)[i%4]) for i in range(21)]
s0 = initial(n,main_items)
g = with_target(s0,(1,)*5+(2,2,4))
sync = "RRRRRUUU"
positive = []
for label,pre in (("A","RRDLDRRU"),("B","DRURRD")):
    r = root(s0,n,g,label,pre+sync)
    for branch,index in (("UURDDL",0),("UURDDLD",1),("UURDDLDR",2)):
        got,_ = dense(r.s,n,branch,7,8)
        assert got == oracle(r.s,n,branch,7,8)
        assert got.status=="ok"
        check(n,got.state,g)
        b = got.state.body
        assert b.index(b[-1]) == index and len(set(b[:-1])) == len(b)-1
        positive.append({"root":label,"word":branch,"body":b,"tail_matches_index":index})
    normal,_=dense(r.s,n,"UURDDLD",7,8)
bad = replace(normal.state,body=(38,28,29,19,18,28,27,26))
# A continuous adjacent chain with valid food/colors and only the *non-tail*
# repeat wrong. It is a fabricated invalid state, never passed to a solver.
assert not any(bad.food[v] for v in bad.body)
assert all(sum(abs(x-y) for x,y in zip(divmod(a,n),divmod(b,n))) == 1
           for a,b in zip(bad.body,bad.body[1:]))
assert Counter(bad.col)+Counter(c for c in bad.food if c) == Counter(g)
assert len(set(bad.body[:-1])) == len(bad.body)-2
assert bad.body[-1] not in bad.body[:-1]
try:
    check(n,bad,g)
except AssertionError:
    rejected = True
else:
    rejected = False
assert rejected
print(json.dumps({"status":"pass","checked_legal":positive,
                  "non_tail_duplicate_rejected":rejected,"illegal_body":bad.body},
                 sort_keys=True,indent=2))
