#!/usr/bin/env python3
"""Predeclared criteria. Nothing in this module chooses a source or changes a binary."""
from pathlib import Path
import csv,sys,json,statistics,hashlib,itertools
from summary import collect,compare,data
root=Path(__file__).resolve().parent.parent
splits={x:b[0] for x,b in json.loads((root/'dev/spec.json').read_text()).items() if x.startswith('hold_')}
arms=['old_audit','fast','speed','nominee','match','full']
primary='nominee'
controls=['old_audit','fast','speed','match']
def rows(split):
    obs=collect([root/'results'/('gate-'+split+'.csv')])
    assert len(obs)==splits[split]
    manifest=json.loads((root/'dev'/split/'manifest.json').read_text())['rows']
    for q in manifest:
        v=obs[q['seed']]
        assert set(v)==set(arms)
        for a,r in v.items():
            assert r['input_sha']==q['sha256'] and int(r['score'])>0 and float(r['wall'])<2.0
            assert int(r['cover'])==q['cover'] and int(r['scope'])==int(q['cover']>=400)
            assert int(r['queries'])<=400 and int(r['eligible_small'])==int(r['exact_small'])+int(r['subset_small'])
        u,vv=v['nominee'],v['match']
        assert (u['early'],u['early_hash'])==(vv['early'],vv['early_hash'])
    return [obs[r['seed']] for r in manifest]
def streak(z,control,amount):
    return max([0]+[len(list(g)) for lose,g in itertools.groupby(int(v[primary]['score'])>int(v[control]['score'])*(1+amount/100) for v in z) if lose])
def stats(z):
    if not z:return dict(n=0)
    base={}
    for a in arms:
        if a==primary:continue
        base[a]={f:compare(z,primary,a,f) for f in ['score','initial','final_mst']}
        base[a]['longest_loss_run']=streak(z,a,0)
        base[a]['longest_3pct_loss_run']=streak(z,a,3)
        base[a]['longest_5pct_loss_run']=streak(z,a,5)
    return dict(n=len(z),vs=base,arms={a:data(z,a) for a in arms},max_delay=max(float(r['wall'])-float(r['solver_cpu']) for v in z for r in v.values()))
def band(z,cond):
    return [v for v in z if cond(int(v[primary]['m']),int(v[primary]['l']),int(v[primary]['cover']),int(v['old_audit']['early']))]
def main():
    batches={s:rows(s) for s in splits}
    flat=[v for z in batches.values() for v in z]
    nat=batches['hold_natural'];stress=flat[len(nat):]
    assert len(flat)==112 and len(nat)==60 and len({v[primary]['seed'] for v in flat})==len(flat)
    bands={'M1-49':lambda m,l,c,e:m<50,'M50-149':lambda m,l,c,e:50<=m<150,'M150-299':lambda m,l,c,e:150<=m<300,'M300-400':lambda m,l,c,e:m>=300,
           'L3-6':lambda m,l,c,e:l<=6,'L7-10':lambda m,l,c,e:7<=l<=10,'L11-15':lambda m,l,c,e:l>=11,
           'eligible':lambda m,l,c,e:c>=400,'extended':lambda m,l,c,e:c<400 and l>=7,'inactive':lambda m,l,c,e:c<400 and l<7,
           'diagnostic_prior_zero':lambda m,l,c,e:c>=400 and not e,'diagnostic_prior_positive':lambda m,l,c,e:c>=400 and e>0}
    grouped=dict(all=flat,stress=stress,**batches)
    for name,fn in bands.items():
        grouped['natural_'+name]=band(nat,fn)
        grouped['all_'+name]=band(flat,fn)
    reports={k:stats(z) for k,z in grouped.items()}
    checks={}
    for a in controls:
        sr=reports['hold_natural']['vs'][a];d=sr['score']
        target={'old_audit':1.0,'fast':.5,'speed':.5,'match':.5}[a]
        checks['natural_vs_'+a]=d['p']<=-target and d['W']>d['L'] and d['drop_win']<0
        checks['stress_vs_'+a]=reports['stress']['vs'][a]['score']['p']<0
        checks['eligible_vs_'+a]=reports['all_eligible']['vs'][a]['score']['p']<0
    for a in ['old_audit','match']:
        checks['initial_eligible_vs_'+a]=reports['all_eligible']['vs'][a]['initial']['p']<=-1
    checks['broad_noninferior']=reports['all']['vs']['full']['score']['p']<=.75
    checks['severe_loss']=reports['hold_natural']['vs']['old_audit']['score']['worst']<=8
    checks['successive_losses']=reports['hold_natural']['vs']['old_audit']['longest_3pct_loss_run']<3
    for k in splits:
        if k!='hold_natural':
            checks[k+'_risk']=reports[k]['vs']['old_audit']['score']['p']<=1.5
    checks['wall']=reports['all']['arms'][primary]['wall']['max']<=1.88
    checks['exposure']=reports['all']['vs']['match']['score']['same_early']==len(flat)
    checks['public_response']=sum(int(v[primary]['early'])>0 for v in flat if int(v[primary]['scope']))>=.95*reports['all_eligible']['n']
    result=dict(passed=all(checks.values()),checks=checks,groups=reports)
    (root/'results'/'gate-result.json').write_text(json.dumps(result,indent=1)+'\n')
    print('PASSED' if result['passed'] else 'REJECTED',[k for k,v in checks.items() if not v])
    for k in ['hold_natural','stress','all_eligible','all_extended','all_inactive','all_diagnostic_prior_zero']:
        r=reports[k]
        if not r['n']:continue
        print(k,r['n'],[(a,round(s['score']['p'],3),s['score']['W'],s['score']['T'],s['score']['L']) for a,s in r['vs'].items()])
    if not result['passed']:sys.exit(1)
if __name__=='__main__':main()
