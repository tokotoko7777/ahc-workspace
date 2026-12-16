#!/usr/bin/env python3
"""Extend a frozen pre-holdout manifest with the authentic inputs after PASS; no source edits."""
import argparse,hashlib,json
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('scope','gate','inputs','out'):p.add_argument(k,type=Path)
a=p.parse_args()
g=json.loads(a.gate.read_text());assert g['decision']=='PASS'
x=json.loads(a.scope.read_text())
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
x['tag']='low-mid-q-frozen';x['original_input_manifest']=sha(a.inputs)
x['pre_holdout_manifest']=sha(a.scope);x['acceptance_json']=sha(a.gate)
a.out.write_text(json.dumps(x,indent=2)+'\n')
print(sha(a.out))
