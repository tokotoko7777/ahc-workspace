import argparse,csv,hashlib,json,math,time
from pathlib import Path
from fractions import Fraction
from certificate import Cap,Work,prepare,denominator,restricted,count_group,required,inclusion,count_or,count_dfs,parse,brute

def at(F,D,k,j):
    obs=dict(D[:k]);h=prepare(F,obs)
    w=Work(120000)
    row=dict(tape=j['tape'],N=j['N'],M=j['M'],depth=k,raw_product=math.prod(map(len,F)),
             propagated_product=math.prod(map(len,h.fields)),hard_factors=len(h.groups))
    try:d,x=denominator(h,w)
    except Cap:return dict(row,status='den-cap',common_work=w.used)
    row.update(den=d,S=hex(x),support_cells=x.bit_count(),common_work=w.used,small_terminal=d<=160,full_world_cap=d<=108000)
    w=Work(24000)
    try:
        H=restricted(h,~x,w);qs=[count_group(g,w)[0] for g in H.groups];p=math.prod(qs)
    except Cap:return dict(row,status='outside-cap',outside_work=w.used)
    assert 0<p<=d,('feasible candidate must have some mass',d,p)
    R=required(H,x);r0=required(H,x,False)
    wA=Work(24000);wB=Work(24000);wC=Work(24000)
    a,b,seq,level=inclusion(H,p,R,wA,3,qs)
    c,e=count_or(H,p,R,wB)
    f,g=count_dfs(H,p,R,wC)
    assert 0<=a<=b<=p and 0<=c<=e<=p and 0<=f<=g<=p
    assert max(a,c,f)<=min(b,e,g),'sound ranges must overlap'
    t=None;classes=None;opt=None
    if row['propagated_product']<=90000:
        dd,pp,t,V=brute(h.fields,obs,x);classes=len(V);opt=max(V.values())
        assert dd==d and pp==p
        assert a<=t<=b and c<=t<=e and f<=t<=g
    trigger=(d>160 and 0<a<d and 4*a>=3*d and 4*(b-a)<=d and a>max(c,f))
    return dict(row,status='ok',outside=p,outside_work=w.used,needed=len(R),needed_before_dominance=len(r0),
                lower_A=a,upper_A=b,lower_B=c,upper_B=e,lower_C=f,upper_C=g,
                complete_k=level,partial_sum=seq,work_A=wA.used,work_B=wB.used,work_C=wC.used,
                truth=t,classes=classes,oracle_mode_count=opt,trigger=trigger)

def main():
    r=argparse.ArgumentParser()
    r.add_argument('frozen',type=Path);r.add_argument('out',type=Path)
    a=r.parse_args();a.out.mkdir(exist_ok=False)
    book=json.loads((a.frozen/'manifest.json').read_bytes());data=[]
    before=time.process_time()
    with (a.out/'prefixes.jsonl').open('w') as f:
        for case in book:
            raw=(a.frozen/(case['tape']+'.pub')).read_bytes()
            assert hashlib.sha256(raw).hexdigest()==case['hard_sha256']
            F,D,n,m,e=parse(raw)
            assert len(D)==case['hard_digs']
            for k in case['depths']:
                z=at(F,D,k,case)
                f.write(json.dumps(z,separators=(',',':'))+'\n');data.append(z)
    ok=[r for r in data if r['status']=='ok']
    elig=[r for r in ok if not r['small_terminal']]
    counted_big=[r for r in data if r.get('den',0)>160]
    large=[r for r in ok if not r['full_world_cap']]
    widths=lambda p,u,v: sum((Fraction(r[v]-r[u],r['den']) for r in p),Fraction(0,1))
    fact=lambda p:sum(r['lower_A']>r['lower_B'] and r['lower_A']>r['lower_C'] for r in p)
    reach=lambda p:sum(4*r['lower_A']>=3*r['den'] and r['lower_A']!=r['den'] for r in p)
    near=lambda p:sum(4*r['oracle_mode_count']>=3*r['den'] for r in p if r['oracle_mode_count'] is not None)
    cand=lambda p:sum(4*r['truth']>=3*r['den'] for r in p if r['truth'] is not None)
    known=[x for x in ok if x['truth'] is not None]
    tr=[x for x in ok if x['trigger']]
    s=dict(prefixes=len(data),completed=len(ok),den_cap=sum(r['status']=='den-cap' for r in data),
      outside_cap=sum(r['status']=='outside-cap' for r in data),exact_ref=len(known),
      available_worlds_above_160=len(counted_big),completed_worlds_above_160=len(elig),worlds_above_108000=len(large),
      degree_counts={k:sum(r['complete_k']==k for r in ok) for k in range(4)},
      A_beats_both_lower_ge_161=fact(elig),A_lower_ge_point75_nontrivial_ge_161=reach(elig),
      A_candidates_exact_nontrivial_ge_161=sum(r['lower_A']==r['upper_A'] and 0<r['lower_A']<r['den'] for r in elig),
      exact_width_counts={A:sum(r['lower_'+A]==r['upper_'+A] for r in ok) for A in 'ABC'},
      exact_above_160={A:sum(r['lower_'+A]==r['upper_'+A] for r in elig) for A in 'ABC'},
      complete_upper_or_equal_to_1={A:sum(r['upper_'+A]==r['den'] for r in ok) for A in 'ABC'},
      mean_interval_width={A:float(widths(ok,'lower_'+A,'upper_'+A)/max(1,len(ok))) for A in 'ABC'},
      count_work={x:sum(r.get(x,0) for r in data) for x in ['common_work','outside_work','work_A','work_B','work_C']},
      oracle_candidate_reaches_point75_ge_161=cand(elig),oracle_best_reaches_point75_ge_161=near(elig),
      oracle_max_coverage={
            'candidate_case': max((Fraction(r['truth'],r['den']),r['tape'],r['depth']) for r in elig if r['truth'] is not None),
            'best_case': max((Fraction(r['oracle_mode_count'],r['den']),r['tape'],r['depth']) for r in elig if r['oracle_mode_count'] is not None)
      } if any(r['truth'] is not None for r in elig) else {},
      candidate_cells_before_dominance=sum(r['needed_before_dominance'] for r in ok),
      candidate_cells_after_dominance=sum(r['needed'] for r in ok),
      distinct_trigger_tapes=len({r['tape'] for r in tr}),trigger_rows=len(tr),runtime_process_s=time.process_time()-before)
    s['passes']=s['trigger_rows']>=6 and s['distinct_trigger_tapes']>=3 and s['trigger_rows']*10>=len(counted_big)
    (a.out/'summary.json').write_text(json.dumps(s,indent=2,sort_keys=True,default=str)+'\n')
    ks=list(dict.fromkeys(k for z in data for k in z))
    with (a.out/'prefixes.csv').open('w') as f:
        w=csv.DictWriter(f,ks);w.writeheader();w.writerows(data)
    print(json.dumps(s,sort_keys=True,default=str))
if __name__=='__main__':main()
