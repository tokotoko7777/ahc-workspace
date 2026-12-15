#!/usr/bin/env python3
import csv
import itertools
import statistics
import sys
from collections import defaultdict
from pathlib import Path

def main(paths):
    for path in paths:
        print(Path(path).name)
        cohorts=defaultdict(dict)
        refs={}
        with open(path) as f:
            for r in csv.DictReader(f):
                key=int(r['case'])
                assert not (key in cohorts[r['arm']])
                cohorts[r['arm']][key]=r
                if key in refs:
                    assert refs[key]==(r['seed'],r['sha256'])
                refs[key]=(r['seed'],r['sha256'])
        ids=sorted(refs)
        assert all(sorted(d)==ids for d in cohorts.values())
        known={}
        for arm, rows in cohorts.items():
            data=list(rows.values())
            score=sum(int(r['score']) for r in data)
            apples=sum(int(r['apples']) for r in data)
            runtime=max(float(r['seconds']) for r in data)
            counts={k:sorted(set(r.get(k) for r in data)) for k in ('prefix','continued')}
            metrics={k:sum(int(r.get(k,0) or 0) for r in data) for k in
                     ('trials','changed','legal','macro','macro_legal','macro_accepted','macro_best','removed','transferred','transfer_tests','off_pre','off_final')}
            known[arm]=(score,apples)
            print(f'{arm}: {len(data)} score={score} apples={apples} max_s={runtime:.6f} {counts}')
            if any(metrics.values()):print(' ',metrics)
        matched=[x for x in ('old_block','one','coupled','cross','old_continued') if x in cohorts]
        if len(matched)>1:
            match=sum(len(set(cohorts[arm][case]['warm_hash'] for arm in matched))==1 for case in ids)
            print('common_warm=',match,'/',len(ids),'arms=',matched)
        for ctrl,cand in itertools.combinations(cohorts,2):
            dif=[];rat=[]
            for i in ids:
                a,b=cohorts[ctrl][i],cohorts[cand][i]
                dif.append(int(b['score'])-int(a['score']))
                rat.append(int(b['apples'])/int(a['apples']))
            w=sum(a>0 for a in dif);l=sum(a<0 for a in dif)
            idx=dif.index(min(dif))
            print(f'{ctrl} -> {cand}: {sum(dif):+} ({w}W {len(dif)-w-l}T {l}L) median={statistics.median(dif):+g} worst={min(dif):+} case={ids[idx]} apple_min_ratio={min(rat):.6f}')
        print()
if __name__=='__main__':
    main(sys.argv[1:])
