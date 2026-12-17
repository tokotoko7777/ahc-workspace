import argparse,csv,json,math,subprocess
from pathlib import Path
from independent_dense import model
from query_value import paths,conditional
from tapes import Judge
def ncomponents(mask,n):
 out=0
 cells={i for i in range(n*n) if mask>>i&1}
 while cells:
  out+=1;todo=[cells.pop()]
  for i in todo:
   y,x=divmod(i,n)
   for a,b in ((y-1,x),(y+1,x),(y,x-1),(y,x+1)):
    k=a*n+b
    if 0<=a<n and 0<=b<n and k in cells:cells.remove(k);todo.append(k)
 return out
def details(x,r,n):
 K=sum(a[0] for a in x.values());arr=[];mean=0.;worst=0
 for ans,(count,may,must) in sorted(x.items()):
  cells=may^must
  m=cells.bit_count()
  mean+=count/K*m;worst=max(worst,m)
  arr.append(dict(response=ans,count=count,cardinality=m,components=ncomponents(cells,n),
                  possible=hex(may),necessary=hex(must),uncertain=hex(cells)))
 actual=x[r][1]^x[r][2]
 return mean,worst,actual,arr
def main():
 p=argparse.ArgumentParser();p.add_argument('pairs',type=Path);p.add_argument('folder',type=Path)
 p.add_argument('--exe',default='bin/ref-dump');a=p.parse_args()
 a.folder.mkdir(parents=True,exist_ok=False)
 with (a.folder/'by-reply.jsonl').open('w') as js,(a.folder/'summary.tsv').open('w') as f:
  print('cohort\tcase\tseed\tdrill\tgraph_hash\told_expected_uncertain\tnew_expected_uncertain\told_worst_uncertain\tnew_worst_uncertain\tactual_ambiguous_same_shape\tmatching_size_same_reply_different_set\tmatching_size_any_reply_different_set',file=f)
  for r in csv.DictReader(a.pairs.open(),delimiter='\t'):
   root=a.pairs.parent
   data=(root/r['cohort'].removeprefix('tape-')/'in'/f"{r['case']}.txt").read_bytes()
   j=Judge(data)
   pub=(root/r['cohort']/f"{r['case']}.{r['mode']}.pub").read_bytes()
   z=subprocess.run([a.exe,r['drill'],r['component']],input=pub,capture_output=True,check=True,timeout=5)
   fields=set(map(int,z.stdout.decode().splitlines()[3].split()[1:]))
   ps,known,fs,T,g=model(pub,int(r['drill']),fields);via=paths(T,g)
   x=int(r['old_q']);y=int(r['dp_q'])
   c=conditional(ps,fs,T,g,via,x);d=conditional(ps,fs,T,g,via,y)
   old=details(c,j.oil[x],j.n);new=details(d,j.oil[y],j.n)
   delta=[];matched=[]
   for w in old[3]:
    for v in new[3]:
     if w['cardinality']==v['cardinality'] and w['uncertain']!=v['uncertain']:
      delta.append((w['response'],v['response']))
      if w['response']==v['response']:matched.append(w['response'])
   print(*(r[k] for k in 'cohort case seed drill graph_hash'.split()),
         old[0],new[0],old[1],new[1],int(old[2]==new[2]),len(matched),len(delta),sep='\t',file=f,flush=True)
   js.write(json.dumps(dict(seed=r['seed'],drill=r['drill'],old=x,weighted=y,old_responses=old[3],weighted_responses=new[3]))+'\n')
if __name__=='__main__':main()
