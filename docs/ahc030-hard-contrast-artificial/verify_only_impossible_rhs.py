
#!/usr/bin/env python3
import sys,types,itertools,hashlib,math,json
from pathlib import Path
def load(n,code):
 m=types.ModuleType(n);sys.modules[n]=m;exec(compile(code,n,"exec"),m.__dict__);return m
if len(sys.argv)!=5:
 raise SystemExit("usage: verify_only_impossible_rhs.py V1.py V2.py FIXTURE.json PATCH_METADATA.json")
a,b,f,p=(Path(x).read_bytes().decode("utf-8") for x in sys.argv[1:])
pins=json.loads(p)
for k,d in [("prior_source_sha256",a),("new_source_sha256",b),("fixture_sha256",f)]:
 assert hashlib.sha256(d.encode()).hexdigest()==pins[k]
before='rhs=(S+extra,S+y-(mode=="unsat"),S+z)'
after='rhs=(S+extra,S-1 if mode=="unsat" else S+y,S+z)'
assert a.count(before)==1 and a.replace(before,after)==b
A=load("audit_old_artificial_fixture",a);B=load("audit_fixed_artificial_fixture",b)
FA=list(A.fixtures(json.loads(f)));FB=list(B.fixtures(json.loads(f)))
def signature(item,no_rhs=False):
 tag,c=item
 return tag,c.key,c.family,c.N,tuple(tuple((x.cells,x.mask,x.weight) for x in lab) for lab in c.opts),c.obs,tuple() if no_rhs else c.rhs,c.probes
changed=[]
for v,w in zip(FA,FB,strict=True):
 if signature(v)!=signature(w):changed.append((v,w))
assert len(FA)==len(FB)==57 and len(changed)==1
v,w=changed[0];assert v[1].key==w[1].key=="impossible-hard-equality" and signature(v,True)==signature(w,True)
def direct(c):
 n=z=0
 for fields in itertools.product(*c.opts):
  response=tuple(sum(q in u.cells for u in fields) for q in c.obs)
  if response==c.rhs:n+=1;z+=math.prod(x.weight for x in fields)
 return {"old_dig_rhs":c.rhs,"labelled_count":n,"positive_integer_weight":z}
d1,d2=map(direct,(v[1],w[1]))
assert (d1["labelled_count"],d2["labelled_count"])==(6,0)
assert (d1["positive_integer_weight"],d2["positive_integer_weight"])==(1592,0)
print(json.dumps({"one_source_line":True,"unchanged_artificial":56,"affected_artificial":1,"before":d1,"after":d2},separators=(",",":"),sort_keys=True))
