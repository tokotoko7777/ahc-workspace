#!/usr/bin/env python3
"""Fixed artificial AHC030 hard-constraint comparison. Never opens contest data."""
import argparse
from collections import Counter,defaultdict
from dataclasses import dataclass,field
from fractions import Fraction
import hashlib,itertools as it,json,math,os,random
from pathlib import Path

SHP={
 "H":((0,0),(0,1),(0,2),(0,3)),
 "V":((0,0),(1,0),(2,0),(3,0)),
 "B":((0,0),(0,1),(1,0),(1,1)),
 "L":((0,0),(1,0),(2,0),(2,1)),
 "T":((0,0),(0,1),(0,2),(1,1)),
 "W":((0,0),(1,0),(1,1),(2,1),(2,2)),
 "L6":((0,0),(0,1),(0,2),(0,3),(0,4),(0,5)),
}
@dataclass(frozen=True)
class Choice:
 cells:frozenset
 mask:int
 weight:int
@dataclass(frozen=True)
class Case:
 key:str
 family:str
 N:int
 opts:tuple
 obs:tuple
 rhs:tuple
 probes:tuple

def choice(N,shape,shift,weight):
 assert len(shape)>=4 and len(set(shape))==len(shape)
 reach={shape[0]}
 while True:
  more=reach|{x for x in shape if any(abs(x[0]-y[0])+abs(x[1]-y[1])==1 for y in reach)}
  if more==reach:break
  reach=more
 assert len(reach)==len(shape)
 C=frozenset((r+shift[0],c+shift[1]) for r,c in shape)
 assert all(0<=r<N and 0<=c<N for r,c in C) and isinstance(weight,int) and weight>0
 return Choice(C,sum(1<<(r*N+c) for r,c in C),weight)

def make_case(key,fam,N,desc,obs,rhs,probes):
 opts=tuple(tuple(choice(N,SHP[shape],p,w) for p,w in vs) for shape,vs in desc)
 assert 4<=len(opts)<=20 and all(v and len({a.cells for a in v})==len(v) for v in opts)
 assert len(obs)==len(rhs)>=3 and len(set(obs+probes))==len(obs)+len(probes)
 assert all(0<=v<=len(opts) for v in rhs)
 assert all(0<=x<N and 0<=y<N for x,y in obs+probes)
 return Case(key,fam,N,opts,obs,rhs,probes)

def anchor_case(key,k,S,y,z,mode):
 base=[(2,1),(5,3),(1,2),(3,4)]
 ds=[]
 for j in range(k):
  on,off=base[j] if j<4 else (2+(j*5)%11,1+(j*3)%7)
  ds.append(("H",(((0,1),on),((1,1),off))))
 ds.extend([("V",(((0,2),7),((1,2),2))),("V",(((0,3),1),((1,3),4)))])
 extra=int(mode=="offset")
 if extra:ds.append(("V",(((0,1),3),)))
 rhs=(S+extra,S-1 if mode=="unsat" else S+y,S+z)
 return make_case(key,"parallel-anchor",10,ds,((0,1),(0,2),(0,3)),rhs,((1,2),(4,3)))

def fixtures(f):
 for v in f["hand"]:
  name,m=v["id"],v["builder"]
  if m in ("anchor","unsat","offset"):
   yield "hand",anchor_case(name,v["k"],v["S"],v["y"],v["z"],m)
  elif m=="negative":
   ds=[("V",(((0,1),2),((1,1),3))),("H",(((0,0),5),((1,0),7))),
       ("H",(((0,3),11),((1,3),2))),("V",(((0,5),3),((1,5),4)))]
   yield "hand",make_case(name,"crossing",10,ds,((0,1),(0,5),(0,3)),(1,1,1),((1,1),(4,5)))
  elif m=="bipolar":
   ds=[("V",(((0,1),2),((0,3),3),((1,3),4))),
       ("V",(((0,1),5),((0,3),1),((1,3),2))),
       ("L6",(((0,1),7),((1,1),3))),
       ("V",(((0,5),1),((1,5),5)))]
   yield "hand",make_case(name,"bipolar",10,ds,((0,1),(0,3),(0,5)),(1,1,1),((4,3),(1,2)))
  elif m=="redundant":
   ds=[("H",(((0,1),j+1),((1,1),j+2))) for j in range(5)]
   yield "hand",make_case(name,"duplicate-hard-rows",10,ds,((0,1),(0,2),(0,3)),(2,2,2),((1,2),(2,3)))
  else:raise AssertionError(m)
 cor=f["correlated"]
 for k,pat in it.product(cor["k_values"],cor["patterns"]):
  y,z=pat
  yield "correlated",anchor_case(f"corr{k:02}_{y}{z}",k,k//2,y,z,"anchor")
 q=f["random_artificial"]
 rng=random.Random(q["seed"])
 for j in range(q["count"]):
  N=rng.choice(q["N"]); M=rng.randint(*q["labels"]); d=[]
  # The geometry itself, not an arbitrary incidence matrix, defines all responses.
  for _ in range(M):
   a=rng.choice(tuple(SHP));s=SHP[a]
   ok=[(r,c) for r in range(N-max(r for r,c in s)) for c in range(N-max(c for r,c in s))]
   # Alternate compact clusters and translations dispersed over the board without case-based tuning.
   if j%2==0:ok=[(r,c) for r,c in ok if r<4 and c<4]
   p=rng.sample(ok,rng.randint(*q["options"]))
   d.append((a,tuple((x,rng.randint(1,11)) for x in p)))
  choices=tuple(tuple(choice(N,SHP[a],p,w) for p,w in v) for a,v in d)
  center=tuple(sorted(set().union(*(x.cells for v in choices for x in v))))
  active=[c for c in center if any(0<sum(c in x.cells for x in v)<len(v) for v in choices)]
  if len(active)<8:active=list(center)+[(r,c) for r in range(N) for c in range(N) if (r,c) not in center]
  m=rng.randint(*q["observed"])
  p=rng.sample(active,m+q["latent_probes"])
  obs,pred=tuple(sorted(p[:m])),tuple(sorted(p[m:]))
  hidden=[rng.choice(v).cells for v in choices]
  rhs=tuple(sum(c in u for u in hidden) for c in obs)
  yield "random",make_case(f"artificial{j:02}",f"random-{j%2}",N,d,obs,rhs,pred)

@dataclass(frozen=True)
class Raw:
 label:int
 rhs:int
 coef:tuple
@dataclass(frozen=True)
class Norm:
 label:int
 rhs:int
 coef:tuple
 vars:tuple
 span:int
@dataclass
class Work:
 node_cap:int
 add_cap:int
 tries:int=0
 additions:int=0
 data:Counter=field(default_factory=Counter)
 def node(self):
  self.tries+=1
  if self.tries>self.node_cap:raise Cut("node_cap")
 def charge(self,k,n=1):
  self.data[k]+=n
  self.additions+=n
  if self.additions>self.add_cap:raise Cut("arithmetic_cap")
 def trace(self):
  return {"node_cap":self.node_cap,"attempted_nodes":self.tries,"arith_work_sum":self.additions,**self.data}

class Cut(Exception):pass
class Contradict(Exception):pass

def raw_rows(c):
 return tuple(Raw(k,r,tuple(tuple(int(q in v.cells) for v in op) for op in c.opts))
              for k,(q,r) in enumerate(zip(c.obs,c.rhs,strict=True)))

def contrast(raw,anchor,work):
 assert anchor in raw
 result=[]
 for r in raw:
  if r==anchor:continue
  work.charge("basis_coeff_subtracts",sum(map(len,r.coef))+1)
  result.append(Raw(r.label,r.rhs-anchor.rhs,tuple(tuple(x-y for x,y in zip(a,b,strict=True))
                                                 for a,b in zip(r.coef,anchor.coef,strict=True))))
 return result

def norm_rows(rows,D,W):
 out=[];seen={}
 for r in sorted(rows,key=lambda f:f.label):
  cols=[];vs=[];rhs=r.rhs;span=0
  for i,R in enumerate(D):
   W.charge("pre_coeff_visits",len(R))
   a,b=min(r.coef[i][j] for j in R),max(r.coef[i][j] for j in R)
   rhs-=a;span+=b-a
   if b!=a:vs.append(i)
   cols.append(tuple(r.coef[i][j]-a if j in R else 0 for j in range(len(r.coef[i]))))
  if not 0<=rhs<=span:raise Contradict()
  if not vs:continue
  # Whole-row complement is an exact equivalence, shared by both arms.
  flip=tuple(tuple(max(a[j] for j in R)-a[j] if j in R else 0 for j in range(len(a)))
             for a,R in zip(cols,D,strict=True))
  cols=tuple(cols)
  if (span-rhs,flip)<(rhs,cols):rhs=span-rhs;cols=flip
  old=seen.get(cols)
  if old is not None:
   if old!=rhs:raise Contradict()
   continue
  seen[cols]=rhs
  out.append(Norm(r.label,rhs,cols,tuple(vs),span))
 return tuple(out)

def possible(left,right,target,W):
 while left:
  z=left&-left;k=z.bit_length()-1
  W.charge("pre_reach_checks")
  if k<=target and (right>>(target-k))&1:return True
  left^=z
 return False

def extend_bits(prev,values,limit,W):
 x=0
 for v in values:
  W.charge("pre_reach_shifts");x|=prev<<v
 return x&limit

def preprocess(rows,D,W):
 D=[tuple(v) for v in D]
 while True:
  nn=norm_rows(rows,D,W)
  to_delete=[set() for _ in D]
  for q in nn:
   J=q.vars
   vs=[sorted({q.coef[i][p] for p in D[i]}) for i in J]
   n=len(J)
   lim=(1<<(q.rhs+1))-1
   A=[1];B=[1]*(n+1)
   for V in vs:A.append(extend_bits(A[-1],V,lim,W))
   if not (A[-1]>>q.rhs)&1:raise Contradict()
   for t in range(n-1,-1,-1):B[t]=extend_bits(B[t+1],vs[t],lim,W)
   for t,i in enumerate(J):
    bad={v for v in vs[t] if not possible(A[t],B[t+1],q.rhs-v,W)}
    to_delete[i].update(j for j in D[i] if q.coef[i][j] in bad)
  if not any(to_delete):return tuple(D),nn
  D=[tuple(j for j in v if j not in dead) for v,dead in zip(D,to_delete,strict=True)]
  if not all(D):raise Contradict()

def comps(n,nn):
 par=list(range(n))
 def root(a):
  while par[a]!=a:
   par[a]=par[par[a]];a=par[a]
  return a
 for r in nn:
  for i in r.vars[1:]:par[root(i)]=root(r.vars[0])
 V={}
 for i in range(n):V.setdefault(root(i),[]).append(i)
 out=sorted((tuple(v) for v in V.values()),key=lambda g:g[0])
 own={k:i for i,v in enumerate(out) for k in v}
 R=[[] for _ in out]
 for r in nn:
  t=own[r.vars[0]]
  assert all(own[k]==t for k in r.vars)
  R[t].append(r)
 return tuple((v,tuple(q)) for v,q in zip(out,R,strict=True))

@dataclass
class F:
 n:int
 w:int
 may:int
 must:int
 loc:dict
@dataclass(frozen=True)
class Atom:
 hard:tuple
 proj:tuple
 n:int
 w:int
 may:int
 must:int
 loc:dict

def product(a,b,W):
 if not a.n or not b.n:raise AssertionError("the zero family is not a factor")
 W.charge("family_multiplications",2+2*(len(a.loc)+len(b.loc)))
 z={k:(v[0]*b.n,v[1]*b.w) for k,v in a.loc.items()}
 for k,v in b.loc.items():
  assert k not in z
  z[k]=(v[0]*a.n,v[1]*a.w)
 return F(a.n*b.n,a.w*b.w,a.may|b.may,a.must|b.must,z)
def absorb(d,k,v,W):
 if k not in d:
  d[k]=F(v.n,v.w,v.may,v.must,dict(v.loc));W.data["table_first_inserts"]+=1;return
 u=d[k]
 W.charge("family_additions",2+2*len(v.loc))
 u.n+=v.n;u.w+=v.w;u.may|=v.may;u.must&=v.must
 for a,b in v.loc.items():
  x,y=u.loc.get(a,(0,0));u.loc[a]=(x+b[0],y+b[1])

def atoms(c,i,D,nn,anchor,W):
 p={}
 for j in D[i]:
  q=c.opts[i][j]
  k=(tuple(r.coef[i][j] for r in nn),
     (anchor.coef[i][j] if anchor is not None else 0,)+tuple(int(u in q.cells) for u in c.probes))
  W.charge("signature_values_read",len(k[0])+len(k[1]))
  p.setdefault(k,[]).append((j,q))
 out=[]
 for (h,t),ls in sorted(p.items()):
  may=0;must=ls[0][1].mask;wi=0
  for j,a in ls:may|=a.mask;must&=a.mask;wi+=a.weight
  W.charge("atom_weight_additions",len(ls))
  out.append(Atom(h,t,len(ls),wi,may,must,{(i,j):(1,a.weight) for j,a in ls}))
 W.data["signature_atoms"]+=len(out)
 return out

def minmax(indices,AA,m):
 return (tuple(sum(min(a.hard[d] for a in AA[j]) for j in indices) for d in range(m)),
         tuple(sum(max(a.hard[d] for a in AA[j]) for j in indices) for d in range(m)))

def visit(indices,AA,rhs,external,W):
 n=len(indices);m=len(rhs)
 extlo,exthi=external
 lo=[None]*n+[extlo];hi=[None]*n+[exthi]
 for z in range(n-1,-1,-1):
  A=AA[indices[z]]
  W.charge("dfs_bound_additions",2*m)
  lo[z]=tuple(min(p.hard[d] for p in A)+lo[z+1][d] for d in range(m))
  hi[z]=tuple(max(p.hard[d] for p in A)+hi[z+1][d] for d in range(m))
 out={}
 stack=[]
 def rec(z,h,p):
  W.node()
  W.charge("dfs_residual_checks",m)
  if any(not h[i]+lo[z][i]<=rhs[i]<=h[i]+hi[z][i] for i in range(m)):
   return
  if z==n:
   a=F(1,1,0,0,{})
   for v in stack:
    a=product(a,v,W)
   if h not in out:out[h]={}
   absorb(out[h],p,a,W)
   return
  for A in AA[indices[z]]:
   stack.append(A)
   W.charge("dfs_vector_additions",m+len(p))
   rec(z+1,tuple(x+y for x,y in zip(h,A.hard,strict=True)),tuple(x+y for x,y in zip(p,A.proj,strict=True)))
   stack.pop()
 rec(0,(0,)*m,(0,0,0))
 W.data["half_or_leaf_keys"]+=sum(map(len,out.values()))
 return out

def poly(group,nn,c,D,anchor,W,mitm=False):
 A={i:atoms(c,i,D,nn,anchor,W) for i in group}
 rx=tuple(q.rhs for q in nn)
 m=len(rx)
 order=sorted(group,key=lambda i:(-len(A[i]),i))
 if not mitm:
  return visit(order,A,rx,((0,)*m,(0,)*m),W).get(rx,{})
 G=[[],[]];lc=[1,1]
 for i in order:
  d=int(lc[1]<lc[0])
  G[d].append(i);lc[d]*=len(A[i])
 L=visit(G[0],A,rx,minmax(G[1],A,m),W)
 R=visit(G[1],A,rx,minmax(G[0],A,m),W)
 out={}
 for h,x in L.items():
  W.charge("mitm_complement_digits",m)
  y=R.get(tuple(t-s for s,t in zip(h,rx,strict=True)),{})
  for (p,a),(q,b) in it.product(x.items(),y.items()):
   W.charge("mitm_matched_terms");W.charge("polynomial_index_additions",3)
   absorb(out,tuple(i+j for i,j in zip(p,q,strict=True)),product(a,b,W),W)
 return out

def finish(groups,c,D,anchor,W,mitm=False):
 P={(0,0,0):F(1,1,0,0,{})}
 r0=anchor.rhs if anchor is not None else 0
 for v,q in groups:
  V=poly(v,q,c,D,anchor,W,mitm=mitm)
  out={}
  for (x,a),(y,b) in it.product(P.items(),V.items()):
   W.charge("outer_term_pairs")
   W.charge("polynomial_index_additions",3)
   ij=tuple(i+j for i,j in zip(x,y,strict=True))
   if ij[0]>r0:continue
   absorb(out,ij,product(a,b,W),W)
  W.charge("outer_keys_written",len(out))
  P=out
  if not P:return {}
 return {key[1:]:v for key,v in P.items() if key[0]==r0}

def canonical(hist):
 d=[]
 for p,a in sorted(hist.items()):
  d.append([list(p),a.n,a.w,a.may,a.must,
            [[i,j,n,w] for (i,j),(n,w) in sorted(a.loc.items())]])
 raw=json.dumps(d,separators=(",",":"),ensure_ascii=True)
 return hashlib.sha256(raw.encode()).hexdigest()

def projection(hist):
 n=sum(x.n for x in hist.values())
 w=sum(x.w for x in hist.values())
 if not n:
  assert w==0
  return {"count":0,"weight":0,"outcomes":0,"weighted_remaining_support_uncertainty":None,
          "weight_for_unique_support_after_pair":0}
 assert w>0
 uncertainty=sum(a.w*(a.may&~a.must).bit_count() for a in hist.values())
 return {"count":n,"weight":w,"outcomes":len(hist),
         "weighted_remaining_support_uncertainty":str(Fraction(uncertainty,w)),
         "weight_for_unique_support_after_pair":sum(a.w for a in hist.values() if a.may==a.must),
         "by_pair":[[list(p),a.n,a.w,(a.may&~a.must).bit_count()] for p,a in sorted(hist.items())]}

def brute(c,rule="original",ai=0):
 # Independent count: physical cell sets, complete labelled combinations, no graph/projection
 # branch, min shift, signature, DP or multiplicative family combination from the tested code.
 hs={}
 ids=[tuple(range(len(g))) for g in c.opts]
 world_ct=math.prod(map(len,ids))
 for js in it.product(*ids):
  v=[c.opts[i][j] for i,j in enumerate(js)]
  count=tuple(sum(u in s.cells for s in v) for u in c.obs)
  if rule=="original":
   valid=count==c.rhs
  else:
   valid=all(count[q]-count[ai]==c.rhs[q]-c.rhs[ai] for q in range(len(c.obs)) if q!=ai)
   if rule=="delta+anchor":valid=valid and count[ai]==c.rhs[ai]
  if not valid:continue
  w=math.prod(p.weight for p in v)
  U=set().union(*(p.cells for p in v))
  key=tuple(sum(u in s.cells for s in v) for u in c.probes)
  if key not in hs:hs[key]=[0,0,set(),U.copy(),{}]
  a=hs[key]
  a[0]+=1;a[1]+=w;a[2]|=U;a[3]&=U
  for i,j in enumerate(js):
   n0,w0=a[4].get((i,j),(0,0));a[4][i,j]=(n0+1,w0+w)
 def mask(U):return sum(1<<(i*c.N+j) for i,j in U)
 return {k:F(n,w,mask(a),mask(b),loc) for k,(n,w,a,b,loc) in hs.items()},world_ct

def eval_arm(kind,c,raw_keep,Dkeep,nn_keep,anchor,cap,arith):
 W=Work(cap,arith)
 status="complete"
 z=None
 shape={}
 try:
  if kind=="old_strict":
   D=Dkeep;q=nn_keep;ar=None;group=comps(len(D),q)
   ne=nn_keep
  else:
   rest=(tuple(r for r in raw_keep if r!=anchor) if kind=="no_delta" else
         tuple(contrast(raw_keep,anchor,W))) if anchor is not None else tuple(raw_keep)
   D,ne=preprocess(rest,Dkeep,W)
   group=comps(len(D),ne)
   ar=anchor
  W.data["component_factor_incidences"]=sum(len(x.vars) for x in ne)
  shape={"largest_cluster":max(len(v) for v,_ in group),
         "clusters":len(group),"residual_rows":len(ne),
         "max_row_span":max((r.span for r in ne),default=0),
         "valid_local_option_slots":sum(map(len,D))}
  z=finish(group,c,D,ar,W,mitm=(kind=="old_strict"))
 except Contradict:
  z={}
 except Cut as e:
  status=str(e);z=None
 return {"status":status,"shape":shape,"work":W.trace(),"value":z}

def row_width(c,rows,ds):
 return max((sum(max(r.coef[i][j] for j in D)-min(r.coef[i][j] for j in D)
                 for i,D in enumerate(ds)) for r in rows),default=0)

def evaluate(c,lane,f):
 fcap=f["work_configuration"]["full_node_cap"];arith=f["work_configuration"]["percasetuple"]
 Caps=[fcap]+(f["work_configuration"]["limited_caps"] if lane in f["work_configuration"]["limited_mass"] else [])
 rb=raw_rows(c)
 original,n=brute(c)
 # Strong preprocessing is shared; mathematical equivalence is also verified without it.
 D=tuple(tuple(range(len(v))) for v in c.opts)
 W=Work(fcap,arith)
 common="complete"
 try:
  O,n0=preprocess(rb,D,W)
 except Contradict:
  O,n0=D,()
  common="inconsistent"
 except Cut:
  O,n0=D,()
  common="unknown"
 chosen=min(n0,key=lambda x:(-len(x.vars),c.obs[x.label])).label if n0 else 0
 q0=rb[chosen]
 ka=brute(c,"delta+anchor",chosen)[0]
 assert canonical(original)==canonical(ka) and projection(original)==projection(ka)
 extra={}
 if c.key=="anchor-essential-6-vs-16":
  ka0=brute(c,"delta+anchor",0)[0];dropped=brute(c,"delta",0)[0]
  a=projection(ka0);a2=projection(dropped)
  assert (a["count"],a2["count"],a["weight"],a2["weight"])==(6,16,5572,14112)
  extra["hand_anchor_drop"]={"anchor_label":0,"with_anchor":a,"without_anchor":a2}
 if c.key=="revives-dense-negative":
  assert chosen==0 and projection(original)["count"]==2
 if c.key=="impossible-hard-equality":assert not original
 actual_keep=tuple(rb[k.label] for k in n0)
 anchor=q0 if n0 else None
 dx=contrast(rb,q0,Work(fcap,arith))
 # These widths are measured from the declared legal position domains, prior to GAC.
 max_amp=max((max(d)-min(d) for r in dx for d in r.coef),default=0)
 if c.key=="single-label-minus-zero-plus":
  chk=contrast(rb,rb[0],Work(fcap,arith))
  assert any(-1 in d and 1 in d for r in chk for d in r.coef)
  extra["one_label_offset_span_two"]=True
 if c.key=="fixed-negative-block-offset":
  ff=contrast(rb,rb[0],Work(fcap,arith))
  assert any(r.coef[-1]==(-1,) for r in ff)
  extra["negative_constant_shift"]=True
 result=[]
 target_hash=canonical(original)
 for cap in Caps:
  rows={}
  for mode in ("old_strict","no_delta","difference"):
   if common!="complete":
    v={} if common=="inconsistent" else None
    assert common!="inconsistent" or not original
    a={"status":"complete" if v is not None else "shared_preprocess_unknown","shape":{},
       "work":Work(cap,arith).trace(),"value":v}
   else:
    a=eval_arm(mode,c,actual_keep,O,n0,anchor,cap,arith)
   v=a.pop("value")
   if v is not None:
    a["projection_sha"]=canonical(v)
    assert a["projection_sha"]==target_hash,(c.key,mode,cap)
    assert projection(v)==projection(original)
   else:assert a["status"]!="complete"
   rows[mode]=a
  G=rows["difference"]["shape"].get("largest_cluster");B=rows["no_delta"]["shape"].get("largest_cluster")
  if common!="complete":reason="common_"+common
  elif len(n0)<3:reason="too_few_distinct_hard_rows"
  elif G is None or B is None:reason="graph_unavailable_at_cap"
  elif G>=B:reason="no_strict_graph_reduction"
  elif rows["difference"]["status"]!="complete":reason="difference_incomplete_at_cap"
  elif not original:reason="zero_hard_worlds"
  else:reason="structure_ready_artificial_only"
  rescue=(reason=="structure_ready_artificial_only" and rows["no_delta"]["status"]!="complete"
          and rows["old_strict"]["status"]!="complete")
  result.append({"node_cap":cap,"shape_gate":reason,"double_rescue":rescue,"arms":rows,
                 "protected_actual_solver":"unchanged"})
 if c.key=="revives-dense-negative":
  y=result[0]
  assert y["arms"]["no_delta"]["shape"]["largest_cluster"]==3
  assert y["arms"]["difference"]["shape"]["largest_cluster"]==4
  assert y["shape_gate"]=="no_strict_graph_reduction"
 if c.key=="strong-preprocessing-redundancy":assert len(n0)==1
 return {"id":c.key,"lane":lane,"family":c.family,"labels":len(D),"cartesian_space":n,
         "anchor_public_index":chosen,"original_raw_row_width":row_width(c,rb,D),
         "contrast_raw_row_width":row_width(c,dx,D),"max_signed_single_label_width":max_amp,
         "shared_preprocess_work":W.trace(),"shared_preprocess_status":common,
         "original_distinct_rows_after_common_gac":len(n0),"brute_projection_sha":target_hash,
         "raw_basis_comparison":"exact_counts_positive_weights_probabilities_support_and_location_margins",
         "independent_projection":projection(original),"arm_probes":result,"extra":extra}

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument("artificial_fixture",nargs="?",type=Path)
 cfg=p.parse_args()
 b=cfg.artificial_fixture.read_bytes() if cfg.artificial_fixture else os.environ["AHC030_ARTIFICIAL_FIXTURE"].encode()
 f=json.loads(b)
 assert f["schema"]=="ahc030-anchored-hard-contrast-artificial-v1"
 summaries={}; slim=[]; full_named={}
 named_count=0
 for g,c in fixtures(f):
  a=evaluate(c,g,f)
  if g=="hand":
   full_named[c.key]=a
   named_count+=1
  d={"id":a["id"],"lane":g,"family":a["family"],"labels":a["labels"],
     "cartesian_space":a["cartesian_space"],"brute_count":a["independent_projection"]["count"],
     "brute_weight":a["independent_projection"]["weight"],"raw_basis_sha":a["brute_projection_sha"],
     "hard_rows":a["original_distinct_rows_after_common_gac"],
     "max_signed_span":a["max_signed_single_label_width"],
     "common_work":a["shared_preprocess_work"]["arith_work_sum"],"caps":{}}
  for r in a["arm_probes"]:
   cap=r["node_cap"]
   tag=f"{g}:{cap}"
   bucket=summaries.setdefault(tag,{"n":0,"gate":Counter(),"rescued":0,"rescue_families":set(),
                   "old_strict":Counter(),"no_delta":Counter(),"difference":Counter(),
                   "equal_work_paired_completed":0,"btree_nodes_when_both_complete":0,
                   "ctree_nodes_when_both_complete":0,"b_arithmetic_when_both_complete":0,
                   "c_arithmetic_when_both_complete":0})
   bucket["n"]+=1;bucket["gate"][r["shape_gate"]]+=1
   if r["double_rescue"]:
    bucket["rescued"]+=1
    bucket["rescue_families"].add(c.family)
   A=r["arms"]
   d["caps"][cap]={"gate":r["shape_gate"],"rescued":r["double_rescue"]}
   for k,u in A.items():
    w=u["work"]; s=u["shape"]
    bucket[k][u["status"]]+=1
    bucket[k]["attempted_nodes_sum"]+=w["attempted_nodes"]
    bucket[k]["all_arith_work_sum"]+=w["arith_work_sum"]
    bucket[k]["family_additions_sum"]+=w.get("family_additions",0)
    bucket[k]["outer_term_pairs_sum"]+=w.get("outer_term_pairs",0)
    bucket[k]["polynomial_index_additions_sum"]+=w.get("polynomial_index_additions",0)
    bucket[k]["basis_coeff_subtracts_sum"]+=w.get("basis_coeff_subtracts",0)
    d["caps"][cap][k]=[u["status"],w["attempted_nodes"],w["arith_work_sum"],
                       w.get("family_additions",0),w.get("outer_term_pairs",0),
                       s.get("largest_cluster"),s.get("max_row_span")]
   U,V=A["no_delta"],A["difference"]
   if U["status"]==V["status"]=="complete":
    bucket["equal_work_paired_completed"]+=1
    bucket["btree_nodes_when_both_complete"]+=U["work"]["attempted_nodes"]
    bucket["ctree_nodes_when_both_complete"]+=V["work"]["attempted_nodes"]
    bucket["b_arithmetic_when_both_complete"]+=U["work"]["arith_work_sum"]
    bucket["c_arithmetic_when_both_complete"]+=V["work"]["arith_work_sum"]
  slim.append(d)
 assert named_count==6 and len(slim)==57
 distinct_rescue=set.union(*(v["rescue_families"] for v in summaries.values()))
 for v in summaries.values():v["rescue_families"]=sorted(v["rescue_families"])
 print(json.dumps({"scope":"artificial_only_geometry_hard_dig_equations_unmeasured",
                    "fixture_sha":hashlib.sha256(b).hexdigest(),
                    "distinct_artificial":len(slim),"all_exact_projection_mismatches":0,
                    "official_runs":0,"natural_runs":0,"timed_runs":0,
                    "identified_rescue_families":sorted(distinct_rescue),
                    "advance_evidence_only_if_two_geometry_families":len(distinct_rescue)>=2,
                    "adopt":False,"hand":full_named,"aggregates":summaries,
                    "compact_case_metric_order":["status","nodes","arith_sum","family_add","outer_pairs",
                                                 "largest_cluster","row_span"],
                    "rows":slim},sort_keys=True,separators=(",",":")))

if __name__=="__main__":
 main()
