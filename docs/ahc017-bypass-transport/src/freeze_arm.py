#!/usr/bin/env python3
"""Make an ordinary GNU C++23 single file from an explicitly recorded research arm."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('source',type=Path)
p.add_argument('result',type=Path)
p.add_argument('defines',nargs='*')
a=p.parse_args()
prefix=[]
for arg in a.defines:
    k,v=arg.split('=',1)
    if not k.startswith('AHC017_') or not(k.replace('_','').isalnum() and v.isdecimal()):
        p.error('expected AHC017_OPTION=positive integer or zero')
    prefix.append(f'#define {k} {v}\n')
a.result.write_text(''.join(prefix)+a.source.read_text())
