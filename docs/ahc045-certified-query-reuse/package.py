from hashlib import sha256
from pathlib import Path
import argparse,shutil
p=argparse.ArgumentParser()
p.add_argument("destination",type=Path)
a=p.parse_args()
root=Path(__file__).resolve().parent
out=a.destination.resolve()
assert not out.exists()
out.mkdir(parents=True)
docs=sorted(root.glob("*.md"))+[root/"LICENSE",root/"TOOLCHAIN.txt",root/"run_holdout.sh",root/"run_authentic.sh",root/"package.py"]
groups=(docs, sorted((root/"src").glob("*")), sorted((root/"proposal").glob("*")),
        sorted((root/"tests").glob("*.py"))+sorted((root/"tests").glob("*.cpp"))+sorted((root/"tests").glob("*.hpp")),
        [root/"dev/make.py"]+sorted((root/"dev").glob("*/manifest.json")),
        sorted((root/"history").glob("*.txt")),
        sorted((root/"results").glob("*.csv"))+sorted((root/"results").glob("*.json"))
           +sorted((root/"results").glob("*.txt"))+sorted((root/"results").glob("*.log"))
           +sorted((root/"results").glob("*.sha256"))+sorted((root/"results/trace").glob("*.json")),
        [root/"checkpoints"/f for f in ("FREEZE.md","GATE.sha256","BINARIES.sha256","HOLDOUT_MANIFESTS.sha256","HOLDOUT_PROJECTION.sha256","GATE.PASSED")],
        sorted((root/"authentic/audit").glob("*.json"))+sorted((root/"authentic/audit").glob("*.csv")))
for group in groups:
    for f in group:
        if not f.is_file() or f.name in {"holdout-run.log","authentic-run.log"}:continue
        assert f.stat().st_size<=930000, (f,f.stat().st_size)
        r=f.relative_to(root)
        if r.parts[:2]==("authentic","audit"):r=Path("results","authentic")/r.name
        dst=out/r
        dst.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(f,dst)
        if dst.name!="package.py" and dst.suffix in {".md",".log",".txt",".json",".csv",".py",".cpp",".hpp",".sh"}:
            payload=dst.read_bytes()
            for forbidden in (b"libfile_fde3", b"/workspace/scratch/", b"/home/agent/", b"completion_token"):
                assert forbidden not in payload,(dst,forbidden)
checksum=[]
for f in sorted(out.rglob("*")):
    if f.is_file():checksum.append(f"{sha256(f.read_bytes()).hexdigest()}  {f.relative_to(out).as_posix()}")
(out/"FILES.sha256").write_text("\n".join(checksum)+'\n')
print(len(checksum),'packaged files, not counting FILES.sha256')
