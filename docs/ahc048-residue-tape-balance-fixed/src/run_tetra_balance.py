#!/usr/bin/env python3
"""One pinned, serial experiment. Caller holds the shared benchmark lock."""
import csv, hashlib, subprocess, sys
from pathlib import Path
C = 'mode arm grp proposed both_mix eligible deltas valid_deltas good_pairs accepted total_span group_gain cmye0 cmye1 cost0 cost1 ops pours remaining95 mixed setup_cpu_s loop_cpu_s T D'.split()
B = 'mode q serial T D mixed asked skipped_pure skipped_budget nonstart crossed forced pours left19 ops toggles opens cuts refill lost_vector lost_value feasible_total cmye free_cmye constrained_cmye cost cpu wall rss sentinel'.split()
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def one(cmd, inp, header):
    r = subprocess.run(list(map(str, cmd)), input=inp, capture_output=True, check=True)
    assert len(r.stderr)==0
    ret = [dict(zip(header,x,strict=True)) for x in csv.reader(r.stdout.decode().splitlines(),delimiter='\t')]
    return ret
out=Path(sys.argv[1]);out.mkdir();raw=out/'raw';raw.mkdir()
all_rows=[];bases=[];manifest=[]
for q,source in enumerate(map(Path,sys.argv[2:])):
    for case, meta in enumerate(csv.DictReader((source/'meta.csv').open())):
        base=f'{source.name}.{meta["file"]}';inp=(source/'in'/(meta['file']+'.txt')).read_bytes()
        assert hashlib.sha256(inp).hexdigest()==meta['sha256'] and int(meta['K'])==4
        tmp=raw/f'{base}.base.tsv'
        r,=one(['bin/tetra48_tape','diag',19,0,tmp,len(bases)],inp,B)
        assert r['asked']=='1000' and r['nonstart']=='0'
        bases.append(dict(case=base,sha256=meta['sha256'],seed=meta['seed'],**r))
        for arm in (['adj','nonadj'] if len(bases)%2 else ['nonadj','adj']):
            order=['verify','tree','scan'] if (len(bases)+(arm=='adj'))%2 else ['verify','scan','tree']
            plans=[];histories=[]
            for mode in order:
                path=raw/f'{base}.{arm}.{mode}.tsv';trace=raw/f'{base}.{arm}.{mode}.trace'
                logs=one(['bin/tetra_balance',mode,arm,tmp,path,trace,6000,1 if mode=='verify' else 25],inp,C)
                assert len(logs)==(1 if arm=='adj' else 4)
                items=[dict(case=base,**r) for r in logs]
                all_rows.extend(items)
                plans.append(sha(path));histories.append(sha(trace))
            assert len(set(plans))==1 and len(set(histories))==1
            manifest.append(dict(case=base,arm=arm,base_sha256=sha(tmp),plan_sha256=plans[0],trace_sha256=histories[0]))
        print(base,'finished',flush=True)
for fname, rows in [('stats.tsv',all_rows),('base.tsv',bases),('plans.tsv',manifest)]:
    with (out/fname).open('w') as f:
        w=csv.DictWriter(f,fieldnames=rows[0].keys(),delimiter='\t')
        w.writeheader();w.writerows(rows)
