"""Stock scan equivalence for connected refresh on artificial farms."""
from pathlib import Path
from random import Random
import json,re,subprocess
from replay import replay
rng=Random(13230234)
arms=["orig32","compact16","simd16","audit"]
names="initial season_area trials accepted dp_tried dp_kept connected_start connected_best connected_steps connected_kept connected_up bfs bfs_visits cut_fails dp_calls dp_wins ring_swaps global_cut cut_cache_hits cut_cache_build cut_cache_nodes".split()
equal=0;checks=0;fallback=0;legal=0
for j in range(110):
    h=rng.randint(2,7);w=rng.randint(2,9);t=rng.randint(8,100);a=rng.randrange(h)
    vert=['0'+''.join(rng.choice('01111') for _ in range(w-1)) for _ in range(h-1)]
    hori=['0'*(w-1) for _ in range(h)]
    stock=[]
    for i in range(rng.randint(h*w,h*w*t)):
        s=rng.randint(1,t-1);stock.append(f'{s} {rng.randint(s+1,t)}')
    if j==13:
        # This exceeds the SSE2 narrow-prefix contract and must take
        # portable scalar. It is a synthetic stress, not an official case.
        stock.extend(f'1 {t}' for i in range(32800));fallback+=1
    raw=('\n'.join([f'{t} {h} {w} {a}',*vert,*hori,str(len(stock)),*stock])+'\n').encode()
    first=None
    for arm in arms:
        b=Path('run/v13-phase-stock-'+arm)
        r=subprocess.run([b,'1','-90','-1500'],input=raw,capture_output=True,check=True,timeout=13)
        stats={k.decode():int(v) for k,v in re.findall(rb'([a-z_]+)=(\d+)',r.stderr)}
        score,area,*_=replay(raw,r.stdout);legal+=1
        assert stats['connected_best']==area and stats['connected_steps']==1500
        proof=(r.stdout,[stats[k] for k in names])
        if first is None:first=proof
        else:assert proof==first
        if arm=="audit":checks+=stats["phase_row_checks"]
    equal+=1
assert legal==440 and checks>120000 and equal==110
print(json.dumps(dict(tapes_byte_and_trace_exact=equal,independent_legal=legal,per_dirty_row_scalar_checks=checks,oversize_portable_fallback=fallback)))
