"""Optional post-hoc test on prior dev answers only (no official files).
Run from the study root with the original out/joined-* and development inputs.
Never sends true weights into the replay binary or replaces a published run.
"""
from pathlib import Path
import csv,gzip,json,subprocess,tempfile,hashlib,io,argparse
def sha(b):return hashlib.sha256(b).hexdigest()
def rows(p):return list(csv.DictReader(Path(p).open()))
def emit(p,b):
 p=Path('manual',p)
 if p.exists():assert p.read_bytes()==b
 else:p.write_bytes(b)
p=argparse.ArgumentParser();p.add_argument('original_dev',type=Path)
a=p.parse_args()
src=Path('solver.cpp').read_text()
m=json.loads(Path('FREEZE.json').read_bytes())
assert sha(src.encode())==m['source_sha256']
mark="        pivot25::auction(b,scale,book,rng,stop);"
assert src.count(mark)==1
src=src.replace(mark,"""        std::cout<<"#tail";
        for(int g:b.where)std::cout<<' '<<g;
        std::cout<<'\\n';
"""+mark)
# Working only with a test copy, not a different candidate or any adoption run.
buf=io.StringIO();writer=None;rec=[]
with tempfile.TemporaryDirectory()as folder:
 cpp=Path(folder,'test.cpp');exe=Path(folder,'replay')
 cpp.write_text(src)
 subprocess.run(['g++','-std=gnu++23','-DAHC025_CERT_DIAGNOSTICS',cpp,'-o',exe],check=True)
 for key in ('A','B'):
  records=rows('results/joined-'+key+'.csv')
  logs={z['file']:z for z in rows('checks/audit-'+key+'-'+('mixed-A'if key=='A'else'dev-B')+'-count.csv')if z['arm']=='auction'}
  for z in records:
   if z['arm']!='solver':continue
   x=z['file'];raw=gzip.decompress(Path('out','joined-'+key,'solver','0-'+x+'.txt.gz').read_bytes())
   datum=(a.original_dev/key/(x+'.txt')).read_bytes();assert sha(raw)==z['output_sha']and sha(datum)==z['input_sha256']
   n,d,q,*w=map(int,datum.split());assert len(w)==n
   lines=raw.splitlines();signs=bytearray()
   for t in lines[:-1]:
    l,r,*ids=map(int,t.split())
    c=sum(w[i]for i in ids[:l])-sum(w[i]for i in ids[l:])
    signs.append(62 if c>0 else 60 if c<0 else 61)
   assert len(signs)==q and sha(signs)==z['answer_sha']
   # Only header and pre-recorded responses. Discard any mismatching path.
   run=subprocess.run([exe],input=f'{n} {d} {q}\n'.encode()+signs,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=4)
   seq=run.stdout.splitlines()
   matches=run.returncode==0 and [y for y in seq if not y.startswith(b'#')]==lines
   commits=0;energy=0;small=0;full=0
   if matches:
    state=None
    for msg in seq:
     if msg.startswith(b'#tail '):
      assert state is None
      state=list(map(int,msg.split()[1:]))
      assert len(state)==n and set(state)==set(range(d))
     if state is None or not msg.startswith(b'#m '):continue
     h,l,s,t,*ids=map(int,msg.split()[1:]);assert h!=l and s+t==len(set(ids))==len(ids)
     assert all(state[i]==h for i in ids[:s])and all(state[i]==l for i in ids[s:])
     A=sum(w[i]for i in range(n)if state[i]==h);B=sum(w[i]for i in range(n)if state[i]==l)
     for i in ids[:s]:state[i]=l
     for i in ids[s:]:state[i]=h
     P=sum(w[i]for i in range(n)if state[i]==h);Q=sum(w[i]for i in range(n)if state[i]==l)
     assert P>0 and Q>0 and A+B==P+Q
     diff=A*A+B*B-P*P-Q*Q
     assert diff==2*(A-P)*(P-B)>0
     energy+=diff;commits+=1;small+=int(len(ids)==1);full+=int(len(ids)>2)
    if state is not None:assert state==list(map(int,lines[-1].split()))
    assert commits==int(logs[x]['commits'])
   row=dict(panel=key,file=x,identical=int(matches),commits=commits,single=small,more_than_two=full,energy_drop=energy)
   if writer is None:writer=csv.DictWriter(buf,fieldnames=row.keys(),lineterminator='\n');writer.writeheader()
   rec.append(row);writer.writerow(row)
assert len(rec)==156
emit('move-replay.csv',buf.getvalue().encode())
data=dict(solver=m['source_sha256'],diagnostics_sha256=sha(src.encode()),cases=len(rec),
          **{k:sum(z[k]for z in rec)for k in ['identical','commits','single','more_than_two','energy_drop']},
          unmatched=[z['panel']+'/'+z['file']for z in rec if not z['identical']])
emit('move-replay.json',(json.dumps(data,indent=2)+'\n').encode())
print(data)
