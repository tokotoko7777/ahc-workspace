"""Generate the one standalone submission source and never access benchmark cases."""
from pathlib import Path
from hashlib import sha256
import argparse
p=argparse.ArgumentParser()
p.add_argument("recipe",choices=("hybrid_fast","hybrid_extra","scoped_fast","scoped_extra"))
a=p.parse_args()
root=Path(__file__).resolve().parent
input_=root/"region_v5_scoped_fast.cpp"
base=input_.read_text()
knobs={"IR_MODE":5,"IR_FAST":1,"IR_SCOPE":1,"IR_EARLY":int(a.recipe.startswith('scoped')),
       "IR_REGIONS":2200 if a.recipe.endswith("extra") else 460}
if not knobs["IR_EARLY"]:
    # Exact same public geometric alternative-build and regional candidate
    # calculations as the active late stage; the shadow does not commit the
    # regional changes. This extra mode leaves all normal cases unchanged.
    base=base.replace("IR_MODE==2||IR_MODE==5","IR_MODE==2||IR_MODE==5||IR_MODE==6")
    base=base.replace("IR_MODE==1||IR_MODE==4||IR_MODE==5","IR_MODE==1||IR_MODE==4||IR_MODE==5||IR_MODE==6")
    base=base.replace("if constexpr(IR_MODE!=4)","if constexpr(IR_MODE!=4&&IR_MODE!=6)")
for k,v in knobs.items():
    base=f"#ifndef {k}\n#define {k} {v}\n#endif\n"+base
f=root/"challenger.cpp"
assert not f.is_file(), "A challenger was already frozen in this workspace."
f.write_text(base)
print(sha256(f.read_bytes()).hexdigest(),f.name,knobs)
