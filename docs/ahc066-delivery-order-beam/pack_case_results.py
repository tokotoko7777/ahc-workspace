#!/usr/bin/env python3
"""Compact checked rows without redistributing the archived contestant matrix."""
import argparse,csv,json,hashlib
from pathlib import Path

def total(rows,score,baseline):
    return sum(1_000_000_000*int(r[baseline])//int(r[score])+
               (2*((1_000_000_000*int(r[baseline]))%int(r[score]))>=int(r[score])) for r in rows)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('audit',type=Path);p.add_argument('dest',type=Path)
    a=p.parse_args();a.dest.mkdir(parents=True,exist_ok=True)
    cmp=list(csv.DictReader((a.audit/'case_comparison.csv').open()))
    v={(r['file'],r['arm']):r for r in csv.DictReader((a.audit/'audited.csv').open())}
    assert len(cmp)==2000 and len(v)==4000
    summary=json.loads((a.audit/'summary.json').read_text())
    assert total(cmp,'old_raw','old_ref')==summary['old_historical_relative']
    assert total(cmp,'new_raw','new_ref')==summary['new_recomputed_relative']
    assert total(cmp,'historical_winner_raw','new_ref')==summary['winner_under_recomputed']
    output=[]
    for r in cmp:
        old=v[r['file'],'baseline_single'];own=v[r['file'],'candidate']
        assert r['input_sha']==old['sha256']==own['sha256']
        assert r['old_raw']==old['score'] and r['new_raw']==own['score']
        assert r['seed']==old['seed']==own['seed']
        q=dict(r)
        for label,x in [('old',old),('new',own)]:
            for k in ('elapsed_ms','output_sha','expanded'):q[label+'_'+k]=x[k]
            assert x['complete']==x['balls']
        q['balls']=own['balls'];q['word']=own['wordA'];q['beams']=own['beams'];q['graphs']=own['graphs']
        output.append(q)
    for i in range(0,len(output),110):
        with (a.dest/f'official_{i//110+1:02d}.csv').open('w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=list(output[0]));w.writeheader();w.writerows(output[i:i+110])
    print(f'{len(output)} case records with exact relative recalculation')
if __name__=='__main__':main()
