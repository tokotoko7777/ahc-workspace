#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
import subprocess
from pathlib import Path

ap=argparse.ArgumentParser()
ap.add_argument('source_root', type=Path)
ap.add_argument('work', type=Path)
ap.add_argument('--ledger', type=Path)
ap.add_argument('--vis', type=Path)
a=ap.parse_args()
src=a.source_root.resolve()
work=a.work.resolve()
ledger=a.ledger or work/'fixed.jsonl'
vis=a.vis.resolve() if a.vis else src/'official/tools/target/release/vis'
seen={}
for line in ledger.read_text().splitlines():
    row=json.loads(line)
    key=row['key']
    inp=(src/row['input'] if 'input' in row else work/(key+'.in')).resolve()
    assert hashlib.sha256(inp.read_bytes()).hexdigest()==row['input_sha']
    for idx,label in enumerate(('old','fixed','neutral','joint','fixed2')[:len(row['absolutes'])]):
        sol=work/(key+'.'+label+'.out')
        sha=hashlib.sha256(sol.read_bytes()).hexdigest()
        assert sha==row['output_sha'][idx],(key,label,sha)
        dp=(row['input_sha'],sha)
        if dp not in seen:
            got=subprocess.run([str(vis),str(inp),str(sol)],cwd=work,capture_output=True,text=True,check=True)
            parts=got.stdout.strip().splitlines()
            assert len(parts)==1 and not got.stderr and re.fullmatch(r'Score = \d+',parts[0]),(key,label,got)
            seen[dp]=int(parts[0].split()[2])
        assert seen[dp]==row['absolutes'][idx]>0,(key,label,seen[dp],row)
        print(json.dumps(dict(case=key,arm=label,score=seen[dp],sha256=sha,legal=True)))
print('distinct input/output pairs:',len(seen))
