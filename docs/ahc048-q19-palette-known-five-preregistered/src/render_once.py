#!/usr/bin/env python3
"""One already selected tape, unchanged q19/pool20 semantics. Called only by the fixed protocol."""
import argparse
import importlib
import json
import os
from pathlib import Path
import sys

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for a in ('pool-root','input','tape','out'):p.add_argument('--'+a,type=Path,required=True)
    a=p.parse_args()
    if os.environ.get('AHC048_FIXED_PALETTE_RENDER_CHILD')!='approved-once':
        p.error('child invocation requires active fixed experiment')
    ps=a.pool_root.resolve(strict=True)
    sys.path.insert(0,str(ps))
    e=importlib.import_module('study_pool_q19')
    if (Path(e.__file__).resolve()!=ps/'study_pool_q19.py' or
            a.out.exists() or a.out.is_symlink()):
        raise ValueError('not the frozen renderer or unsafe output path')
    n,k,h,T,D,q,seq,_,_=e.read_case(a.input.read_bytes(),a.tape.read_bytes())
    if not (n==20 and k in (19,20) and h==1000 and q==19):
        raise ValueError('different experiment')
    pool=e.plan(q,k,seq)
    g,paths=e.geometry_one(n,q)
    if len(paths)!=20 or pool['peak']>20:raise ValueError('pool20 capacity')
    pred=e.predicted(q,h,pool,[None]*20)
    if pred['O']>T:raise ValueError('turn limit')
    text,cmd,_=e.render(n,q,seq,pool,[None]*20,g,paths)
    if len(cmd)!=pred['O']:raise ValueError('changed renderer turn model')
    with a.out.open('x')as f:f.write(text)
    print(json.dumps(dict(q=q,K=k,H=h,T=T,D=D,peak=pool['peak'],
                          V=pool['V'],ending_q_units=pool['rem_units'],O=pred['O'],
                          planned=True)))
if __name__=='__main__':main()
