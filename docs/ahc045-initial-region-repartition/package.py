from pathlib import Path
from hashlib import sha256
import argparse,shutil
p=argparse.ArgumentParser();p.add_argument("dest",type=Path);a=p.parse_args()
r=Path(__file__).resolve().parent;out=a.dest.resolve()
assert not out.exists();out.mkdir(parents=True)
groups=[
 sorted(r.glob("*.md"))+[r/"LICENSE",r/"TOOLCHAIN.txt",r/"run_holdout.sh",r/"run_authentic.sh",r/"run_development.sh",r/"package.py"],
 [r/"src"/f for f in ("incumbent.cpp","challenger.cpp","frozen.cpp","region_v1.cpp","region_v2_panel.cpp",
                      "region_v3_repaired.cpp","region_v4b_early.cpp","region_v5_scoped_fast.cpp",
                      "freeze_recipe.py","build.py","initial_construction.inc","panel.inc","early_observation.inc")],
 list((r/"proposal").glob("*")),list((r/"offline").glob("*.py"))+list((r/"offline").glob("*.cpp")),
 list((r/"tests").glob("*.py"))+list((r/"tests").glob("*.cpp")),
 [r/"dev/generate.py",r/"history/excluded-used-seeds.txt"]+sorted((r/"dev").glob("*/manifest.json")),
 [r/"checkpoints"/f for f in ("FREEZE.md","RECIPE.txt","GATE.sha256","BINARIES.sha256","HOLDOUT_MANIFESTS.sha256","GATE.PASSED","FINAL_RAW.sha256","AUTHENTIC_RESULTS.sha256")],
 sorted((r/"results").glob("*.csv"))+sorted((r/"results").glob("*.json"))+sorted((r/"results").glob("*.sha256"))+
 [r/"results"/f for f in ("region-kernel-unit.log","public-region-fixed-fast.log","public-region-fixed-speed.log","public-fixed-regions.txt","region-example.log")]+
 sorted((r/"results").glob("diag_*/decomposition.jsonl")),
 sorted((r/"authentic/audit").glob("*.csv"))+sorted((r/"authentic/audit").glob("*.json")),
]
for items in groups:
    for f in items:
        if not f.is_file():continue
        k=f.relative_to(r)
        if k.parts[:2]==("authentic","audit"):k=Path("results/authentic")/k.name
        assert f.stat().st_size<=930000,(k,f.stat().st_size)
        q=out/k
        q.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(f,q)
        if q.name!='package.py':
            for ban in ("libfile_fde3","/workspace/scratch/","/home/agent/","completion_token"):
                assert ban.encode() not in q.read_bytes(),(k,ban)
check=[sha256(f.read_bytes()).hexdigest()+'  '+str(f.relative_to(out)) for f in sorted(out.rglob("*")) if f.is_file()]
(out/"FILES.sha256").write_text("\n".join(check)+"\n")
print(len(check),"publication files hashed")
