"""Post-hoc diagnostics for already frozen plans; never part of selection."""
import collections,json,statistics,sys
from pathlib import Path
p=Path(sys.argv[1])
data=[json.loads(q) for q in Path(sys.argv[2]).read_text().splitlines()]
lookup={(x['case'],x['arm']):x for x in data}
assert len(lookup)==72
numbers={}
for g in ('natural','stress'):
    period=collections.Counter();other=collections.Counter()
    count={'periodic':[],'other':[]};sign={}
    fft=collections.Counter()
    maxclip=0
    for f in sorted(p.glob(g+'-*.json')):
        case=f.stem;x=json.loads(f.read_text())
        assert len(x['periodic'])==len(x['other'])==3
        for mask in x['periodic']:period[str(mask['label'][3])]+=1
        for mask in x['other']:other[str(mask['label'][0])]+=1
        for a in ('periodic','other'):
            r=lookup[(case,a)]
            count[a].append(r['ceil_unique_positions'])
            b=r['backend']
            for k in ('fft_layers','direct_layers','fallback_replies'):fft[k]+=b[k]
            maxclip=max(maxclip,b['max_clipped'])
    numbers[g]={'periods':dict(period),'other_kind':dict(other),'fraction_distinct_position_signatures':{a:statistics.mean(v) for a,v in count.items()},'backward_layers':dict(fft),'max_clipped_negative':maxclip}
print(json.dumps(numbers,indent=2,sort_keys=True))
