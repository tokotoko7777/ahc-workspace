#!/usr/bin/env python3
"""Only invented inputs; no reads of contest or previous test data."""
import argparse
from collections import Counter
from itertools import combinations, product
import json
from math import isqrt, sqrt, isclose
from pathlib import Path
import random
import subprocess
from tempfile import TemporaryDirectory

Q=19

def qty(k,*pairs):
    a=[0]*k
    for c,w in pairs:
        assert a[c]==0
        a[c]=w
    assert sum(a)==Q and 2<=sum(u>0 for u in a)<=3 and max(a)<Q
    return tuple(a)

def mixture(k,row):
    return (0,)*k if isinstance(row,int) else row

def tag(row):
    if isinstance(row,int):return 1,((row,Q),)
    t=tuple((c,w) for c,w in enumerate(row) if w)
    return len(t),t

def moment(p,row):
    return tuple(sum(p[c][l]*w for c,w in tag(row)[1]) for l in range(3))

def squared(p,goal,row):
    return sum((x-Q*y)**2 for x,y in zip(moment(p,row),goal,strict=True))

def ledger(k,tape,r0=None):
    r=[0]*k if r0 is None else list(r0)
    out=[]; mixed=[0]*k; direct=[0]*k; units=[0]*k
    for row in tape:
        start=tuple(r)
        fills=[]; dry=[]; chunks=0
        if isinstance(row,int):direct[row]+=1
        else:
            for c,a in enumerate(row):
                if not a:continue
                chunks+=1
                if r[c]<a:
                    chunks+=int(r[c]>0)
                    r[c]+=Q; fills.append(c); mixed[c]+=1
                r[c]-=a; units[c]+=a
                assert 0<=r[c]<Q
                if r[c]==0 and start[c]>0:dry.append(c)
        live=sum(v>0 for v in start)
        out.append(dict(r_before=start,r_after=tuple(r),peak=live+len(fills),live=live,
                        new_mix_fills=fills,dry_now=dry,chunks=chunks))
    return out,mixed,direct,tuple(r),units

def decimal(x):return f"{x//100000}.{x%100000:05d}"

def output_files(directory,raw,goals,tape,T=2000,D=101):
    k,h=len(raw),len(tape)
    i,t=(directory/'input.txt',directory/'tape.txt')
    i.write_text(f"20 {k} {h} {T} {D}\n"+''.join(' '.join(map(decimal,p))+'\n' for p in raw+goals))
    t.write_text(f"19 {k} {h} {T} {D}\n"+''.join(
        f"P {row}\n" if isinstance(row,int) else 'M '+' '.join(map(str,row))+'\n'
        for row in tape))
    return i,t

def tape_read(path):
    lines=path.read_text().splitlines()
    return [int(l[2:]) if l[0]=='P' else tuple(map(int,l[2:].split())) for l in lines[1:]]

def telemetry_check(report,raw,goals,old,new,cap,T=2000,D=101):
    k,h=len(raw),len(old)
    for key,seq in (('old',old),('result',new)):
        rows,mixed,direct,r,units=ledger(k,seq); vm=sum(mixed);v=vm+sum(direct)
        f=sum(u//Q for u in units);chunks=sum(s['chunks'] for s in rows)
        o=h+v+max(0,vm-cap)+2*chunks-f
        points=sum(sqrt(squared(raw,g,y))/(Q*10) for g,y in zip(goals,seq,strict=True))
        m=report[key]
        expected=dict(P=max(s['peak'] for s in rows),overflow_rows=sum(s['peak']>cap for s in rows),
                      first_overflow=next((t for t,s in enumerate(rows) if s['peak']>cap),None),
                      V=v,Vm=vm,V_minus_H=v-h,F=f,O_at_cap=o,T_margin=T-o,chunks=chunks,
                      material=D*(v-h),lane_remaining=list(r),mix_fills_by_color=mixed,
                      mix_units_by_color=units,pure_fills_by_color=direct)
        assert {a:m[a] for a in expected}==expected,(key,m,expected)
        assert isclose(m['error_points'],points,rel_tol=1e-12,abs_tol=1e-11)
        sq=[squared(raw,g,y) for g,y in zip(goals,seq,strict=True)]
        if all(isqrt(x)**2==x for x in sq):
            rounded=(2*sum(map(isqrt,sq))+Q*10)//(2*Q*10)
        else:rounded=int(points+0.5)
        assert m['math_cost_not_official']==1+D*(v-h)+rounded
    for entry in report.get('bands',[]):
        if entry['chosen_rows']:check_diff(raw,goals,old,new,entry['chosen_rows'])
    if 'probe_rows' in report:check_diff(raw,goals,old,new,report['probe_rows'])

def check_diff(raw,goals,old,new,rows):
    a,*_=ledger(len(raw),old); b,*_=ledger(len(raw),new)
    for z in rows:
        t=z['t']
        for key,x,y in (('old',old,a),('new',new,b)):
            v=z[key]
            assert v['squared_raw']==squared(raw,goals[t],x[t])
            assert v['pure']==(x[t] if isinstance(x[t],int) else -1)
            assert v['units']==list(mixture(len(raw),x[t]))
            for fld in ('r_before','r_after','peak','live','new_mix_fills','dry_now'):
                y0=y[t][fld]
                assert v[fld]==(list(y0) if isinstance(y0,tuple) else y0),(t,key,fld,v[fld],y0)
        delta=(sqrt(z['new']['squared_raw'])-sqrt(z['old']['squared_raw']))/(Q*10)
        assert isclose(z['delta_error_points'],delta,rel_tol=1e-12,abs_tol=1e-11)

def replacement(report,old):
    x=list(old)
    changes=[a['chosen_rows'] for a in report.get('bands',[])]
    if 'probe_rows' in report:changes.append(report['probe_rows'])
    for rows in changes:
        for r in rows:
            q=r['new'];x[r['t']]=q['pure'] if q['pure']>=0 else tuple(q['units'])
    return x

def mesh(raw,banned):
    k=len(raw);keep=[c for c in range(k) if c not in banned]
    # Independent exhaustive order, dedup only AFTER target geometry is encoded.
    for c in range(k):yield c
    for n in (2,3):
        for ids in combinations(keep,n):
            for cuts in combinations(range(1,Q),n-1):
                mass=tuple(b-a for a,b in zip((0,*cuts),(*cuts,Q),strict=True))
                yield qty(k,*zip(ids,mass,strict=True))

def comp(n,k):
    for cuts in combinations(range(n+k-1),k-1):
        yield tuple(b-a-1 for a,b in zip((-1,*cuts),(*cuts,n+k-1),strict=True))

def brute_window(raw,goals,tape,cap,bounds,edited,paused):
    k=len(raw);lo,beg,end,hi=bounds
    old,*_=ledger(k,tape); old_end=old[hi-1]['r_after']
    opt=[]
    for t in range(lo,hi):
        if isinstance(tape[t],int):
            opt.append([tape[t]]);continue
        seq=[]
        for take in comp(sum(tape[t][c] for c in edited),len(edited)):
            r=list(tape[t])
            for c,v in zip(edited,take,strict=True):r[c]=v
            if 2<=sum(u>0 for u in r)<=3:seq.append(tuple(r))
        opt.append(seq)
    best=None; nodes=0
    def visit(t,r,key,prior):
        nonlocal best,nodes
        if t==hi:
            if r==old_end and (best is None or key<best[0]):best=(key,prior)
            return
        for o in opt[t-lo]:
            nodes+=1
            w=mixture(k,o)
            if any((t==a and (r[c]==0 or w[c]!=r[c])) or (a<t<end and (r[c] or w[c]))
                   for c,a in paused):continue
            tr,*rest=ledger(k,(o,),r);d=tr[0]
            if d['peak']>cap:continue
            sq=squared(raw,goals[t],o)
            x=isqrt(sq);assert x*x==sq
            visit(t+1,d['r_after'],(key[0]+x,key[1]+d['chunks'],key[2]+(tag(o),)),(*prior,o))
    visit(lo,old[lo]['r_before'],(0,0,()),())
    return best,nodes

def main():
    ap=argparse.ArgumentParser();ap.add_argument('binary',type=Path);ap.add_argument('--reference',type=Path);a=ap.parse_args()
    exe=a.binary.resolve(strict=True);reference=a.reference
    with TemporaryDirectory(prefix='q19-w16-synth-') as d:
        root=Path(d); calls=0; summary=Counter(); evidence={}
        def run(name,arm,raw,goals,old,T=2000,D=101,cap=20,more=(),expect=0,skip=False):
            nonlocal calls
            loc=root/name;loc.mkdir()
            ip,tp=output_files(loc,raw,goals,old,T,D)
            report=loc/'report.json';out=loc/'out.tape'
            calls+=1
            r=subprocess.run([str(exe),arm,str(ip),str(tp),'--report',str(report),'--out',str(out),
                '--capacity',str(cap),*map(str,more)],capture_output=True,text=True,check=False)
            if reference is not None:
                rj=loc/'reference.json';ro=loc/'reference.tape'
                ref=subprocess.run([str(reference.resolve(strict=True)),arm,str(ip),str(tp),'--report',str(rj),
                    '--out',str(ro),'--capacity',str(cap),*map(str,more)],capture_output=True,text=True,check=False)
                assert (r.returncode,r.stdout,r.stderr)==(ref.returncode,ref.stdout,ref.stderr),name
                for orig,run in ((rj,report),(ro,out)):
                    assert orig.exists()==run.exists(),name
                    if run.exists():assert orig.read_bytes()==run.read_bytes(),name
            assert r.returncode==expect,(name,r.returncode,r.stderr)
            if expect:
                assert not report.exists() and not out.exists()
                return r.stderr,None
            assert r.stderr=='' and r.stdout=='',(name,r.stderr,r.stdout)
            j=json.loads(report.read_text())
            assert j['emitted_tape']==out.exists()
            result=tape_read(out) if out.exists() else replacement(j,old)
            if not skip:telemetry_check(j,raw,goals,old,result,cap,T,D)
            return j,result
        k=20; raw=[(i*19*31,0,0) for i in range(k)]
        base=[qty(k,(c,1),(c+1,18))for c in range(0,18,2)]
        over=qty(k,(4,1),(5,18));reset=qty(k,(4,17),(5,2))
        prepared=[*base,qty(k,(0,17),(2,2)),qty(k,(18,1),(19,18))]
        good=[*prepared,over,reset,qty(k,(2,18),(12,1))]
        def as_goal(raw,tape):
            a=[tuple(x//Q for x in moment(raw,o))for o in tape]
            assert all(squared(raw,g,o)==0 for g,o in zip(a,tape,strict=True))
            return a
        j,new=run('repair-complete','w16-pair',raw,as_goal(raw,good),good)
        assert j['old']['P']==21 and j['result']['P']==20 and j['status']=='complete'
        assert j['old']['V']==j['result']['V'] and j['old']['lane_remaining']==j['result']['lane_remaining']
        assert j['old']['mix_fills_by_color']!=j['result']['mix_fills_by_color']
        assert len(j['bands'])==1 and j['bands'][0]['band']==[11,12]
        event=j['bands'][0]
        option=next(a for a in event['attempts'] if a['chosen'])
        assert option['proposal']['pause_anchors']==[[0,9]]
        assert option['proposal']['edit']==[0,2]
        at=next(r for r in event["chosen_rows"] if r["t"]==9)["new"]
        assert 0<at["r_before"][0]==new[9][0] and at["r_after"][0]==0 and new[13][0]==18
        evidence['repair_complete']=dict(old_P=j['old']['P'],new_P=j['result']['P'],band=event['band'],
            restored_same_total_V=j['result']['V'],changed_colour_refills=True,
            delta_error_points=option['delta_error_points'],delta_chunks=option['delta_chunks'])
        q,_=run('turn-limit','w16-pair',raw,as_goal(raw,good),good,T=j['result']['O_at_cap']-1)
        assert q['status']=='time_or_turn_limit' and not q['emitted_tape']

        delay=[*prepared,*[over]*17,0]
        j,_=run('long-band','w16-pair',raw,as_goal(raw,delay),delay)
        assert j['status']=='first_overflow_band_crosses_w16_boundary' and not j['emitted_tape']
        evidence['right_boundary_long_band']=j['bands'][0]['band']
        at_edge=[*prepared,*[over]*16,qty(k,(4,2),(5,17)),0]
        j,_=run('no-tail','w16-triple',raw,as_goal(raw,at_edge),at_edge)
        assert j['status']=='no_row_to_restore_after_pause' and not j['emitted_tape']
        evidence['no_restore_tail_band']=j['bands'][0]['band']
        chopped=[*prepared,over,reset,*[over]*18,11]
        j,_=run('second-band-clip','w16-pair',raw,as_goal(raw,chopped),chopped)
        assert j['bands'][0]['window'][1]==14 and j['bands'][0]['original_right']==27
        assert not j['emitted_tape']
        evidence['second_band_clipped_to']=j['bands'][0]['window'][1]
        no=[*base,qty(k,(18,1),(19,18)),over,reset,0]
        j,_=run('no-positive-anchor','w16-pair',raw,as_goal(raw,no),no)
        assert j['status']=='no_earlier_positive_residue_idle_colour' and not j['emitted_tape']

        raw=[(i%3*22000,(i//3)%2*13000,i%2*3000)for i in range(17)]+[(100000,100000,100000),(0,0,0),(12345,23456,34567)]
        raw[2]=(22000,0,0) # both integer sides of the 1/2 lattice tie are attainable
        k=len(raw); old=[qty(k,(c,1),((c+1)%17,18))for c in range(17)]
        goals=[raw[17],raw[18],raw[19],(1,12,111),(11000,0,0)]+[(997*t,1024*t,230*t)for t in range(12)]
        j,got=run('strong-static17','static17',raw,goals,old)
        assert j['omitted']==[17,18,19] and j['pure_omitted']>=2 and not j['result']['overflow_rows']
        banned=j['omitted']; distinct={}; n=0; stat=Counter()
        for x in mesh(raw,banned):
            n+=1
            M=moment(raw,x)
            if M in distinct:
                stat['duplicate_point']+=1
                if tag(x)<tag(distinct[M]):distinct[M]=x
            else:distinct[M]=x
        assert n==j['mesh'] and len(distinct)==j['unique']
        for i,g in enumerate(goals):
            ranked=[(sum((a-Q*b)**2 for a,b in zip(m,g,strict=True)),tag(x),x)
                    for m,x in distinct.items()]
            v=min(ranked)
            stat['equal_distance_distinct_point']+=sum(c==v[0] for c,*_ in ranked)>1
            assert got[i]==v[2],(i,got[i],v)
        assert got[0]==17 and got[1]==0 and got[2]==19 and stat['equal_distance_distinct_point']>0
        evidence['static17']=dict(exhaustive_candidates=n,distinct_points=len(distinct),goals=len(goals),**stat)

        raw2=[(1000*c*19,0,0)for c in range(4)]
        two=[qty(4,(0,9),(1,10)),qty(4,(0,8),(1,8),(2,3)),qty(4,(2,1),(3,18)),
             qty(4,(2,18),(3,1)),qty(4,(2,18),(3,1))]
        goals2=as_goal(raw2,two); bounds2=(1,2,3,5); edit2=(0,1,2); pause2=((0,1),(1,1))
        t2,n2=brute_window(raw2,goals2,two,4,bounds2,edit2,pause2)
        j,x=run('two-colour-dry-certificate','probe',raw2,goals2,two,cap=4,
                more=('--probe-bounds','1,2,3,5','--probe-edit','0,1,2','--probe-pauses','0,1,1,1'))
        assert j['probe_found'] and t2 is not None and tuple(x[1:5])==t2[1]
        assert j['probe_rows'][0]['new']['dry_now']==[0,1]
        evidence['two_anchors_at_one_row']=dict(enumerated_prefix_nodes=n2,actual_dried=j['probe_rows'][0]['new']['dry_now'],
                                                restored_total_V=j['result']['V'])
        for override in ((),('--allow-known-development',)):

            s,_=run('guard-'+str(len(override)),'baseline',raw,[raw[0]]*81,[0]*81,
                    more=override,expect=2)
            assert 'real input blocked' in s
        summary['guard_rejections']=2

        rng=random.Random(191620)
        for i in range(48):
            k=5;m=2+(i%2);edit=tuple(sorted(rng.sample(range(k-1),m)))
            raw=[(rng.randrange(50)*19,0,0)for _ in range(k)]
            tape=[]
            for t in range(6):
                if rng.randrange(8)==0:tape.append(rng.randrange(k));continue
                palette=rng.sample(range(k-1),2)
                d=rng.randrange(1,5)
                if d>1 and rng.randrange(2):tape.append(qty(k,(palette[0],d-1),(palette[1],1),(k-1,Q-d)))
                else:tape.append(qty(k,(palette[0],d),(k-1,Q-d)))
            goals=[(rng.randrange(850),0,0)for t in range(len(tape))]
            bounds=(1,3,4,5)
            pauses=[] if i%3==0 else [(rng.choice(edit),rng.choice((1,2)))]
            cap=2+(i//2)%5
            v,nodes=brute_window(raw,goals,tape,cap,bounds,edit,pauses)
            more=['--probe-bounds',','.join(map(str,bounds)),'--probe-edit',','.join(map(str,edit))]
            if pauses:more+=['--probe-pauses',','.join(map(str,sum((list(a)for a in pauses),[])))]
            j,x=run('probe-'+str(i),'probe',raw,goals,tape,cap=cap,more=more)
            assert j['probe_found']==(v is not None),(i,v,j)
            if v is not None:
                assert tuple(x[bounds[0]:bounds[-1]])==v[1],(i,x,v)
                summary[f'brute_feasible_m{m}']+=1
            else:summary[f'brute_infeasible_m{m}']+=1
            for a,b in j['probe_stats'].items():summary[a]+=b
            summary['brute_prefix_nodes']+=nodes
        assert all(summary[k]>0 for k in ('brute_feasible_m2','brute_feasible_m3','brute_infeasible_m2','brute_infeasible_m3','reject_anchor','reject_peak','reject_restore','dominated')),summary
        print(json.dumps(dict(scope='synthetic only; no timing / actual data / renderer / official scoring',calls=calls,
                         summary=summary,evidence=evidence),indent=2))
if __name__=='__main__':main()
