"""Read completed ledgers and transcripts after the run only.
python3 manual/order_audit.py --held
python3 manual/order_audit.py --official path/to/previous/formal/solver
python3 manual/order_audit.py --ledger-only
No solver is run.  True weights are used by the checker only.
"""
import argparse,bisect,csv,gzip,hashlib,io,itertools,json,math
from pathlib import Path
pa=argparse.ArgumentParser();g=pa.add_mutually_exclusive_group(required=True)
g.add_argument('--held',action='store_true');g.add_argument('--official',type=Path)
g.add_argument('--ledger-only',action='store_true');a=pa.parse_args()
sha=lambda b:hashlib.sha256(b).hexdigest()
def load(p):return json.loads(Path(p).read_text())
def rows(p):
 f=Path(p)
 if f.exists():return list(csv.DictReader(f.open()))
 r=[]
 for f in sorted(f.parent.glob(f.stem+'.part??.csv')):r.extend(csv.DictReader(f.open()))
 assert r,p
 return r
def rank_counts(n,q,w,v,u):
 # The independently reconstructed positions come from the *recorded*
 # pairwise answers. The balancing queries begin at v[r] and u[k].
 signs={};r=0
 def lt(i,j):
  nonlocal r
  assert v[r]==f'1 1 {i} {j}'.encode();r+=1
  assert (i,j) not in signs
  z=(w[i]>w[j])-(w[i]<w[j])
  signs[i,j]=z;signs[j,i]=-z
  return z<0 or z==0 and i<j
 def fj(ids):
  if len(ids)<=1:return ids
  mate={};hi=[]
  for i,j in zip(ids[::2],ids[1::2]):
   if lt(j,i):i,j=j,i
   mate[j]=i;hi.append(j)
  hi=fj(hi)
  todo=[mate[k]for k in hi]+([ids[-1]]if len(ids)%2 else [])
  z=[todo[0]]+hi
  start,end=1,3
  while start<len(todo):
   for j in reversed(range(start,min(end,len(todo)))):
    l=0;h=z.index(hi[j])if j<len(hi)else len(z)
    while l<h:
     mid=(l+h)//2
     if lt(todo[j],z[mid]):h=mid
     else:l=mid+1
    z.insert(l,todo[j])
   start,end=end,end+start*2
  return z
 sorted_ids=fj(list(range(n)))
 assert sorted_ids==sorted(range(n),key=w.__getitem__)
 ranks=[0]*n
 for i,j in itertools.pairwise(sorted_ids):
  s=signs[i,j];assert s<=0
  ranks[j]=ranks[i]-s
 cap=q-q//3;k=0;buckets=[(list(range(n)),False)]
 assert r<=sum(((3*i-1)//4).bit_length() for i in range(1,n+1))<=cap
 while k<cap:
  size,i=max([(len(ids),-z)for z,(ids,done)in enumerate(buckets)
             if not done and 1<len(ids)<=cap-k+1],default=(0,0))
  if not size:break
  i=-i
  ids=buckets[i][0];pivot=int(u[k].split()[3]);assert pivot in ids
  lo=[];eq=[pivot];hi=[]
  for x in ids:
   if x==pivot:continue
   assert u[k]==f'1 1 {x} {pivot}'.encode();k+=1
   a=(ranks[x]>ranks[pivot])-(ranks[x]<ranks[pivot])
   b=(w[x]>w[pivot])-(w[x]<w[pivot])
   assert a==b
   (lo if a<0 else hi if a>0 else eq).append(x)
  buckets[i:i+1]=[(g,f)for g,f in [(lo,False),(eq,True),(hi,False)]if g]
 partial=sum(len({ranks[i] for i in ids})>1 for ids,_ in buckets)
 # Compare the old suffix without counting a run of repeats as productive queries.
 common=0
 for x,y in zip(v[r:-1],u[k:-1]):
  if x!=y:break
  common+=1
 old_active_length=q-k
 while old_active_length and u[k+old_active_length-1]==b'1 1 0 1':old_active_length-=1
 return dict(k=k,r=r,saving=k-r,partial=partial,same_prefix=common,old_nonpadding=old_active_length,
             kept=int(common>=old_active_length),same_assignment=int(v[-1]==u[-1]))
def collect(formal):
 if formal:
  p=load('formal/paired.json');assert p['rank']==load('formal/independent.json')
  for f,h in p['tables_sha256'].items():
   assert sha(Path(f).read_bytes())==h
   for x in rows(f):
    if int(x['D'])<3 or int(x['Q'])<10*int(x['N']):continue
    file=x['file'];suffix=file+'.txt.gz'
    prev=Path('formal/base') if load('formal/scope.json')['full_old']else a.official
    yield 'official',x,Path('formal/in',file+'.txt'),prev/suffix,Path('formal/solver',suffix)
 else:
  for tag in ('hold-natural','hold-eligible','stress'):
   cases={}
   for z in rows('results/'+tag+'.csv'):
    if int(z['D'])<3 or int(z['Q'])<10*int(z['N']):continue
    x=cases.setdefault(z['file'],{k:z[k]for k in ('file','N','D','Q','input_sha256')})
    role={'base':'incumbent','solver':'candidate'}.get(z['arm'])
    if role:
     x[role+'_output_sha256']=z['output_sha'];x[role+'_score']=z['score']
   for file,x in cases.items():
    d=Path('out',tag);suffix='0-'+file+'.txt.gz'
    yield tag,x,Path('dev',tag,file+'.txt'),d/'base'/suffix,d/'solver'/suffix
def store(p,b):
 f=Path('manual',p)
 if f.exists():assert f.read_bytes()==b
 else:assert not a.ledger_only;f.write_bytes(b)
def calc(root,formal):
 if not a.ledger_only:
  writer=None;out=io.StringIO()
  for tag,x,path,old,new in collect(formal):
   data=path.read_bytes();u=gzip.decompress(old.read_bytes());v=gzip.decompress(new.read_bytes())
   assert sha(data)==x['input_sha256']and sha(u)==x['incumbent_output_sha256']and sha(v)==x['candidate_output_sha256']
   n,d,q,*w=map(int,data.split());u=u.splitlines();v=v.splitlines()
   assert len(w)==n and len(u)==len(v)==q+1
   z=dict(tag=tag,file=x['file'],n=n,d=d,q=q,old=int(x['incumbent_score']),new=int(x['candidate_score']),**rank_counts(n,q,w,v,u))
   if formal:z.update(added_delta=int(x['candidate_added'])-int(x['incumbent_added']))
   if writer is None:writer=csv.DictWriter(out,fieldnames=z,lineterminator='\n');writer.writeheader()
   writer.writerow(z)
  store(root+'.csv',out.getvalue().encode())
 pp=[]
 for row in rows('manual/'+root+'.csv'):
  z={k:v if k in ('file','tag')else int(v)for k,v in row.items()}
  assert z['saving']==z['k']-z['r'];pp.append(z)
 if formal:
  q=load('formal/paired.json')['paired']['active'];assert len(pp)==q['n']
  assert sum(x['old']for x in pp)==q['score']['old']and sum(x['new']for x in pp)==q['score']['new']
  assert sum(x['added_delta']for x in pp)==q['added']['delta']
 else:
  q=load('gate.json')['panels']['base']
  for t in q:
   z=[x for x in pp if x['tag']==t]
   assert len(z)==q[t]['n'] and sum(x['new']for x in z)==q[t]['candidate'] and sum(x['old']for x in z)==q[t]['base']
 def stats(p):
  z={k:sum(x[k]for x in p)for k in ('k','r','saving','kept','same_assignment','old','new')}
  z.update(n=len(p),win=sum(x['new']<x['old']for x in p),tie=sum(x['new']==x['old']for x in p),loss=sum(x['new']>x['old']for x in p),
           incomplete=sum(x['partial']>0 for x in p),worst=max((x['new']-x['old']for x in p),default=None))
  if formal:z.update(added_delta=sum(x['added_delta']for x in p))
  return z
 groups={'all':stats(pp),'positive':stats([x for x in pp if x['saving']>0]),
         'none':stats([x for x in pp if not x['saving']]),'negative':stats([x for x in pp if x['saving']<0])}
 store(root+'.json',(json.dumps(groups,indent=2)+'\n').encode());print(root,groups)
for formal in (False,True):
 stem='order-'+('official'if formal else 'held')
 if (a.ledger_only and Path('manual',stem+'.json').exists())or a.official and formal or a.held and not formal:
  calc(stem,formal)
