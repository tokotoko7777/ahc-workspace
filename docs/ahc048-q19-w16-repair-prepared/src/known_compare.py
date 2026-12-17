#!/usr/bin/env python3
"""Prepared command; refuses to run the known development set without explicit opt-in."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import sys

CASES=('20-1','20-2','21-0','21-1','21-2')
ARMS=('baseline','static17','w16-pair','w16-triple')
KNOWN_SHAS=Path(__file__).resolve().parents[1]/'results'/'known-five-input-tape-sha256.txt'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--enable-known-five',action='store_true')
    ap.add_argument('--fixed-root',type=Path,required=True,help='directory holding measured/{id}/{input,tape}.txt')
    ap.add_argument('--binary',type=Path,required=True)
    ap.add_argument('--out',type=Path,required=True,help='new directory outside the fixed-root')
    a=ap.parse_args()
    if not a.enable_known_five:
        ap.error('Prepared only. Future authorised run needs --enable-known-five; no inputs have been read.')
    fixed=a.fixed_root.resolve(strict=True)
    exe=a.binary.resolve(strict=True)
    root=a.out.resolve()
    if root==fixed or fixed in root.parents or root in fixed.parents:
        ap.error('--out must be outside frozen input tree, not its ancestor')
    manifest={}
    for line in KNOWN_SHAS.read_text().splitlines():
        s,name=line.split(maxsplit=1)
        manifest[name]=s
    hashes={}
    for i in CASES:
        for f in ('input.txt','tape.txt'):
            name=f'measured/{i}/{f}'
            actual=fixed/name
            if fixed not in actual.resolve(strict=True).parents:
                ap.error(f'fixed input escapes tree: {name}')
            hashes[name]=sha(actual)
            if hashes[name]!=manifest[name]:
                ap.error(f'wrong fixed input or tape SHA: {name}')
    root.mkdir(parents=False,exist_ok=False)
    (root/'run_metadata.json').write_text(json.dumps(dict(
        scope='fixed known-five development only; no ranking, rendering, official scoring or timing',
        arms=ARMS,cases=CASES,input_tape_sha256=hashes,binary_sha256=sha(exe),
        caller='src/known_compare.py',independence='not an unused set'),indent=2)+'\n')
    rows=[];failed=0
    for i in CASES:
        for arm in ARMS:
            out=root/i/arm;out.mkdir(parents=True)
            j=out/'report.json';t=out/'tape.txt'
            with (out/'stdout.raw').open('wb') as stdout, (out/'stderr.raw').open('wb') as stderr:
                r=subprocess.run([str(exe),arm,str(fixed/f'measured/{i}/input.txt'),str(fixed/f'measured/{i}/tape.txt'),
                    '--report',str(j),'--out',str(t),'--allow-known-development'],stdout=stdout,stderr=stderr,
                    check=False)
            dt=dict(case=i,arm=arm,returncode=r.returncode)
            try:
                if r.returncode:raise ValueError('nonzero_child')
                z=json.loads(j.read_text());s=z['result']
                if t.exists()!=z['emitted_tape'] or t.exists()!=z['tape_model_feasible']:
                    raise ValueError('bad_emission_guard')
                dt.update(status=z['status'],model_feasible=z['tape_model_feasible'],
                    P=s['P'],overflow_rows=s['overflow_rows'],V_minus_H=s['V_minus_H'],material=s['material'],
                    error_points=s['error_points'],O_at_20=s['O_at_cap'],T_margin=s['T_margin'],
                    cost_proxy_only=s['math_cost_not_official'],json_sha256=sha(j),
                    tape_sha256=sha(t) if t.exists() else '')
            except (OSError,KeyError,ValueError) as e:
                failed+=1;dt.update(status='harness_failure',details=str(e))
            rows.append(dt)
    keys=list(dict.fromkeys(k for a in rows for k in a))
    with (root/'summary.csv').open('w',newline='') as out:
        w=csv.DictWriter(out,keys);w.writeheader();w.writerows(rows)
    if failed:
        print(f'{failed} harness failures; every arm was attempted: see {root/"summary.csv"}',file=sys.stderr)
        return 2
    return 0
if __name__=='__main__':sys.exit(main())
