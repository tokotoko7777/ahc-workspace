#!/usr/bin/env python3
"""Retrospective selection of already validated outputs. Not a new gate."""
import collections,csv,sys
group=collections.defaultdict(dict)
for row in csv.DictReader(open(sys.argv[1])):
    group[(row["kind"],row["file"])][int(row["arm"])]=row
out=[]
for (kind,key),a in group.items():
    p=lambda i:int(a[i]["prefix"])
    strong=min((0,1),key=lambda i:p(i))
    none=1 if int(a[3]["legal"])==0 else 3
    guard=min((1,3),key=lambda i:p(i))
    both=min((0,1,3),key=lambda i:p(i))
    costs=lambda which,f:sum(int(a[i][f])for i in which)
    row=dict(kind=kind,file=key,chain=p(0),direct_split=p(1),fixed_merge=p(2),variable_merge=p(3),best_control=p(strong),
        merge_legal_slots=a[3]["legal"],fallback_arm=none,conditional_fallback=p(none),
        min_fixed_and_merge=p(guard),min_all=p(both),fallback_output_sha=a[none]["sha_out"],
        fixed_and_merge_output_sha=a[guard]["sha_out"],all_output_sha=a[both]["sha_out"])
    for name,arms in (("direct_with_variable",(1,3)),("line_direct_with_variable",(0,1,3))):
        for k in ("offers","bfs","states","edges","arm_cpu_us"):
            row[name+"_"+k]=costs(arms,k)
    out.append(row)
w=csv.DictWriter(sys.stdout,fieldnames=list(out[0]),lineterminator="\n");w.writeheader();w.writerows(out)
