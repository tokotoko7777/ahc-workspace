#!/usr/bin/env python3
"""Freeze the pre-holdout algorithm source and identify all exact controls."""
import argparse,datetime,hashlib,json,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('run',type=Path)
a=p.parse_args()
p=a.run/'publication';f=a.run/'frozen';f.mkdir(exist_ok=False)
flags=dict(H25_POLICY=2,H25_START_D=3,H25_REFRESH=20,H25_TWOBAG=1,H25_D2_SHARE=20,
           H25_D2_TIMEBANK=235,H25_GORDER=1,H25_FASTASK=1,H25_FASTD2=1)
caps=(
    ('incumbent',p/'incumbent.cpp',{}),
    ('candidate',p/'candidate.cpp',{}),
    ('old_more',p/'incumbent.cpp',dict(AHC025_SEARCH_MORE=12,AHC025_CHAIN_DEPTH=8)),
    ('legacy48',p/'engine.cpp',dict(H25_LEGACY_RESTART=48))
)
(p/'candidate.cpp').write_text(''.join(f'#define {k} {v}\n' for k,v in flags.items())+(p/'engine.cpp').read_text())
assert hashlib.sha256((p/'incumbent.cpp').read_bytes()).hexdigest()=='96771545bc5272a2795e25c48d018caa24b78566049edead41470b1a385fa677'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
run=dict(tag='pre-holdout-frozen',at_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),wall_cap_ms=1320,
    only_change='Q >= 10*N',flags=flags,compile='g++ -std=gnu++23, no external optimizer; in-source GCC O3',
    compiler=subprocess.run(['g++','--version'],capture_output=True,check=True,text=True).stdout.splitlines()[0])
for name,source,extra in caps:
    binary=f/name
    subprocess.run(['g++','-std=gnu++23',*[f'-D{k}={v}' for k,v in extra.items()],source,'-o',binary],check=True)
    run[name]=dict(source=source.name,source_sha256=sha(source),binary_sha256=sha(binary),build_defines=extra)
for k in ('holdout','natural-hold','stress','low-guard','timing'):
    run[k+'_manifest_sha256']=sha(p/(k+'-seeds.csv'))
(p/'frozen_scope.json').write_text(json.dumps(run,indent=2)+'\n')
print(json.dumps(run,indent=2))
