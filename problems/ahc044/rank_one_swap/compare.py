#!/usr/bin/env python3
import collections,csv,pathlib,statistics,sys
base=pathlib.Path(sys.argv[1])
for group in ['dev','holdout','bare']:
    p=base/group/'results.csv'
    if not p.exists():p=base/(group+'.csv')
    if not p.exists():continue
    arms=collections.defaultdict(dict)
    for r in csv.DictReader(p.open()):
        assert int(r['score'])+int(r['error'])==1000000
        arms[r['arm']][r['seed']]=r
    print(group)
    for k,q in arms.items():
        total=lambda x:sum(int(r.get(x) or 0) for r in q.values())
        print(k,len(q),"error",total('error'),"score",total('score'),
            f"max {max(float(r['wall']) for r in q.values()):.6f}s",
            "warm",total('common'),"sim",total('sim'),"swapped sims",total('sim_swap'),
            "accepted",total('accepted'),"acceptedSwap",total('accepted_swap'),
            "acceptedA",total('accepted_a'),"disc",total('disconnected'))
    for a,b in [('dev_free','dev_both'),('dev_free','dev_swaps'),('dev_both','dev_swaps'),
                ('free','both'),('free','swaps'),('both','swaps'),('bare_free','bare_swaps'),('bare_both','bare_swaps')]:
        if a not in arms or b not in arms:continue
        x,y=arms[a],arms[b]
        if x.keys()!=y.keys():continue
        q=[]
        for s in x:
            assert x[s]['input_sha']==y[s]['input_sha']
            if x[s]['common_hash'] and y[s]['common_hash']:
                assert x[s]['common_hash']==y[s]['common_hash']
            q.append((s,int(x[s]['error']),int(y[s]['error'])))
        w=sum(v<u for s,u,v in q);t=sum(v==u for s,u,v in q)
        raw=sum(v-u for s,u,v in q)
        f=sum(u for s,u,v in q)
        worst=max((v/max(1,u),s,u,v) for s,u,v in q)
        print(f'{a}->{b}: {f}->{f+raw} ({raw:+}, {100*raw/f:+.5f}%) W/T/L {w}/{t}/{len(q)-w-t}; max error ratio {worst}; median delta {statistics.median(v-u for s,u,v in q)}')
    print()
p=base/'fixed_speed.csv'
if p.exists():
    a=collections.defaultdict(dict)
    for r in csv.DictReader(p.open()):a[r['file']][r['mode']]=r
    for r in a.values():
        for k in ('hash','trials'):assert r['serial'][k]==r['batch'][k]
    s=sum(float(r['serial']['seconds']) for r in a.values());b=sum(float(r['batch']['seconds']) for r in a.values())
    print(f'fixed pipeline {len(a)} boards and {sum(int(r["serial"]["trials"]) for r in a.values())} exact sims {s:.6f}->{b:.6f}s, {s/b:.3f}x')
