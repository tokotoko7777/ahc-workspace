#!/usr/bin/env python3
"""Verify archived benchmark invariants, report paired effects, and flag missing rows."""
import csv, sys, statistics as st
from pathlib import Path

counts={'dev':(8,10),'dev2':(8,3),'dev3':(8,4),'fixed-work':(8,4),
        'holdout':(20,10),'repeat':(8,2),'bare':(8,2),'released':(50,2)}
pairs={'dev':[('old','repeat_1'),('repeat_1','local_2'),('local_2','chain_3'),('chain_3','relay_4'),
              ('relay_4','relay_5'),('relay_4','relay_6'),('relay_6','relay_7'),('chain_3','relay_7')],
       'dev2':[('fast_7','trade_8'),('trade_8','restart_9')],
       'dev3':[('restart_9','rerank_10'),('rerank_10','reuse_11'),('restart_9','reuse_11')],
       'fixed-work':[('old','warm_0'),('slow_3_1550_4800000','fast_3_1550_4800000')],
       'holdout':[('old','repeat_1'),('repeat_1','local_2'),('local_2','chain_3'),
                  ('chain_3','relay_4'),('relay_4','relay_5'),('relay_4','relay_6'),('relay_6','relay_7'),
                  ('chain_3','relay_7'),('chain_3','restart_9'),('relay_7','restart_9'),('restart_9','reuse_11'),
                  ('old','reuse_11'),('repeat_1','reuse_11')],
       'repeat':[('restart_9_1550_0_809731','reuse_11_1550_0_809731')],
       'bare':[('old-plain','plain')],'released':[('old','plain')]}
def total(rows,k):return sum(int(x.get(k) or 0) for x in rows)
def run(paths):
    byseed={};allrows=[];arms={}
    for f in paths:
        name=f.stem; data=list(csv.DictReader(f.open()))
        assert data
        allrows+=data
        ids=sorted({int(x['seed']) for x in data})
        methods=sorted({x['arm'] for x in data})
        if name in counts:assert (len(ids),len(methods))==counts[name],(name,len(ids),len(methods))
        m={}
        print(name)
        for x in data:
            seed=int(x['seed']);a=x['arm'];k=int(x['moves'])
            assert int(x['points'])==int(x['vis'])==16400-k
            assert int(x['commands'])==k+400+2*int(x['puts'])<=16000
            assert int(x['elapsed_us'])<2000000
            assert (seed,a) not in m
            m[seed,a]=x
            assert byseed.setdefault(seed,x['input_sha256'])==x['input_sha256']
        for a in methods:
            rows=[m[s,a] for s in ids]
            arms[name,a]=rows
            print(f" {a}: n={len(rows)} K={total(rows,'moves')} points={total(rows,'points')} mean_us={total(rows,'elapsed_us')/len(rows):.1f} "
                  f"max_us={max(int(x['elapsed_us']) for x in rows)} puts={total(rows,'puts')} steps={total(rows,'steps')} "
                  f"nested={total(rows,'nested')} nested_saved={total(rows,'nested_saved')} reused={total(rows,'reused')} neutral={total(rows,'neutral')}")
            if a.startswith('reuse_'):
                print(f"  proxy_path={total(rows,'base_path')} naive_X={total(rows,'base_cost')} chosen_path={total(rows,'path')} "
                      f"proxy_loss={sum(int(x['path'])>int(x['base_path']) for x in rows)} "
                      f"savings_after_rerank={total(rows,'base_cost')-total(rows,'moves')} "
                      f"strict_rerank={sum(int(x['moves'])<int(x['base_cost']) for x in rows)} "
                      f"samples={total(rows,'samples')} min_steps={min(int(x['steps']) for x in rows)} "
                      f"max_steps={max(int(x['steps']) for x in rows)}")
        for s in ids:
            assert len({m[s,a].get('prefix_hash') for a in methods if m[s,a].get('prefix_hash')})<=1
            if 'chain_3' in methods:
                for a in methods:
                    if a.startswith('relay_'):assert m[s,a]['path_hash']==m[s,'chain_3']['path_hash']
        for a,b in pairs.get(name,[]):
            if a not in methods or b not in methods:continue
            left=arms[name,a];right=arms[name,b]
            if name=='fixed-work':
                assert [x['output_sha256'] for x in left]==[x['output_sha256'] for x in right]
                print(f"  identical {a} -> {b} speed={total(left,'elapsed_us')/total(right,'elapsed_us'):.4f}x")
            diff=[int(x['moves'])-int(y['moves']) for x,y in zip(left,right)]
            print(f" {a} -> {b}: score_delta={sum(diff):+d}, K_saved={100*sum(diff)/total(left,'moves'):+.3f}% "
                  f"{sum(z>0 for z in diff)}W/{diff.count(0)}T/{sum(z<0 for z in diff)}L "
                  f"median={st.median(diff):+g} worst={min(diff):+d}@{ids[diff.index(min(diff))]} best={max(diff):+d}@{ids[diff.index(max(diff))]}")
    assert len(set(byseed.values()))==len(byseed)
    print(f"rows={len(allrows)} distinct_input_hashes={len(byseed)} max_us={max(int(x['elapsed_us']) for x in allrows)}")
    if ('repeat','reuse_11_1550_0_809731') in arms and ('holdout','old') in arms:
        a=arms['holdout','old'][:8];b=arms['repeat','reuse_11_1550_0_809731']
        assert [x['seed'] for x in a]==[x['seed'] for x in b]
        print(f"repeat old_K={total(a,'moves')} alternate_K={total(b,'moves')} wins={sum(int(x['moves'])>int(y['moves']) for x,y in zip(a,b))}")
if __name__=='__main__':run([Path(x) for x in sys.argv[1:]])
