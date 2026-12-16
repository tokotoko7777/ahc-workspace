#!/usr/bin/env python3
"""Run the official interactive judge and independently validate/legalize its transcript."""
import argparse
from math import isqrt
from collections import defaultdict
import csv
from hashlib import sha256
from pathlib import Path
import re
import resource
import subprocess
import time
from independent import score
from verify_path_certificate import mst

def verify_late(data, transcript, diagnostics):
    n,m,_,L,_=map(int,data.splitlines()[0].split())
    sizes=list(map(int,data.splitlines()[1].split()))
    xy=[tuple(map(int,line.split())) for line in data.splitlines()[n+2:]]
    assert len(xy)==n and len(sizes)==m
    tape=transcript.splitlines()
    end=tape.index(b'!')
    queries=[tuple(map(int,r.split()[2:])) for r in tape[:end]]
    direct={frozenset(g) for g in queries}
    at=end+1
    groups=[];roads=[]
    for k in sizes:
        groups.append(list(map(int,tape[at].split())))
        roads.append([tuple(map(int,r.split())) for r in tape[at+1:at+k]])
        at+=k
    changes=defaultdict(list);induced={};used=set();cuts=[]
    for record in diagnostics.splitlines():
        tag,*args=record.split()
        if tag==b'D2INDUCED':
            b,i=map(int,args);assert b not in induced and 0<i<=len(queries)
            induced[b]=i
        elif tag in (b'D2SPLIT',b'D2REUSE'):
            a,b,i,x,y,k,*old_a=map(int,args)
            assert 0<=a<m and 0<=b<m and a!=b and 0<i<=len(queries)
            assert k==sizes[a]==len(old_a)==len(set(old_a))
            cuts.append((a,b,i,x,y,set(old_a),tag==b'D2REUSE'))
        elif tag==b'LATEACTION':
            a,b,enter,leave,k,why=map(int,args)
            assert a!=b and a not in used and 0<=a<m and 0<=b<m
            assert groups[a]==[leave] and len(groups[b])==k and k>=2 and enter in groups[b] and leave not in groups[b]
            changes[b].append((a,enter,leave,why));used.add(a)
    assert set(induced)<=set(changes) and not (set(changes)&used)
    gain=actions=ties=large=duals=derived=induced_groups=0
    for b,pack in changes.items():
        k=len(groups[b]);assert 1<=len(pack)<=2
        dst=set(groups[b]);mapping={u:w for _,u,w,_ in pack}
        assert len(mapping)==len(set(mapping.values()))==len(pack)
        old=[mapping.get(w,w) for w in groups[b]]
        assert len(old)==len(set(old))==k
        if b in induced:
            i=induced[b]
            original=frozenset(old)
            query=frozenset(queries[i-1])
            remove=query-dst
            assert 3<=k<=L and original<=query and dst<=query
            assert 1<=len(query)-k<=2 and set(mapping.values())<=remove
            assert set(mapping)<=query-original
            T=mst(query,xy)
            adj=defaultdict(list)
            for x,y,z in T:adj[x].append(y);adj[y].append(x)
            # A departing original city is attached to exactly its replacing newcomer.
            for u,w in mapping.items():assert adj[w]==[u],(b,w,u,i)
            assert all(len(adj[w])==1 and adj[w][0] in dst for w in remove)
            part=[(x,y,z) for x,y,z in T if x in dst and y in dst]
            assert part==mst(dst,xy) and len(part)==k-1
            assert sorted(tuple(sorted((x,y))) for x,y in roads[b])==sorted((x,y) for x,y,z in part)
            induced_groups+=1
            derived+=frozenset(dst) not in direct
        if k<=L:
            before=sum(x[2] for x in mst(old,xy))
            after=sum(x[2] for x in mst(dst,xy))
        else:
            assert len(pack)==1 and b not in induced
            def dist(u,v):return isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2)
            assert sum(any(u in e for u in mapping) for e in roads[b])==1
            before=sum(dist(mapping.get(u,u),mapping.get(v,v)) for u,v in roads[b])
            after=sum(dist(u,v) for u,v in roads[b])
        assert after<=before,(b,pack,before,after)
        gain+=before-after;actions+=len(pack);ties+=before==after;large+=len(pack)*(k>2);duals+=len(pack)==2
    cut_gain=cut_moves=cut_tie=reuse_gain=reuse_actions=reuse_superset=0
    for a,b,i,x,y,old_a,reused in cuts:
        assert a not in used and b not in used and a not in changes and b not in changes
        used.update((a,b))
        query=set(queries[i-1])
        A=set(groups[a]);B=set(groups[b])
        U=A|B
        assert not A&B and U<=query
        if not reused:assert U==query
        assert old_a<=U and len(U-old_a)==sizes[b]
        assert x in query and y in query and (x in old_a)!=(y in old_a), (a,b,i,x,y)
        assert (x in A)!=(y in A)
        t=[e for e in mst(query,xy) if e[0] in U and e[1] in U]
        assert t==mst(U,xy)
        rem=[e for e in t if set(e[:2])!={x,y}]
        assert len(rem)==len(t)-1
        t1=[z for z in rem if z[0] in A];t2=[z for z in rem if z[0] in B]
        assert t1==mst(A,xy) and t2==mst(B,xy)
        assert sorted((u,v) for u,v,_ in t1)==sorted(tuple(sorted(e)) for e in roads[a])
        assert sorted((u,v) for u,v,_ in t2)==sorted(tuple(sorted(e)) for e in roads[b])
        before=sum(d for _,_,d in mst(old_a,xy)+mst(U-old_a,xy))
        after=sum(d for _,_,d in rem)
        assert before>=after
        if reused:
            reuse_gain+=before-after;reuse_actions+=1;reuse_superset+=U!=query
        cut_gain+=before-after;cut_tie+=before==after;cut_moves+=len(A^old_a)
        derived+=sum(3<=len(S)<=L and frozenset(S) not in direct for S in [A,B])
    return dict(late_gain=gain,late_actions=actions,late_ties=ties,late_larger=large,
                late_duals=duals,subset_small=derived,late_induced=induced_groups,
                cut_gain=cut_gain,cut_actions=len(cuts),cut_moves=cut_moves,cut_ties=cut_tie,reuse_gain=reuse_gain,reuse_actions=reuse_actions,reuse_superset=reuse_superset)

def validate(data, arm, binary, tester):
    cc=resource.getrusage(resource.RUSAGE_CHILDREN)
    sent=time.monotonic()
    wrapper=Path(__file__).resolve().parent.parent/'bin/solver_time'
    r=subprocess.run([tester,wrapper,binary],input=data,capture_output=True,check=True,timeout=2.35)
    wall=time.monotonic()-sent
    after=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=(after.ru_utime+after.ru_stime)-(cc.ru_utime+cc.ru_stime)
    assert wall<2,(arm,wall,r.stderr[-2000:])
    official=re.findall(rb"^Score = (\d+)$",r.stderr,re.M)
    det=score(data,r.stdout)
    assert official==[str(det["score"]).encode()] and det["score"]>0,(arm,official,det,r.stderr)
    su=re.findall(rb"^D2_SOLVER_CPU ([0-9.]+)$",r.stderr,re.M)
    assert len(su)==1,(arm,r.stderr[-1500:])
    l=[x.split() for x in r.stderr.splitlines() if x.startswith(b'LATEPAIR ')]
    parts=r.stdout.splitlines()
    asks=[tuple(sorted(map(int,x.split()[2:]))) for x in parts[:parts.index(b'!')]]
    late=int(l[0][2]) if len(l)==1 else 0
    late_repeat=0
    if late:
        seen=set(asks[:-late])
        for z in asks[-late:]:
            late_repeat+=z in seen;seen.add(z)
    return dict(**det,**verify_late(data,r.stdout,r.stderr),late_repeat=late_repeat,
                solver_cpu=su[0].decode(),wall=f'{wall:.7f}',cpu=f'{cpu:.7f}',output_sha=sha256(r.stdout).hexdigest(),
                diag=r.stderr.decode().strip().replace('\n','; '))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tester',type=Path);p.add_argument('cases',type=Path)
    p.add_argument('meta',type=Path);p.add_argument('out',type=Path)
    p.add_argument('arms',nargs='+')
    p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
    p.add_argument('--matched',action='store_true')
    p.add_argument('--resume',action='store_true')
    x=p.parse_args()
    arms=[(k,Path(v).resolve()) for k,v in (q.split('=',1) for q in x.arms)]
    fields='file seed n m q l w arm score late_gain late_actions late_ties late_larger late_duals subset_small late_induced cut_gain cut_actions cut_moves cut_ties reuse_gain reuse_actions reuse_superset queries exact_small eligible_small decision_hash query_hash group_hash wall cpu input_sha output_sha late_repeat solver_cpu diag'.split()
    existing={}
    if x.resume and x.out.is_file():
        with x.out.open(newline='') as prior:
            reader=csv.DictReader(prior)
            assert reader.fieldnames==fields
            for r in reader:
                key=(r['file'],r['arm'])
                assert key not in existing and all(v is not None for v in r.values())
                existing[key]=r
    with x.out.open('a' if existing else 'w',newline='') as out:
        w=csv.DictWriter(out,fieldnames=fields,lineterminator='\n')
        if not existing:w.writeheader()
        for j,row in enumerate(csv.DictReader(x.meta.open())):
            if j%x.shards!=x.shard:continue
            data=(x.cases/(row['file']+'.txt')).read_bytes()
            assert tuple(map(int,data.split(maxsplit=5)[:5]))==tuple(int(row[k]) for k in ('N','M','Q','L','W'))
            hashes=set()
            k=(j//2)%len(arms)
            for arm,exe in (arms[k:]+arms[:k])[::(1 if j%2==0 else -1)]:
                key=(row['file'],arm)
                if key in existing:
                    rec=existing[key]
                    assert rec['input_sha']==sha256(data).hexdigest() and rec['seed']==row['seed']
                    hashes.add(rec['decision_hash'])
                    continue
                ans=validate(data,arm,exe,x.tester.resolve())
                assert ans['exact_small']+ans['subset_small']==ans['eligible_small'],(row['file'],arm,ans)
                hashes.add(ans['decision_hash'])
                w.writerow(dict(**ans,file=row['file'],seed=row['seed'],n=row['N'],m=row['M'],
                                q=row['Q'],l=row['L'],w=row['W'],arm=arm,input_sha=sha256(data).hexdigest()))
                out.flush()
            assert not x.matched or len(hashes)==1,j
            if j%60<x.shards:print(j,'OK',flush=True)
if __name__=='__main__':main()
