#!/usr/bin/env python3
from pathlib import Path
import argparse,datetime,hashlib,json,shutil
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('source',type=Path);p.add_argument('binary',type=Path);p.add_argument('incumbent',type=Path)
p.add_argument('--kind',choices=('speed_only','scoring'),required=True)
p.add_argument('--scope',choices=('alllowmid','D3to7','D2'),default='alllowmid')
p.add_argument('--work-ref',type=Path);p.add_argument('--prior-ledger',type=Path)
a=p.parse_args()
r=Path(__file__).resolve().parent
a.out.mkdir()
s=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
b=a.out/'bin';b.mkdir()
for v,dst in [(a.source,a.out/'candidate.cpp'),(a.binary,b/'candidate'),(a.incumbent,b/'incumbent'),
              (r/'parents/incumbent.cpp',a.out/'incumbent.cpp'),
              (r/'PROTOCOL.md',a.out/'PROTOCOL.md'),(r/'SPEED_GATE.md',a.out/'SPEED_GATE.md')]:
 shutil.copy2(v,dst)
if a.work_ref:shutil.copy2(a.work_ref,b/'matched')
freeze=dict(frozen=True,kind=a.kind,scope=a.scope,utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
            source_sha256=s(a.source),binary_sha256=s(a.binary),incumbent_sha256=s(a.incumbent),
            baseline_source_sha256=s(r/'parents/incumbent.cpp'),
            references=['incumbent']+(['matched']if a.work_ref else []))
if a.prior_ledger:
 h=hashlib.sha256()
 for f in sorted(a.prior_ledger.glob("cases-*.csv")):h.update(f.read_bytes())
 freeze['reference_ledgers_sha256']=h.hexdigest()
(a.out/'frozen.json').write_text(json.dumps(freeze,indent=2)+'\n')
indices=sorted(z for z in a.out.rglob('*') if z.is_file())
(a.out/'SHA256SUMS').write_text(''.join(f'{s(z)}  {z.relative_to(a.out)}\n'for z in indices))
print(json.dumps(freeze,indent=2))
