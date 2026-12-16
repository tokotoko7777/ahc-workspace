#!/usr/bin/env python3
"""Archive complete formal shards only, plus the bound frozen single-file solver."""
import argparse,hashlib,io,json,tarfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("work",type=Path);p.add_argument("out",type=Path)
p.add_argument("--source",type=Path,required=True);p.add_argument("--exe",type=Path,required=True)
args=p.parse_args()
sha=lambda b:hashlib.sha256(b).hexdigest()
w=args.work
bind=w/'FROZEN_SOURCE_AND_BUILD.txt'
m=json.loads((w/'GATE.json').read_text())
assert m["passed"] and m["source_build_manifest_sha"]==sha(bind.read_bytes())
assert (w/'preflight'/'identity.json').exists()
temp=args.out.with_name(args.out.name+'.part')
summary=dict(frozen_source_sha=sha(args.source.read_bytes()),frozen_exe_sha=sha(args.exe.read_bytes()),complete=[],solved_only=[])
meta=dict(x.split('  ',1) for x in bind.read_text().splitlines())
assert str(args.source.resolve())==meta[summary["frozen_source_sha"]] and str(args.exe.resolve())==meta[summary["frozen_exe_sha"]]
def keep(t,loc,name):
    raw=loc.read_bytes()
    z=tarfile.TarInfo(name);z.size=len(raw)
    t.addfile(z,io.BytesIO(raw))
with tarfile.open(temp,'w:gz',compresslevel=5) as t:
    for f,n in [(args.source,'frozen.cpp'),(args.exe,'frozen.bin'),(bind,'frozen-sha.txt'),
                (w/'GATE.json','gate.json'),(w/'preflight'/'identity.json','official-identity.json')]:
        keep(t,f,n)
    directory=w/'solutions-new'
    for f in sorted(directory.glob('[0-9][0-9][0-9][0-9].json')):
        q=json.loads(f.read_text())
        name=f.stem
        s=w/'scored-new'/f.name
        path=directory/(name+'.out')
        assert sha(path.read_bytes())==q['output_sha']
        keep(t,f,'solutions-new/'+f.name)
        keep(t,path,'solutions-new/'+path.name)
        if s.exists():
            r=json.loads(s.read_text())
            assert r['case']==q['case']==name and r['input_sha']==q['input_sha'] and r['output_sha']==q['output_sha']
            keep(t,s,'scored-new/'+s.name)
            summary['complete'].append(name)
        else:summary['solved_only'].append(name)
    raw=(json.dumps(summary,indent=2)+'\n').encode()
    q=tarfile.TarInfo('checkpoint.json');q.size=len(raw);t.addfile(q,io.BytesIO(raw))
temp.replace(args.out)
print(len(summary['complete']),'scored',len(summary['solved_only']),'solved only',sha(args.out.read_bytes()))
