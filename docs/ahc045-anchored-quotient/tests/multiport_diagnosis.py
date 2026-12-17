#!/usr/bin/env python3
"""Audit-only replay: add one alternative port to one previously offered grounded core.
The positional proxy chooses the extra port before this script opens true coordinates.
"""
import argparse,csv,gzip,math,json
from collections import defaultdict
from pathlib import Path
from verify_path_certificate import mst
p=argparse.ArgumentParser();p.add_argument('sources',nargs='+',type=Path);p.add_argument('--out',type=Path,required=True)
x=p.parse_args()
r=Path(__file__).resolve().parent.parent
records=[]
for table in x.sources:
 for row in csv.DictReader(table.open()):
    s=table.stem.split('-',1)[1]
    i=row['file'];name=f'{i}-{row["arm"]}'
    inp=(r/'dev'/s/'in'/f'{i}.txt').read_bytes()
    raw=r/'raw'/table.stem
    f=gzip.decompress((raw/(name+'.out.gz')).read_bytes()).splitlines()
    audit=gzip.decompress((raw/(name+'.log.gz')).read_bytes()).splitlines()
    n,m,Q,L,W=map(int,inp.splitlines()[0].split())
    sz=list(map(int,inp.splitlines()[1].split()))
    box=[tuple(map(int,z.split())) for z in inp.splitlines()[2:n+2]]
    xy0=[((a+b)/2,(c+d)/2) for a,b,c,d in box]
    a=f.index(b'!')+1;groups=[];trees=[]
    for k in sz:
        groups.append(set(map(int,f[a].split())))
        trees.append([tuple(sorted(map(int,e.split()))) for e in f[a+1:a+k]])
        a+=k
    all_offers=[]
    for z in audit:
      if not z.startswith(b'ANCHORTRY '):continue
      ask,A,B,ra,rb,old,pdef,tested,value,l,*S=map(int,z.split()[1:])
      orig_left={v for j,v in enumerate(S) if old>>j&1}
      orig_right=set(S)-orig_left
      if l>=L or ra<0 and rb<0:continue
      options=[]
      def mid(a,b):return math.hypot(xy0[a][0]-xy0[b][0],xy0[a][1]-xy0[b][1])
      for h,root,old_part,other,other_root,left in [(A,ra,orig_left,orig_right,rb,True),(B,rb,orig_right,orig_left,ra,False)]:
        if root<0:continue
        rest=other-{other_root}
        for new in groups[h]-old_part:
          # A spare port is chosen for reduced attachment distance with a
          # relatively short virtual connector. No true roads used here.
          near=mid(root,new)
          val=max(mid(root,v)-mid(new,v) for v in rest)
          if val>0:
            options.append((val-.37*near,-near,-new,left,root))
      if not options:continue
      value,_,minus_v,left,old_root=max(options)
      if value<=0:continue
      new_root=-minus_v
      extra_left=orig_left|({new_root} if left else set())
      extra_right=orig_right|({new_root} if not left else set())
      all_offers.append((S,extra_left,extra_right,orig_left,orig_right,new_root,left,old_root,ra,rb,A,B))
    xy=[tuple(map(int,z.split())) for z in inp.splitlines()[n+2:]]
    def cost(roads):
        return sum(math.isqrt((xy[a][0]-xy[b][0])**2+(xy[a][1]-xy[b][1])**2) for a,b in roads)
    def cut_price(orig_a,orig_b,ra,rb,T,before,keep=None):
        gain=0;used=0;connector_present=keep is None or keep in T
        if not connector_present:return gain,used,False
        V=orig_a|orig_b
        for c in T:
            u,v=c
            if c==keep or (u in orig_a)==(v in orig_a):continue
            S={u};adj=defaultdict(list)
            for a,b in T:
                if (a,b)==c:continue
                adj[a].append(b);adj[b].append(a)
            stack=[u]
            while stack:
                for k in adj[stack.pop()]:
                    if k not in S:S.add(k);stack.append(k)
            for X in (S,V-S):
                if X==orig_a or len(X)!=len(orig_a) or not ra<=X or X&rb:continue
                after=cost(e for e in T if e!=c and e!=keep)
                assert after<=before
                if after<before:gain=max(gain,before-after);used+=1
        return gain,used,True
    got=connector_found=new_valid=up_gain=down=prior_sum=after_sum=0
    for S,extra_a,extra_b,old_a,old_b,new_root,left,old_root,ra,rb,A,B in all_offers:
        stitched=tuple(sorted((old_root,new_root)))
        old_edges=[e for T,V in [(trees[A],old_a),(trees[B],old_b)] for e in T if set(e)<=V]
        assert len(old_edges)==len(S)-2
        A0={ra} if ra>=0 else set(); B0={rb} if rb>=0 else set()
        T0=[(a,b) for a,b,w in mst(S,xy)]
        T1=[(a,b) for a,b,w in mst(extra_a|extra_b,xy)]
        before=cost(old_edges)
        old,_,_=cut_price(old_a,old_b,A0,B0,T0,before)
        new,_,has=cut_price(extra_a,extra_b,A0|({new_root} if left else set()),B0|({new_root} if not left else set()),T1,before,stitched)
        got+=1;connector_found+=has;new_valid+=new>0;up_gain+=new>old;down+=new<old
        prior_sum+=old;after_sum+=new
    records.append(dict(file=i,seed=row['seed'],m=m,l=L,dev=table.stem,options=got,has_virtual=connector_found,
         proof=new_valid,better=up_gain,worse=down,old_relaxed=prior_sum,new_relaxed=after_sum))
x.out.write_text(json.dumps(records,indent=2)+'\n')
for k,rows in [('all',records),('natural',[r for r in records if 'natural' in r['dev']])]:
 print(k,len(rows),{z:sum(r[z] for r in rows) for z in ('options','has_virtual','proof','better','worse','old_relaxed','new_relaxed')})
