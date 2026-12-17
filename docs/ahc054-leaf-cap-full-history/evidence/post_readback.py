#!/usr/bin/env python3
"""POST HOC READBACK of frozen artificial trace. Not a replay or new test."""
import gzip
import json
import sys
from collections import Counter

def main(path):
    u=Counter()
    with gzip.open(path,"rt") as file:
        for line in file:
            x=json.loads(line)
            m=x["data"]
            a,c,d=[x["rows"][k] for k in ("A","C","D")]
            k=next(i for i,(p,q) in enumerate(zip(a,d)) if p[-1]!=q[-1])
            p=a[k][0]
            v=a[k][-1]
            assert a[k+1][0]==v
            u["first_move_split_is_two_step_return"]+=a[k+1][-1]==p
            a0=a[:k]+a[k+2:]
            u["entire_D_physical_path_equals_A_without_two_early_moves"]+=[s[-1] for s in a0]==[s[-1] for s in d]
            u["private_target_cursor_list_differs_after_alignment"]+=[tuple(r[7:12]) for r in a0]!=[tuple(r[7:12]) for r in d]
            u["D_and_A_have_same_real_trunk_reverse_step_count"]+=m["r_A"]==m["r_D"]
            draws=[j for j,s in enumerate(d) if s[8]==m["q"] and s[9]!="keep"]
            u["q_drawn_without_passing_R_gate"]+=bool(draws)
            u["q_drawn_without_passing_R_gate_and_H"]+=bool(draws) and m["H"] is not None
            if len(draws)==1:
                j=draws[0]
                y=d[j]
                before=y[10]
                elig=set(y[5])-{m["q"]}
                absent=next((v for v in x["priority"][before:] if v in elig),None)
                old=a0[j]
                u["same_A_move_at_ungated_draw_turn_after_alignment"]+=old[0]==y[0] and old[-1]==y[-1]
                u["same_A_cursor_and_occurrence_at_ungated_draw_after_alignment"]+=old[9] in ("known","unreachable") and old[10]==before
                u["drop_q_recovers_aligned_A_destination_ungated"]+=absent is not None and absent==old[8]
            u["n"]+=1
    assert u["n"]==144
    print(json.dumps(dict(u),sort_keys=True,indent=2))

if __name__=="__main__":
    assert len(sys.argv)==2
    main(sys.argv[1])
