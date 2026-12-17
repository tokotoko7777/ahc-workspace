"""Instrumentation on existing development inputs only. No fitting or adoption."""
import argparse,csv,hashlib,json,math,os,statistics,subprocess,sys
from pathlib import Path
sys.path.insert(0,'.')
from run import test,sha,score
from evidence import data,eligible
p=argparse.ArgumentParser()
p.add_argument('--cpu',type=int,default=8)
p.add_argument('--limit',type=int,default=100)
p.add_argument('--tag',choices=['naturalA','naturalB'],default='naturalA')
p.add_argument('--root',type=Path,default=Path('extra-research'))
a=p.parse_args()
os.sched_setaffinity(0,{a.cpu})
previous=data((['naturalA-old']if a.tag=='naturalA'else ['naturalB'])+[a.tag+'-c'])
keys=[k for k,r in previous['base'].items() if eligible(r)][:a.limit]
assert keys and len(keys)==a.limit
freeze=json.loads(Path('FREEZE.json').read_bytes())
build=Path('build');build.mkdir(exist_ok=True)
for arm,source in [('base','incumbent.cpp'),('solver','solver.cpp')]:
 assert sha(Path(source).read_bytes())==freeze['files'][source]
 target=build/('trace-'+arm)
 if not target.is_file() or target.stat().st_mtime < Path(source).stat().st_mtime:
  subprocess.run(['g++','-std=gnu++23','-DAHC025_CERT_DIAGNOSTICS',source,'-o',target],check=True)
result=a.root/a.tag;result.mkdir(exist_ok=True)
rows=[]
def parse(r,inp,out):
 n,d,q,*w=map(int,inp.split());assert len(w)==n
 cur=None;t=0;history=[];a0=None;signs=bytearray();two=0;single=0;reassign=0;total=0
 for line in out.splitlines():
  if line.startswith(b'#initial'):
   assert cur is None
   cur=list(map(int,line.split()[1:]));base=cur.copy();a0=t
   v,g=score(w,d,cur);start=v;history.append((t,v))
  elif line.startswith(b'#m '):
   assert cur is not None
   a,b,nx,ny,*items=map(int,line.split()[1:]);assert nx+ny==len(items)==len(set(items)) and a!=b
   l,u=items[:nx],items[nx:]
   assert all(cur[i]==a for i in l)and all(cur[i]==b for i in u)
   gap=g[a]-g[b];amount=sum(w[i]for i in l)-sum(w[i]for i in u);res=gap-amount
   assert amount*res>0
   before=sum(x*x for x in g)
   for i in l:cur[i]=b
   for i in u:cur[i]=a
   old=v;v,g=score(w,d,cur)
   assert before-sum(x*x for x in g)==2*amount*res and v<=old
   history.append((t,v));two+=int(nx+ny>=3);single+=int(nx+ny==1);reassign+=nx+ny;total+=int(old>v)
  elif line.startswith(b'#'):continue
  elif t<q:
   x,y,*item=map(int,line.split())
   assert x and y and x+y==len(item)==len(set(item))
   amount=sum(w[i]for i in item[:x])-sum(w[i]for i in item[x:])
   signs.append(60 if amount<0 else 62 if amount>0 else 61)
   t+=1
  else:
   assert t==q and list(map(int,line.split()))==cur
   t+=1
 assert t==q+1 and sha(bytes(signs))==r['answer_sha']
 assert int(r['score'])==v
 # Include all cost-0 moves enabled before the next paid query.
 phases={f'score{p}':next(value for query,value in reversed(history)if 100*(query-a0)<=p*(q-a0))for p in (25,50,75,100)}
 assert phases['score100']==v
 return dict(file=r['file'],seed=r['seed'],arm=r['arm'],N=n,D=d,Q=q,q_init=a0,q_repair=q-a0,
             initial_sha256=sha(bytes(base)),score_init=start,**phases,commits=len(history)-1,strict_rounded=total,
             first_move=history[1][0]-a0 if len(history)>1 else -1,single=single,three_or_more=two,item_reassignments=reassign,
             output_sha256=r['output_sha'],answer_sha256=r['answer_sha'])
with (result/'trace.csv').open('x')as f:
 wr=None
 for i,key in enumerate(keys):
  for arm in (['base','solver']if i%2==0 else ['solver','base']):
   r=previous[arm][key];inp=(Path('dev')/a.tag/(r['file']+'.txt')).read_bytes()
   assert sha(inp)==r['input_sha256']
   z,out,err=test('tools/target/release/tester',str(build/('trace-'+arm)),inp)
   assert z['output_sha']==r['output_sha']and z['answer_sha']==r['answer_sha'] and z['score']==int(r['score'])
   rec=parse(r,inp,out);rows.append(rec)
   if wr is None:wr=csv.DictWriter(f,fieldnames=list(rec),lineterminator='\n');wr.writeheader()
   wr.writerow(rec);f.flush()
  if (i+1)%20==0:print('traced',i+1,flush=True)
old,new=[sorted((r for r in rows if r['arm']==arm),key=lambda z:z['file'])for arm in ('base','solver')]
for l,r in zip(old,new,strict=True):
 assert all(l[k]==r[k]for k in ('file','seed','q_init','q_repair','score_init','initial_sha256'))
summary=dict(cohort=a.tag,n=len(old),same_dialogues_as_dev=len(rows),initial_assignments_equal=len(old),phases={},operations={})
for k in ['score_init','score25','score50','score75','score100']:
 d=[y[k]-x[k]for x,y in zip(old,new,strict=True)]
 u,v=sum(x[k]for x in old),sum(y[k]for y in new)
 summary['phases'][k]=dict(old=u,new=v,change_pct=100*(v/u-1),win=sum(x<0 for x in d),tie=d.count(0),loss=sum(x>0 for x in d))
for group in [old,new]:
 summary['operations'][group[0]['arm']]={k:sum(x[k]for x in group)for k in ['q_repair','commits','strict_rounded','single','three_or_more','item_reassignments']}
 summary['operations'][group[0]['arm']]['first_when_any']=statistics.median(r['first_move']for r in group if r['first_move']>=0)
print(json.dumps(summary,indent=2))
(result/'trace.json').write_text(json.dumps(summary,indent=2)+'\n')
