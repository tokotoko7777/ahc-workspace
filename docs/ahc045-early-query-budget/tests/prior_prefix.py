"""Post-score comparison only: no production input is read by the proposal mechanism.
Create compact annotations from previous tester diagnostics, or verify from the compact annotations alone.
"""
from pathlib import Path
import csv,hashlib,itertools,json,argparse,statistics,math
p=argparse.ArgumentParser()
p.add_argument('audit',type=Path)
p.add_argument('--prior-rows',type=Path)
a=p.parse_args()
def read(base,pat):
    z={}
    for f in sorted(base.glob(pat)):
        for r in csv.DictReader(f.open()):
            assert r['file'] not in z
            z[r['file']]=r
    assert len(z)==3000
    return z
scores=read(a.audit,'cases-*.csv');active=read(a.audit,'diag-*.csv')
lookup=a.audit/'prior-prefix.csv'
if a.prior_rows:
    assert not lookup.exists()
    hist=read(a.prior_rows,'formal-*.csv')
    with lookup.open('x') as fp:
        w=csv.writer(fp,lineterminator='\n')
        w.writerow(['file','cover','old_questions','old_early_us'])
        for name in sorted(hist):
            r=hist[name];s=scores[name]
            assert r['input_sha']==s['input_sha'] and r['score']==s['incumbent']
            assert r['queries']==active[name]['old_q'] and r['arm']=='candidate'
            meta={y.split()[0]:y.split()[1:] for y in r['diag'].split('; ') if y.startswith(('IRSCOPE ','IREARLY '))}
            cover,applied=map(int,meta['IRSCOPE']);assert bool(applied)==(cover>=400)==('IREARLY' in meta)
            count,*_,us=map(int,meta.get('IREARLY','0 0'.split()))
            w.writerow([name,cover,count,us])
prior=read(a.audit,'prior-prefix.csv')
groups={k:[] for k in ['all','eligible','diagnostic_old_zero','diagnostic_old_positive','extended','inactive','cap_hit','cut_short','no_early_despite_public','new_query_count_lower']}
for k,r in sorted(active.items()):
    old=prior[k]
    cover=int(r['cover']);assert int(old['cover'])==cover
    l=int(r['l'])
    q={name:int(r[name]) for name in ['old','new','m','l','early','cap','active','queries','old_q','points','prep_us','first_us','last_us']}
    q.update(file=k,old_early=int(old['old_questions']),old_time_us=int(old['old_early_us']))
    assert int(scores[k]['incumbent'])==q['old'] and int(scores[k]['candidate'])==q['new']
    assert bool(q['old_time_us'])==(cover>=400)
    groups['all'].append(q)
    if cover>=400:
        groups['eligible'].append(q)
        groups['diagnostic_old_positive' if q['old_early'] else 'diagnostic_old_zero'].append(q)
    else:groups['extended' if l>=7 else 'inactive'].append(q)
    if q['cap']>0:groups['cap_hit' if q['early']==q['cap'] else 'cut_short'].append(q)
    if (l>=7 or cover>=400) and not q['early']:groups['no_early_despite_public'].append(q)
    if q['queries']<q['old_q']:groups['new_query_count_lower'].append(q)
assert len(groups['diagnostic_old_zero'])==641 and len(groups['eligible'])==1150
assert sum(q['old_early'] for q in groups['all'])==17856
def monotone(g):
    def streak(z):
        return max([0]+[len(list(t)) for b,t in itertools.groupby(z) if b])
    return dict(longest_loss_run=streak(q['new']>q['old'] for q in g),
                longest_over3pct_run=streak(100*q['new']>103*q['old'] for q in g))
def info(z):
    if not z:return dict(n=0)
    def S(k):return sum(v[k] for v in z)
    n=len(z);O=S('old');C=S('new')
    worse=max(z,key=lambda v:v['new']/v['old'])
    best=min(z,key=lambda v:v['new']/v['old'])
    out=dict(n=n,old=O,new=C,change_pct=100*(C-O)/O,points_delta=S('points'),
             W=sum(v['new']<v['old'] for v in z),T=sum(v['new']==v['old'] for v in z),L=sum(v['new']>v['old'] for v in z),
             old_early=S('old_early'),new_early=S('early'),old_q=S('old_q'),new_q=S('queries'),same_q=sum(v['queries']==v['old_q'] for v in z),
             issued=sum(v['early']>0 for v in z),worst=worse,best=best)
    for field in ('old_time_us','first_us','last_us','active','prep_us'):
        vals=sorted(v[field] for v in z if v[field]>0)
        if vals:out[field]=dict(n=len(vals),median=statistics.median(vals),p95=vals[math.ceil(len(vals)*.95)-1],max=max(vals))
    return out
data={k:info(g) for k,g in groups.items()};data['all'].update(monotone(groups['all']))
data['source']='Official dialogue stderr diagnostics from the previous 132-equivalent run; compact public fields only. Timing subgroups are descriptive.'
previous=a.audit/'prior-prefix.json'
text=json.dumps(data,indent=1)+'\n'
if previous.exists():assert previous.read_text()==text
else:previous.write_text(text)
for k in groups:
    v=data[k];print(k,v['n'],f"{v.get('change_pct',0):+.3f}%",v.get('W'),v.get('T'),v.get('L'),v.get('issued'),v.get('points_delta'))
