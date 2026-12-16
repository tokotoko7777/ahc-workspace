#!/usr/bin/env python3
import argparse
from pathlib import Path
from rankfast import add
p=argparse.ArgumentParser();p.add_argument('output',type=Path);p.add_argument('--shadow',action='store_true');a=p.parse_args()
r=Path(__file__).resolve().parent
s=(r/'parents/incumbent.cpp').read_text()
a.output.write_text(f'#define J25_RANKFAST_CHECK {int(a.shadow)}\n'+add(s,r))
