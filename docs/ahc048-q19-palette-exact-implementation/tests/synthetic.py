#!/usr/bin/env python3
"""Independent enumeration for the C++ static-mask evaluator; runs only invented inputs."""
import argparse
from collections import Counter
from decimal import Decimal, localcontext, ROUND_HALF_UP
from itertools import combinations
import json
from pathlib import Path
import random
import subprocess
from tempfile import TemporaryDirectory

def recipes(k,q):
    for i in range(k):yield ((i,q),)
    for m in (2,3):
        for c in combinations(range(k),m):
            for s in combinations(range(1,q),m-1):
                yield tuple(zip(c,(b-a for a,b in zip((0,*s),(*s,q),strict=True)),strict=True))

def distance(red,aim,q,row):
    return sum((sum(red[c][l]*v for c,v in row)-q*aim[l])**2 for l in range(3))

def rank(d,x):return d,len(x),x

def pure_or_allowed(row,banned):
    return len(row)==1 or all(c not in banned for c,v in row)

def decimal(x):
    return str(x//100000)+'.'+str(x%100000).zfill(5)

def form(path,C,G,T,D):
    path.write_text(f'20 {len(C)} {len(G)} {T} {D}\n'+''.join(' '.join(map(decimal,row))+'\n' for row in (*C,*G)))

def write_tape(tape,q,k,H,T,D):
    out=[f'{q} {k} {H} {T} {D}\n']
    for a in tape:
        data=dict(a)
        out.append(f'P {a[0][0]}\n' if len(a)==1 else 'M '+' '.join(str(data.get(c,0)) for c in range(k))+'\n')
    return ''.join(out)

def ledgers(q,k,tape):
    old=[0]*k; cumsum=[0]*k
    P=0;Vm=0;pure=0;chunks=0
    for row in tape:
        live=sum(r>0 for r in old)
        if len(row)==1:pure+=1;P=max(live,P);continue
        fill=sum(v>old[c] for c,v in row)
        P=max(P,live+fill)
        for c,v in row:
            chunks+=1+int(0<old[c]<v)
            if old[c]<v:old[c]+=q;Vm+=1
            old[c]-=v;cumsum[c]+=v
    exhausted=sum(v//q for v in cumsum)
    V=Vm+pure;H=len(tape)
    assert sum(old)==q*(V-H)
    return dict(V=V,Vm=Vm,pure=pure,V_minus_H=V-H,P=P,
                O_at_20=H+V+max(0,Vm-20)+2*chunks-exhausted,chunks=chunks,
                mixed_units=cumsum,terminal_r=old)

def objective(q,raw,goals,tape,D):
    with localcontext() as ctx:
        ctx.prec=85
        E=sum((Decimal(distance(raw,g,q,x)).sqrt() for g,x in zip(goals,tape,strict=True)),Decimal(0))/(10*q)
        e=int(E.quantize(Decimal(1),rounding=ROUND_HALF_UP))
    z=ledgers(q,len(raw),tape)
    d=D*z['V_minus_H'];c=1+d+e
    return {**z,'colour_rounded_low':e,'colour_rounded_high':e,'material':d,'abs_low':c,'abs_high':c}

def packed(r):
    return tuple(tuple(tuple(w) for w in a)for a in r)

def unpack_tables(j):
    out={}
    for a in j['tape_groups']:
        v=packed(a['recipes'])
        assert a['leader']==min(a['mask_ids'])
        for i in a['mask_ids']:
            assert i not in out and j['masks'][i]['tape_group']==a['ix']
            out[i]=v
    assert len(out)==len(j['masks']) and len(set(out.values()))==j['unique_complete_tapes']
    return out

def verify(j,q,C,G,D,T,ban,tapes):
    assert j['all_cost_rounding_certified'] and len(j['masks'])==len(ban)
    stored=unpack_tables(j)
    assert stored==dict(enumerate(tapes))
    assert list(map(tuple,(r['banned']for r in j['masks'])))==ban
    assert j['work']['mask_row_assignments']==len(ban)*len(G)
    assert j['work']['max_queries_per_target']<=sum(3**m for m in range(j['exclude']+1))
    assert j['work']['assigned_representative_groups_sum']==sum(len({tape[i] for tape in tapes}) for i in range(len(G)))
    feed=set(tapes) if j['tape_eval']=='unique-tapes' else tapes
    assert j['work']['unit_additions']==sum(len(x) for t in feed for x in t if len(x)>1)
    assert j['work']['material_tapes_replayed']==len(feed)
    for i,tape in enumerate(tapes):
        z=objective(q,C,G,tape,D);r=j['masks'][i]
        assert z=={k:r[k] for k in z},(r,z)
        assert r['model_feasible']==(z['O_at_20']<=T and z['P']<=20)
    return stored

def decide(q,C,G,d,D,T):
    b=list(combinations(range(len(C)),d));P=list(recipes(len(C),q))
    opt=[];freq=[0]*len(C);mass=[0]*len(C)
    for g in G:
        a=sorted(rank(distance(C,g,q,x),x)for x in P)
        r=a[0][-1]
        if len(r)>1:
            for c,w in r:freq[c]+=1;mass[c]+=w
        opt.append(a)
    tapes=[tuple(next(r for _,_,r in x if pure_or_allowed(r,bb))for x in opt)for bb in b]
    v=[objective(q,C,G,x,D)for x in tapes]
    possible=[i for i,o in enumerate(v)if o['O_at_20']<=T and o['P']<=20]
    lo=lambda ix,key:min(ix,key=lambda d:(v[d][key],d),default=-1)
    A=tuple(sorted(sorted(range(len(C)),key=lambda c:(freq[c],mass[c],c))[:d]))
    return b,tapes,dict(A_fixed_frequency=b.index(A),colours_rounded_all_masks=lo(range(len(b)),'colour_rounded_low'),
                        colours_rounded_feasible=lo(possible,'colour_rounded_low'),material_feasible=lo(possible,'abs_low'))

def main():
    p=argparse.ArgumentParser();p.add_argument('binary',type=Path);a=p.parse_args()
    exe=a.binary.resolve(strict=True);counts=Counter();named={}
    with TemporaryDirectory(prefix='q19-palette-code-synthetic-')as d:
        root=Path(d)
        def run(id,mode,q,C,G,drop,D=101,T=2000,guard=False,tape_eval='per-mask'):
            at=root/(id+'-'+mode+'-'+tape_eval);at.mkdir();f=at/'f.in';rep=at/'results.json'
            ta,tc,tm=(at/'a.tape',at/'c.tape',at/'m.tape')
            form(f,C,G,T,D)
            args=[exe,f,'--report',rep,'--emit-a',ta,'--emit-colour-legal',tc,'--emit-cost',tm,
                  '--debug-tapes','--oracle',mode,'--quantum',str(q),'--exclude',str(drop),'--tape-eval',tape_eval]
            r=subprocess.run(args,check=False,capture_output=True,text=True)
            counts['invocations']+=1
            if guard:
                assert r.returncode==2 and 'real instance blocked' in r.stderr
                assert not any(p.exists()for p in (rep,ta,tc,tm))
                return None
            assert r.returncode==0 and not r.stdout and not r.stderr,(id,mode,r.returncode,r.stderr)
            z=json.loads(rep.read_text());out=unpack_tables(z)
            for k,f in (('A_fixed_frequency',ta),('colours_rounded_feasible',tc),('material_feasible',tm)):
                i=z['selection'][k]
                made=i>=0 and z['masks'][i]['model_feasible'] and z['all_cost_rounding_certified']
                assert f.exists()==made,(id,k,made)
                if made:assert f.read_text()==write_tape(out[i],q,len(C),len(G),T,D),(id,k)
            return z
        def compare_modes(a,b):
            for field in ('selection','masks','tape_groups','total_mask_count'):
                assert a[field]==b[field],field
            # Both exact oracles should return the same branching representatives and groups.
            for k in ('queries','pure_answers','pure_shortcut_nodes','pure_exact_zero_bypasses','max_queries_per_target',
                      'max_representatives_per_target','assigned_representative_groups_sum'):
                assert a['work'][k]==b['work'][k],k
            if a['tape_eval']==b['tape_eval']:
                assert a['work']['rounding_refinements']==b['work']['rounding_refinements']
                assert a['work']['unit_additions']==b['work']['unit_additions']

        rng=random.Random(172019)
        for i in range(48):
            k=3+i%5;q=3+i%5;d=min(k-1,(i//2)%4);H=1+i%6
            C=[tuple(19*rng.randrange(5264)for t in range(3))for c in range(k)]
            if i%5==0:C[1]=C[0]
            possible=list(recipes(k,q));G=[]
            for h in range(H):
                r=rng.choice(possible)
                G.append(tuple(max(0,min(100000,sum(v*C[c][l]for c,v in r)//q+rng.randrange(-2,3)))for l in range(3)))
            T=1 if i%8==0 else 2000;D=1+rng.randrange(10000)
            banned,want,S=decide(q,C,G,d,D,T)
            a=run('tiny'+str(i),'masked-kd',q,C,G,d,D=D,T=T)
            b=run('tiny'+str(i),'support-project',q,C,G,d,D=D,T=T)
            g=run('tiny'+str(i),'masked-kd',q,C,G,d,D=D,T=T,tape_eval='unique-tapes')
            compare_modes(a,b);compare_modes(a,g)
            verify(a,q,C,G,D,T,banned,want);verify(g,q,C,G,D,T,banned,want)
            if len(banned)>1 and len(banned)==g['unique_complete_tapes']:
                counts['nontrivial_no_group_saving']+=1
            assert a['selection']==S
            counts['small_masks']+=len(banned)
            counts['small_mask_rows']+=len(banned)*len(G)
            counts['fully_infeasible_small']+=int(S['material_feasible']<0)
            counts['pure_shortcuts_small']+=a['work']['pure_shortcut_nodes']
            counts['kd_ban_pruned_small']+=a['work']['kd_shared_required_colour_prunes']
        assert all(counts[n]>0 for n in ('small_masks','fully_infeasible_small','pure_shortcuts_small',
                                          'kd_ban_pruned_small','nontrivial_no_group_saving'))

        for k,d in ((19,2),(20,3)):
            q=19; C=[(0,0,0),(7601,0,0)]+[(19000,0,0)]*(k-2)
            G=[(10000,0,0),(7601,0,0)]
            ban=list(combinations(range(k),d));want=[]
            for m in ban:
                c=next(i for i in range(2,k) if i not in m)
                row=((0,9),(c,10)) if 0 not in m else (((1,15),(c,4))if 1 not in m else ((1,q),))
                want.append((row,((1,q),)))
            a=run('high'+str(k),'masked-kd',q,C,G,d)
            b=run('high'+str(k),'support-project',q,C,G,d)
            g=run('high'+str(k),'masked-kd',q,C,G,d,tape_eval='unique-tapes')
            compare_modes(a,b);compare_modes(a,g);verify(a,q,C,G,101,2000,ban,want);verify(g,q,C,G,101,2000,ban,want)
            assert a['work']['unit_additions']>g['work']['unit_additions']
            assert a['work']['pure_shortcut_nodes']>0 and a['kd_mixed_unique_point_and_support']<a['kd_mixed_pre_dedup']
            named[str(k)]=dict(masks=len(ban),kd_queries=a['work']['queries'],
                               unique_complete_tapes=a['unique_complete_tapes'],
                               complete_assignment_groups=a['work']['assigned_representative_groups_sum'],
                               total_recipe_universe_with_pure=a['total_recipe_universe_with_pure'],
                               per_mask_material_tapes=a['work']['material_tapes_replayed'],
                               grouped_material_tapes=g['work']['material_tapes_replayed'],
                               per_mask_term_additions=a['work']['unit_additions'],
                               grouped_term_additions=g['work']['unit_additions'],
                               stored_layout_bytes=g['layout_payload_bytes'])

        q=19; k=20
        C=[(0,0,0),(19000,0,0),(20000,0,0)]+[(0,100000,100000)]*17
        G=[(9999,0,0),(10001,0,0)]
        a=run('fee-mask','masked-kd',q,C,G,3,D=200)
        b=run('fee-mask','support-project',q,C,G,3,D=200);compare_modes(a,b)
        A=next(x for x in a['masks']if x['banned']==[2,18,19])
        B=next(x for x in a['masks']if x['banned']==[1,18,19])
        assert (A['colour_rounded_low'],A['abs_low'],B['colour_rounded_low'],B['abs_low'])==(0,201,105,106)
        assert a['masks'][a['selection']['colours_rounded_all_masks']]['abs_low']==201
        assert a['masks'][a['selection']['material_feasible']]['abs_low']==106
        named['material_reverses_global_mask']=dict(colour_best=0,colour_best_absolute=201,
                                                  material_best_colour=105,material_best_absolute=106)

        # Genuine near-half cumulative root case: the coarse interval spans a rounding
        # boundary even though both targets are pure; 1e9 refinement certifies the side.
        C=[(0,0,0)]*5;G=[(90004,1,0),(90000,300,300)]
        A=run('near-half','masked-kd',q,C,G,2)
        assert A['work']['rounding_refinements']>0
        ban=list(combinations(range(len(C)),2))
        verify(A,q,C,G,101,2000,ban,[(((0,19),),((0,19),))]*len(ban))
        assert A['masks'][0]['colour_rounded_low']==18000
        U=run('near-half','masked-kd',q,C,G,2,tape_eval='unique-tapes');compare_modes(A,U)
        assert A['work']['rounding_refinements']>U['work']['rounding_refinements']>0
        B=run('exact-half','masked-kd',q,C,[(5,0,0)],2)
        assert B['masks'][0]['colour_rounded_low']==1
        named['sqrt_rounding']=dict(near_half_certified=18000,half_up_certified=1,
                                    refined_masks=A['work']['rounding_refinements'],grouped_refinements=U['work']['rounding_refinements'])
        run('guard','masked-kd',q,C,[(0,0,0)]*81,2,guard=True)
        counts['non_synthetic_guard_rejections']+=1
    print(json.dumps(dict(scope='all synthetic, no contest inputs, timing, rendering, generator or standings',
                          counts=counts,highk=named),indent=2))
if __name__=='__main__':main()
