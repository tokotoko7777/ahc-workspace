#!/usr/bin/env python3
import argparse
from pathlib import Path
import rankfast,proof_index_edit
p=argparse.ArgumentParser()
p.add_argument('output',type=Path)
p.add_argument('mode',type=int,choices=(1,2,3,4))
p.add_argument('--shadow',action='store_true')
p.add_argument('--rankfast',action='store_true')
a=p.parse_args()
r=Path(__file__).resolve().parent
s=(r/'parents/incumbent.cpp').read_text()
if a.rankfast:s=rankfast.add(s,r)
s=proof_index_edit.add(s,r)
a.output.write_text(f'#define J25_PROOFINDEX {a.mode}\n#define J25_PROOFINDEX_CHECK {int(a.shadow)}\n#define J25_RANKFAST_CHECK {int(a.shadow)}\n'+s)
