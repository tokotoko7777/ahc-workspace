"""Capture legally scored incumbent tapes, then hand files to offline diagnostics."""
import argparse,re,csv,subprocess,time,json,sys
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('split');a=p.parse_args()
r=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(r/'tests'))
from independent import score
from validate_reuse import verify_late
meta=r/'dev'/a.split
dest=r/'results'/a.split
dest.mkdir(exist_ok=True)
with (dest/'baseline.jsonl').open('w') as summary:
    for row in csv.DictReader((meta/'meta.csv').open()):
        inp=(meta/'in'/(row['file']+'.txt')).read_bytes()
        start=time.monotonic()
        t=subprocess.run([r/'official/tester',r/'bin/solver_time',r/'bin/frozen'],input=inp,capture_output=True,check=True,timeout=2.38)
        wall=time.monotonic()-start
        z=score(inp,t.stdout)
        assert re.findall(rb'^Score = (\d+)$',t.stderr,re.M)==[str(z['score']).encode()]
        y=verify_late(inp,t.stdout,t.stderr)
        assert z['exact_small']+y['subset_small']==z['eligible_small']
        assert wall<2
        (dest/(row['file']+'.out')).write_bytes(t.stdout)
        summary.write(json.dumps(dict(**row,**z,**y,wall=wall))+'\n');summary.flush()
