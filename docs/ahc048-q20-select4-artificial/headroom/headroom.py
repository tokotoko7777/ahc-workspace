from pathlib import Path
from math import isqrt
import argparse,hashlib,json

p=argparse.ArgumentParser();p.add_argument('run',type=Path); a=p.parse_args().run
read=lambda p: json.loads(p.read_text())
s=10**12
def band(xs):
    low=high=0
    for x in xs:
        z=x*s*s
        y=isqrt(z)
        low+=y
        high+=y+(y*y!=z)
    return ((low+100*s)//(200*s),
            (high+100*s-(low!=high))//(200*s))
summary=read(a/'summary.json')
assert summary['status']=='fixed_mechanism_only' and len(summary['rows'])==9
cases=[]
for row in summary['rows']:
    path=a/row['id']/'Q20'
    arm=read(path/'arm.json')
    bb=(path/'color_numerators.json').read_bytes()
    assert hashlib.sha256(bb).hexdigest()==arm['color_proof_sha']
    v=sorted(json.loads(bb),reverse=True); assert len(v)==1000
    err=arm['error']; mat=arm['material']
    assert band(v)==(err,err)
    cases.append((row['id'],v,err,mat,row['captured_106_not_current_105']))
steps=[0,16,32,64,128,256,512]
old=sum(c[-1] for c in cases)
def remaining(k,fixed_material):
    base=1
    return tuple(sum(band(v[k:])[i]+base+(mat if fixed_material else 0)
                     for _,v,_,mat,_ in cases) for i in (0,1))
out={'archived_106_cost_not_current_105':old,
     'optimistic_mechanism_diagnostic_not_a_candidate_run':True,'n':len(cases)}
out['upper_headroom_by_fixed_cup_cap']=[
    {'eligible_cups_per_input':k,'best_possible_cost_if_same_material':remaining(k,True),
     'best_possible_cost_if_no_extra_pours':remaining(k,False)}
    for k in steps]
out['cases_for_cap64']=[
    {'id':name,'lower_bound_no_extra_pours':band(v[64:])[0]+1,
     'material_before':mat,'necessary_material_reduction_to_beat_archived':max(0,band(v[64:])[0]+1+mat-old_c+1)}
    for name,v,_,mat,old_c in cases]
print(json.dumps(out,indent=2,sort_keys=True))
