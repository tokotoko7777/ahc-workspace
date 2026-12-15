#!/usr/bin/env python3
"""Check full-case strict paired benchmarks and summarize sampled dispatches."""
import csv,statistics,sys
from pathlib import Path

def analyze(f):
    rows=list(csv.DictReader(f.open()))
    arms=sorted({r['arm'] for r in rows});seeds=sorted({int(r['seed']) for r in rows})
    assert len(rows)==len(arms)*len(seeds) and len(rows)>0
    at={(r['arm'],int(r['seed'])):r for r in rows}
    hashes={};print(f.stem)
    for r in rows:
        assert int(r['elapsed_us'])<2000000 and int(r['commands'])<=10000
        assert int(r['commands'])==10000 or r['arm'] in ('rep_5','flip_6','plain')
        k=int(r['seed']);v=r['input_sha256'];assert hashes.setdefault(k,v)==v
    assert len(set(hashes.values()))==len(hashes)
    metrics=['applied','flip_arms','vetoes','extra_flips','runs','used_look','flips','commands']
    cases={}
    for a in arms:
        s=[at[a,k] for k in seeds]
        cases[a]=[int(r['score']) for r in s]
        times=[int(r['elapsed_us']) for r in s]
        print(f" {a}: n={len(s)} points={sum(cases[a])} median_us={statistics.median(times):g} max_us={max(times)}",
              ' '.join(f"{c}={sum(int(r.get(c) or '0') for r in s)}" for c in metrics))
    for k in seeds:
        c=[at[a,k] for a in arms]
        assert len({r['initial'] for r in c})==1
        assert len({r['warm_hash'] for r in c if r.get('warm_hash')})<=1
        baseline=[r['output_sha256'] for r in c if r['arm'] in ('old','legacy_0','diag_scan','plain')]
        assert len(set(baseline))<=1
    for a,b in [('old',x) for x in arms if x not in ('old','legacy_0','diag_scan','plain')]+[
                ('legacy_0','veto_2'),('legacy_0.500901','veto_2.500901'),('rep_5','flip_6')]:
        if a not in cases or b not in cases:continue
        diff=[y-x for x,y in zip(cases[a],cases[b])]
        print(f" {a} -> {b}: delta={sum(diff):+d} {sum(d>0 for d in diff)}W/{diff.count(0)}T/{sum(d<0 for d in diff)}L "
              f"median={statistics.median(diff):+g} worst={min(diff):+d}@{seeds[diff.index(min(diff))]} "
              f"best={max(diff):+d}@{seeds[diff.index(max(diff))]}")
    return len(rows),hashes,max(int(r['elapsed_us']) for r in rows)

def diagnosis(f,out):
    rows=list(csv.DictReader(f.open()))
    bycase={};allc=[]
    for raw in rows:
        r={a:int(b) for a,b in raw.items()}
        p=r['exact_proof'];m=r['exact_min'];cap=r['steps']
        assert p and r['plain_proof']
        assert m==r['plain_min'] and r['exact_mask']==r['plain_mask']
        assert r['frozen_min']>cap or m<=r['frozen_min']
        c=dict(states_sampled=1,searchable=m<=cap,no_path=m>cap,established=p,cutoff=r['frozen_cap'],width_pruned=r['frozen_drop']>0,
               any_fixed_miss=m<=cap and m<r['frozen_min'],miss_wide=m<=cap and m<r['wide_min'],
               chosen_longer=m<=cap and m==r['frozen_min'] and m<r['frozen_cost'] and r['frozen_novel'],
               stall_help=m<=cap and not r['frozen_novel'],late=int(r['t']>=7500),flip_allowed=r['adaptive'],
               chosen_flip=r['flipped'],saves_flip=r['flipped'] and r['novel'] and r['cost']<m,
               necessary_flip=r['flipped'] and r['novel'] and m>cap,oracle_checks=r['exact_edges'],uncompressed_checks=r['plain_edges'],
               frozen_checks=r['frozen_edges'],wide_checks=r['wide_edges'],jump=r['shortcut'])
        bycase.setdefault(r['seed'],[]).append(c);allc.append(c)
    def sumc(x):return {k:sum(z[k] for z in x) for k in x[0]}
    if out:
        with out.open('w') as output:
            w=csv.DictWriter(output,fieldnames=['seed',*allc[0]],lineterminator='\n');w.writeheader()
            for seed,bag in sorted(bycase.items()):w.writerow(dict(seed=seed,**sumc(bag)))
    print('diagnostic',f.stem,len(bycase),sumc(allc))
    return len(rows)
if __name__=='__main__':
    if sys.argv[1]=='--diag':
        diagnosis(Path(sys.argv[2]),Path(sys.argv[3]))
    else:
        n=0;allhash={};max_us=0
        for f in sys.argv[1:]:
            c,h,m=analyze(Path(f));n+=c;max_us=max(max_us,m)
            for k,v in h.items():assert allhash.setdefault(k,v)==v
        print(f"verified_outputs={n} distinct_input_hashes={len(set(allhash.values()))} max_us={max_us}")
