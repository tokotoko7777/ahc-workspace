"""After both the aggregate audits only. Check all D=2 transcripts against the signed residual.
Use: python3 manual/split_audit.py path/to/old/formal/solver
With --ledger-only, recompute aggregates from the published evidence without raw data.
"""
import argparse,csv,hashlib,gzip,json,math
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('previous',type=Path,nargs='?')
p.add_argument('--ledger-only',action='store_true')
a=p.parse_args();assert a.ledger_only or a.previous is not None
def load(f):return json.loads(Path(f).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def records(p):return list(csv.DictReader(Path(p).open()))
base=load('formal/paired.json');assert base['rank']==load('formal/independent.json')
cases=[]
for file,h in base['tables_sha256'].items():
 assert sha(Path(file).read_bytes())==h
 cases+=records(file)
assert len(cases)==5000
pick=[r for r in cases if int(r['D'])==2]
assert len(pick)==base['paired']['active']['n']
def closed(x,fmt):
 fp=Path('manual',x)
 data=fmt.encode()
 if fp.is_file():assert data==fp.read_bytes(),fp
 else:assert not a.ledger_only;fp.write_bytes(data)
def check(r,arm,root,w):
 file=r['file'];q=int(r['Q']);n=int(r['N'])
 b=gzip.decompress((root/(file+'.txt.gz')).read_bytes())
 assert sha(b)==r[arm+'_output_sha256']
 lines=[t for t in b.splitlines()if not t.startswith(b'#')]
 assert len(lines)==q+1
 seen=set()
 for t in lines[:-1]:
  left,right,*items=map(int,t.split())
  assert left+right==len(items)==len(set(items))and min(left,right)>0
  assert 0<=min(items)<=max(items)<n
  a=sum(1<<i for i in items[:left]);b=sum(1<<i for i in items[left:])
  seen.add((min(a,b),max(a,b)))
 side=list(map(int,lines[-1].split()));assert len(side)==n and set(side)=={0,1}
 g=abs(sum(x if k else -x for x,k in zip(w,side,strict=True)))
 assert int(r[arm+'_score'])==1+50*g
 return len(seen),g
ledger=Path('manual/d2-ledger.csv')
if not a.ledger_only:
 import io
 out=io.StringIO();writer=None
 for row in pick:
  file=row['file'];x=Path('formal/in',file+'.txt').read_bytes()
  assert sha(x)==row['input_sha256']
  n,d,q,*w=map(int,x.split())
  assert (n,d,q)==tuple(int(row[k])for k in ['N','D','Q'])
  prev=Path('formal/base')if load('formal/scope.json')['full_old']else a.previous
  u,g=check(row,'incumbent',prev,w);v,h=check(row,'candidate',Path('formal/solver'),w)
  bound=max(2*max(w)-sum(w),sum(w)%2)
  assert min(g,h)>=bound and g%2==h%2==bound%2
  r=dict(file=file,N=n,Q=q,old_unique=u,new_unique=v,bound=1+50*bound,
      old_abs=1+50*g,new_abs=1+50*h,old_diff=g,new_diff=h,delta_points=int(row['candidate_added'])-int(row['incumbent_added']))
  if writer is None:
   writer=csv.DictWriter(out,fieldnames=r.keys(),lineterminator='\n');writer.writeheader()
  writer.writerow(r)
 closed('d2-ledger.csv',out.getvalue())
rows=[]
for primary,obs in zip(pick,records(ledger),strict=True):
 assert primary['file']==obs['file']
 z={k:(v if k=='file' else int(v))for k,v in obs.items()}
 assert z['N']==int(primary['N'])and z['Q']==int(primary['Q'])
 z['gap_before']=int(primary['incumbent_winner_added'])-int(primary['incumbent_added'])
 z['gap_after']=int(primary['candidate_winner_added'])-int(primary['candidate_added'])
 assert z['delta_points']==int(primary['candidate_added'])-int(primary['incumbent_added'])
 for k,m in [('old','incumbent'),('new','candidate')]:
  assert 0<z[k+'_unique']<=z['Q']
  assert int(primary[m+'_score'])==z[k+'_abs']==1+50*z[k+'_diff']>=z['bound']
  assert (z[k+'_abs']-z['bound'])%100==0
 rows.append(z)
def audit(rows):
 assert rows;inc=[r['new_abs']-r['old_abs']for r in rows]
 points=[r['delta_points']for r in rows]
 d={k:sum(r[k]for r in rows)for k in ['Q','old_unique','new_unique','old_abs','new_abs','gap_before','gap_after','delta_points']}
 for a in ['old','new']:
  d[a+'_bound']=sum(x[a+'_abs']==x['bound']for x in rows)
 d.update(n=len(rows),win=sum(x<0 for x in inc),tie=inc.count(0),loss=sum(x>0 for x in inc),
     trim=sum(inc)-min(0,min(inc)),worst=max(0,max(inc)),p99=sorted(inc)[math.ceil(len(inc)*.99)-1],
     max_removed_rank=sum(points)-max(0,max(points)),worst_rank=min(0,min(points)))
 return d
res={}
for key,rule in [('all',lambda n,q:True),('low',lambda n,q:q<3*n),('mid',lambda n,q:3*n<=q<10*n),('under10',lambda n,q:q<10*n),('high',lambda n,q:10*n<=q)]:
 res[key]=audit([r for r in rows if rule(r['N'],r['Q'])])
for k in ['old_abs','new_abs','Q','n','old_bound','new_bound','old_unique','new_unique','delta_points','gap_before','gap_after']:
 assert res['all'][k]==sum(res[b][k]for b in ['low','mid','high'])
 assert res['all'][k]==res['under10'][k]+res['high'][k]
r=res['all'];p=base['paired']['active']
assert r['delta_points']==p['added']['delta']and r['trim']==p['score']['trim']
assert r['gap_before']==p['gap_before']and r['gap_after']==p['gap_after']
closed('d2-slices.json',json.dumps(res,indent=2)+'\n')
t=['# 公式の5,000件のうちD=2で、どこまで最小差に到達したか','','[全体の比較](EXTRA.md) / [ケース台帳](d2-ledger.csv) / [集計の全項目](d2-slices.json)','',
 '絶対点は小さいほどよい。全体の点に使う順位点は大きいほどよい。下限は総和の偶奇と最大品物から得られる差の小さい方ではなく、どちらも満たすための大きい方。下限に届けばそのケースでは最適。届かなくても、より良い分け方が存在するとは限らない。',
 '',
 '|Qの区間|件数|絶対点の合計 旧→新|改善/同点/悪化|最大改善を除いた差|最大悪化|下限到達 旧→新|','|---|---:|---:|---:|---:|---:|---:|']
tags=[('全体','all'),('Q<3N','low'),('3N≤Q<10N','mid'),('10N≤Q','high'),('再掲 Q<10N','under10')]
for name,k in tags:
 r=res[k]
 t+=[f"|{name}|{r['n']}|{r['old_abs']:,}→{r['new_abs']:,}|{r['win']}/{r['tie']}/{r['loss']}|{r['trim']:+,}|{r['worst']:,}|{r['old_bound']}→{r['new_bound']}|"]
t+=['','|Qの区間|質問総数|重複を除いた数 旧→新|自分の順位点の増減|増分最大の1件除外|元の首位との差 旧→新|','|---|---:|---:|---:|---:|---:|']
for name,k in tags:
 r=res[k]
 t+=[f"|{name}|{r['Q']:,}|{r['old_unique']:,}→{r['new_unique']:,}|{r['delta_points']:+,}|{r['max_removed_rank']:+,}|{r['gap_before']:+,}→{r['gap_after']:+,}|"]
t+=['','「元の首位との差」はその集団での元の首位点を再計算し、そこから自分の順位点を引いたもの。マイナスならその範囲だけで見て元の首位を上回った。新旧は1人ずつ別々に追加。','',
 '同じ対象を左右で入れ替えた比較と、組内で番号を並べ替えた比較を同一視した。いずれも最終的にはQ回ちょうどを使っている。ユニークな比較でも、以前の比較から推論できるかどうかまでは調べていない。真の重量はこの事後の下限検算だけに用いる。今回の本番結果によって、採否条件を変更したりパラメーターを調整したりしていない。','']
closed('D2.md','\n'.join(t));print('\n'.join(t[6:19]))
