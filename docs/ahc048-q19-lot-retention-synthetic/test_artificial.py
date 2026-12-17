#!/usr/bin/env python3
"""Small artificial fixtures plus two AtCoder-format replays for a later approved official check."""
import argparse,itertools,json
from pathlib import Path
from renderer import Q,plan,render,emit
from replay_int import replay

def weights(k,rows):
    return [tuple(row.get(c,0) for c in range(k)) for row in rows]

single=weights(4,[{0:5,1:14},{0:5,2:14},{1:4,3:15}])
wrapped=weights(4,[{0:5,1:14},{0:19}])
restore_and_wrap=weights(5,[{0:5,1:14},{2:7,3:12},{1:5,4:14},{0:19}])
two_gaps=weights(8,[{0:7,1:12},{2:8,3:11},{0:5,4:14},{5:9,6:10},{0:7,7:12}])
consecutive=weights(3,[{0:7,1:12},{0:6,2:13},{0:6,1:7,2:6}])
full20=weights(20,[{2*i:9,2*i+1:10} for i in range(10)]+[{0:19}]+[{2*i:10,2*i+1:9} for i in range(10)])
overflow=weights(4,[{0:11,1:8},{0:9,1:10}])

def brute(p,L):
    ideal=0
    for flags in itertools.product((False,True),repeat=len(p.gaps)):
        a=[len(d) for d in p.steps]
        for keep,g in zip(flags,p.gaps,strict=True):
            if keep:
                for t in range(g.u+1,g.v):a[t]+=1
        if max(a)<=L:ideal=max(ideal,sum(flags))
    return len(p.gaps)-ideal

def check(tape,L,known=None,compare=False):
    K=len(tape[0]);p=plan(tape,L,K);v,h,m,x=render(tape,L,K)
    raw=emit(v,h,m)
    r=replay(raw,tape);events=r.pop('material_events')
    assert r['served']==len(tape) and r['ops']==x['ops']==x['predicted_ops']
    assert r['pours']==x['pours']==x['B']+x['spills']
    assert r['discards']==2*x['spills']+x['R']
    assert r['total_waste_units']==Q*x['spills']+x['terminal_units']==x['total_waste_units']
    spills={};restore=terminal=0;trace={}
    for e in x['events']:
        key=e['key'];c=key[0];kind=e['kind'];r0=e['remaining'];t=e['t']
        assert e['discard_at'] not in trace
        if kind=='gap':
            assert key not in spills and events[e['discard_at']]==('discard',c,r0)
            spills[key]=(r0,t);trace[e['discard_at']]=kind
        elif kind=='restore':
            assert spills[key][0]==r0 and spills.pop(key)[1]<t
            assert e['pour_at']<e['discard_at'] and events[e['pour_at']]==('pour',c,Q)
            assert events[e['discard_at']]==('discard',c,Q-r0)
            restore+=1;trace[e['discard_at']]=kind
        else:
            assert kind=='terminal' and key not in spills and events[e['discard_at']]==('discard',c,r0)
            assert t==p.visits[key][-1][0]
            terminal+=1;trace[e['discard_at']]=kind
    assert not spills and restore==x['spills'] and terminal==x['R']
    if len(p.gaps)<12:assert brute(p,L)==x['spills']
    if known is not None:assert x['spills']==known,(L,x,known)
    if compare:
        v0,h0,m0,x0=render(tape,20,K)
        assert x0['spills']==0
        assert replay(emit(v0,h0,m0),tape)['served']==len(tape)
        assert x['ops']==x0['ops']+7*x['spills'] and x['pours']==x0['pours']+x['spills']
        x['no_spill_same_tape_ops']=x0['ops'];x['no_spill_same_tape_pours']=x0['pours']
    return raw,x,r,(v,h,m)

def padded(core,K,filler,D,L):
    assert 4<=K<=20 and all(sum(t)==Q for t in core)
    a=[tuple(list(row)+[0]*(K-len(row))) for row in core]
    # Keep the check independent of prefix allocation: same color cannot be
    # reused as filler unless its prior logical batch has no residue.
    assert sum(t[filler] for t in a)%Q==0
    a+=weights(K,[{filler:Q}]*(1000-len(a)))
    p=[tuple((433+28477*i+36439*j+967*i*j)%100001 for j in range(3)) for i in range(K)]
    t=[tuple((sum(row[c]*p[c][j] for c in range(K))+9)//Q for j in range(3)) for row in a]
    raw,meta,r,_=check(a,L)
    assert meta['ops']<=6400
    decimals=lambda xyz:' '.join(f'{x//100000}.{x%100000:05d}' for x in xyz)
    s=f'20 {K} 1000 6400 {D}\n'+''.join(decimals(t0)+'\n' for t0 in [*p,*t])
    assert len(s.splitlines())==1001+K
    return s,raw,meta,r

def main():
    a=argparse.ArgumentParser();a.add_argument('output',type=Path);z=a.parse_args()
    out=z.output;out.mkdir(parents=True,exist_ok=False);(out/'official-format').mkdir()
    cases={}
    specs=(('single_spill_and_terminal_same_lot',single,2,1),('wrap_two_mandatory_no_spill',wrapped,2,0),
           ('restore_then_wrap',restore_and_wrap,3,1),('two_spills_same_logical_lot',two_gaps,2,2),
           ('consecutive_reuse',consecutive,3,0),('all_20_physical_rows',full20,20,1))
    for name,t,L,count in specs:
        raw,x,r,_=check(t,L,count,name!='all_20_physical_rows')
        cases[name]=dict(lanes=L,weights=t,render=x,independent=r)
        (out/(name+'.out')).write_text(raw)
    a,b=cases['single_spill_and_terminal_same_lot'],cases['two_spills_same_logical_lot']
    e=a['render']['events']; g=next(q['key'] for q in e if q['kind']=='gap')
    assert any(q['kind']=='terminal' and q['key']==g and q['remaining']==1 for q in e)
    g=[q['key'] for q in b['render']['events'] if q['kind']=='gap']
    assert len(g)==2 and len(set(g))==1
    assert cases['all_20_physical_rows']['render']['peak_slots']==20
    assert len([d for d in plan(restore_and_wrap,3,5).steps[3] if d.key[0]==0])==2
    negatives={}
    try:render(overflow,2,4)
    except ValueError as x:negatives['mandatory_overflow']=str(x);assert '3 mandatory' in str(x)
    else:raise AssertionError('mandatory overflow was accepted')
    try:render(single,2,4,max_ops=a['render']['ops']-1)
    except ValueError as x:negatives['budget_guard']=str(x)
    else:raise AssertionError('operation budget guard accepted overrun')
    _,c,_,(v,h,m)=check(single,2);e=next(x for x in c['events'] if x['kind']=='restore')
    bad=list(m); i,j,k,_=m[e['pour_at']];bad[e['pour_at']]=(i,j,k,0)
    for name,mut in (('wrong_restored_tube',bad),('omitted_restore_prefix_discard',m[:e['discard_at']]+m[e['discard_at']+1:])):
        try:replay(emit(v,h,mut),single)
        except AssertionError:negatives[name]='independent integer replay rejected'
        else:raise AssertionError('independent integer replay accepted faulty process')
    official={}
    for name,T,K,c,D,L in (('padded_lowD_single',single,5,4,25,2),('padded_highD_20lanes',full20,20,0,6750,20)):
        x,y,meta,replayed=padded(T,K,c,D,L);d=out/'official-format'
        (d/(name+'.in')).write_text(x);(d/(name+'.out')).write_text(y)
        official[name]=dict(K=K,T=6400,D=D,exact_replay=replayed,render=meta,
          relative_to_unlimited_stored_tape_tube_cost=D*meta['spills'],official_judge_run=False)
    (out/'results.json').write_text(json.dumps(dict(
      synthetic_tests=cases,negative_tests=negatives,official_format_for_later=official,
      fixed_tape_only=True,official_runtime_scored=False,etc='No existing recorded tape or formal input opened'
      ),indent=2)+'\n')
    print('physical fixtures',len(cases),'negative fixtures',len(negatives),'padded legal integer witnesses',len(official))
    for k,c in cases.items():
        x=c['render']; print(k,'slots',x['peak_slots'],'reloads',x['reloads'],'discard units',x['total_waste_units'],'operations',x['ops'])
if __name__=='__main__':main()
