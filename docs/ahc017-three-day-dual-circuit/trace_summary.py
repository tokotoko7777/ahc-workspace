import csv,json,sys
from collections import defaultdict
from pathlib import Path
raw=Path(sys.argv[1]); output=Path(sys.argv[2])
data=defaultdict(list)
for r in csv.DictReader(raw.open()):data[r['arm']].append(r)
out={}
for arm, rows in data.items():
    def summarize(seq):
        truth=[int(r['full_delta']) for r in seq]
        estimates=[int(r['train_delta']) for r in seq]
        other=[int(r['extra12_delta'])*int(r['N'])/12 for r in seq]
        assert all(q<0 for q in estimates)
        weights=[a+b for a,b in zip(estimates,other)]
        return dict(traced=len(seq),true_wtl=[sum(q<0 for q in truth),sum(q==0 for q in truth),sum(q>0 for q in truth)],
             true_delta=sum(truth),expected_delta=sum(estimates),
             extra_screen_dropped=sum(q>=0 for q in weights),
             extra_screen_dropped_bad=sum(q>=0 and t>0 for q,t in zip(weights,truth)),
             extra_screen_dropped_good=sum(q>=0 and t<0 for q,t in zip(weights,truth)),
             extra_screen_retained_delta=sum(t for q,t in zip(weights,truth) if q<0))
    out[arm]={'all':summarize(rows),'3_changes':summarize([r for r in rows if r['days_changed']=='3'])}
output.write_text(json.dumps(out,indent=2)+'\n')
