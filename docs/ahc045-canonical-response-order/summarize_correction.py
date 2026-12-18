from pathlib import Path
import json,sys,hashlib
D=Path(sys.argv[1])
C=D/'canonical_order_replay'
def parse(p):return json.loads(p.read_bytes())
def check_case(root,case,phases):
    h=case.get('input_sha') or case.get('input_sha256') or case['sha']
    entry,s,history,file=phases[h]
    r=parse(D/history/(file+'.json'))['arms']['base']
    o=case['canonical_reply']
    assert o['input_sha256']==h==entry['sha256'] and o['original_output_sha256']==r['out_sha256']
    assert o['official_tree_score']==r['score']
    assert len(o['official_response_sha256'])==64
    return dict(case=file,**o)
def refs(p):
    return {r['entry']['sha256']:(r['entry'],r['origin'],r.get('trial',r.get('tape')),r['name']) for r in parse(p)}
sets=[
('triangle_value','KNOWN25_THIN.json','COHORT.json','rows',25),
('subtree_crossover','FIXED_THIN.json','COHORT.json','rows',43),
('leaf_core_transport','LEAF43_THIN.json','EXISTING_COHORT43.json','cases',43),
]
docs={}
for mode,f,co,key,length in sets:
    B=parse(D/mode/f);A=parse(C/mode/f)
    assert len(A[key])==len(B[key])==length
    m=refs(C/mode/co)
    previous=[x.get('case') or x['name']for x in B[key]]
    assert previous==[x.get('case') or x['name']for x in A[key]]
    raw=[check_case(C,entry,m)for entry in A[key]]
    if mode=='triangle_value':
        old=B['aggregate']['all']['full']['costs'];new=A['aggregate']['all']['full']['costs']
        old_rows=[x['all_arms']for x in B[key]];new_rows=[x['all_arms']for x in A[key]]
    elif mode=='subtree_crossover':
        old=B['agg']['all']['costs'];new=A['agg']['all']['costs']
        old_rows=[[x['baseline'],*(a['bound']for a in x['arms'])]for x in B[key]]
        new_rows=[[x['baseline'],*(a['bound']for a in x['arms'])]for x in A[key]]
    else:
        old=B['summary']['all']['costs'];new=A['summary']['all']['costs']
        old_rows=[[x['original_bound'],*(a['true_bound']for a in x['arms'])]for x in B[key]]
        new_rows=[[x['original_bound'],*(a['true_bound']for a in x['arms'])]for x in A[key]]
    docs[mode]=dict(cases=length,old_noncanonical_diagnostic_only=old,
       corrected_canonical_reply_value=new,case_outcomes_changed=sum(a!=b for a,b in zip(old_rows,new_rows,strict=True)),
       received=sum(x['queries']for x in raw),
       differing_response_order=sum(x['old_distance_order_differed']for x in raw),official=raw,
       distinct_tester_hashes=sorted({x['official_tester_sha256']for x in raw}))
m=parse(C/'TERMINAL_CANONICAL_ORDER.json')
assert m['terminal_output_forests_and_32_coordinate_panels_byte_equal'] and m['full_confirmed']==12
seen={}
for mode,q in docs.items():
    for r in q['official']:
        k=(r['input_sha256'],r['queries'])
        if k in seen:
            assert (r['official_response_sha256'],r['original_output_sha256'])==(
                seen[k]['official_response_sha256'],seen[k]['original_output_sha256'])
        seen[k]=r
summary=dict(replays=docs,shared_prefix_metadata=dict(unique_cases_and_prefix=len(seen),
    queries=sum(x['queries']for x in seen.values()),changed_order=sum(x['old_distance_order_differed']for x in seen.values())),
    terminal=m,unopened_fresh_and_formal=True)
(C/'CORRECTIONS_SUMMARY.json').write_text(json.dumps(summary,indent=2)+'\n')
for k,v in docs.items():
    print(k,{a:b for a,b in v.items()if a!='official'})
print('de-duplicated',summary['shared_prefix_metadata'])
