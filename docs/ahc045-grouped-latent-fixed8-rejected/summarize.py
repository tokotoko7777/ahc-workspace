from pathlib import Path
import json,statistics
here=Path(__file__).resolve().parent
A=here/'authentic'
P=here/'grouped_artificial'
S=here/'sparse_artificial'
aud=json.loads((A/'AUDIT.json').read_text())
iso=json.loads((A/'ISOLATED_PROFILE.json').read_text())
assert aud['selected']==8 and len(iso['cases'])==8
pri=json.loads((A/'PROFILE_0.json').read_text())
assert pri['selected']==1
single=pri['results'][0]['modes']
both=[]
for raw,data in zip(aud['results'],iso['cases'],strict=True):
    a,b=raw['modes'];assert a==b
    assert data['name']==raw['name'] and data['compared_queries']==a['queries']
    assert data['work'] in [r[1:] for r in a['work']] and data['work'][-2]==0
    # ISO timed medians are numerical summaries of authenticated archived work.
    def med_profile(mode,k):
        c=[r[k] for t in data['rounds'] for r in t['arms'] if r['mode']==mode]
        return statistics.median(c)
    old=med_profile(0,'fit_cpu_s')
    new=med_profile(1,'fit_cpu_s')
    assert old==data['fit_cpu_old'] and new==data['fit_cpu_new']
    both.append(dict(name=data['name'],queries=a['queries'],roads=a['case_value'],
                     all_solver_questions_byte_sha=a['out_sha'],forest_sha=a['forest_sha'],
                     official_reply_sha=a['official_receipt_sha'],ordinal_relations_sha=data['orders_sha'],
                     isolated_exact_sha=data['isolated_result_sha'],
                     latent_edges=data['work'][1],latent_comparisons=data['work'][2],work=data['work'][3:5],
                     old=old,new=new,delta_pct=100*(new/old-1),AA_max_s=data['max_AA_s'],
                     longest_triplet_wall_s=max(r['lock_s'] for r in data['rounds'])))
def simple(x):
    o=sum(r['old'] for r in x);n=sum(r['new'] for r in x)
    return dict(scopes=len(x),old_s=o,new_s=n,delta_pct=100*(n/o-1),
                speed_wtl=[sum(r['new']<r['old'] for r in x),sum(r['new']==r['old'] for r in x),
                           sum(r['new']>r['old'] for r in x)],
                max_AA_s=max(r['AA_max_s'] for r in x),max_lock_s=max(r['longest_triplet_wall_s'] for r in x))
def artificial(folder,file,arm):
    a={};idx=-1
    for ln in (folder/file).read_text().splitlines():
        if ln.startswith('scene '):
            idx=int(ln.split()[1]);a[idx]={}
        elif ln.startswith('arm '):
            j,ns=map(int,ln.split()[1:3]);a[idx][j]=ns
    assert len(a)==16 and all(0 in x and arm in x for x in a.values())
    b=[(x[0],x[arm]) for x in a.values()]
    old=sum(x[0] for x in b);new=sum(x[1] for x in b)
    return dict(scopes=len(b),old_s=old/1e9,new_s=new/1e9,delta_pct=100*(new/old-1),
                speed_wtl=[sum(y<x for x,y in b),sum(y==x for x,y in b),sum(y>x for x,y in b)],
                worst_delta_pct=max(100*(y/x-1) for x,y in b))
out=dict(not_adopted=True,official_or_unused_opened=False,cases=both,gauntlet={})
out['gauntlet']=dict(whole_functional_cases=8,archived_q_exact=sum(r['queries'] for r in both),
                     one_whole_process_profile=dict(stopped=True,
                         total_wall_s=sum(a['fixed_harness_wall'] for a in single),
                         scope_only='the study solver std::clock inside three latent blocks',
                         summed_latent_s=[sum(z[1]/z[2] for z in a['stage_profile']) for a in single]),
                     existing_only_isolated=dict(all=simple(both),low_L=simple(both[:4]),high_L=simple(both[4:])),
                     artificial=dict(eager_vs_active_original=artificial(P,'ORIGINAL.txt',4),
                         eager_vs_active_independent=artificial(P,'INDEPENDENT.txt',4),
                         eager_vs_sparse16=artificial(S,'OUT.txt',2)))
print(json.dumps(out,indent=2,sort_keys=True))
