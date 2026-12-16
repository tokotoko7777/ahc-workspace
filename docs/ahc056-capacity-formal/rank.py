#!/usr/bin/env python3
"""Exact historical insertions and same-case comparisons of the two frozen own sources."""
import argparse,csv,hashlib,json,statistics
from collections import Counter
from pathlib import Path
from array import array
from bench import replay

N=2000; SCALE=10**9
HISTORICAL_WINNER='saharan'
ORD='c9c9e337c35eccace0698af900acb9aedd89959462c2665a6e32d5cce9002427'
PINS={'old':'f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7',
      'new':'f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d'}
OFF={'official-seeds.txt':'c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130',
     'official-inputs.csv':'b28ae9fe0cc4042e2c8ab6de33107e238d956fd58f803c979d49f526604886c1',
     'official-scores.csv':'1d27cbb3f26e08ec3ec8f81c2c63dae7bc7ff0a2b66945d3412591a3185c0116',
     'official-ranks.json':'45dfbf2bd6dd64c5dcdcf0284e70f33b920344b0c5f82b62249d4fc7b87b0739'}
def sha(s):return hashlib.sha256(s).hexdigest()
def relative(m,s):return (2*SCALE*m+s)//(2*s) if s>0 else 0
def scoring(a,b):return sum(relative(y,x)for x,y in zip(a,b,strict=True))
def paired(new,old,idx):
  n=[(new[i]-old[i],i)for i in idx];assert n
  win=sum(d<0 for d,i in n);loss=sum(d>0 for d,i in n)
  max_w=max(n);min_w=min(n)
  rg=max(((new[i]-old[i])/old[i],i)for d,i in n if old[i]>0)
  sout=sum(d for d,i in n)
  return dict(cases=len(n),sum_old=sum(old[i]for d,i in n),sum_new=sum(new[i]for d,i in n),
    delta=sout,wins=win,ties=len(n)-win-loss,losses=loss,max_delta=max_w[0],worst_case=max_w[1],
    max_fraction=rg[0],worst_fraction_case=rg[1],largest_gain=min_w[0],best_case=min_w[1],
    without_largest=sout-min(0,min_w[0]))
def combine(m,*others):
 return [min([v]+[a[i]for a in others if a[i]>0])for i,v in enumerate(m)]

p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('audit',type=Path);p.add_argument('--replay-all',action='store_true');a=p.parse_args()
w=a.root;out=a.audit
assert not out.exists()
for k,h in OFF.items():assert sha((w/'official'/k).read_bytes())==h,k
for k,h in PINS.items():assert sha((w/'source'/f'{k}.cpp').read_bytes())==h,k
auth=(w/'official/official-inputs.csv').read_bytes()
assert auth==(w/'generated.csv').read_bytes()
meta=list(csv.DictReader(auth.decode().splitlines()))
seeds=(w/'official/official-seeds.txt').read_text().splitlines()
assert len(meta)==len(seeds)==len(set(seeds))==N
full=hashlib.sha256();data_hash=[]
for i,x in enumerate(meta):
 assert x['file']==f'{i:04d}' and x['seed']==seeds[i]
 data=(w/'in'/f'{i:04d}.txt').read_bytes()
 full.update(data);data_hash.append(sha(data))
 assert [int(x[k])for k in ('N','K','T')]==list(map(int,data.splitlines()[0].split()))
assert full.hexdigest()==ORD
winner=[r['UserScreenName']for r in json.load((w/'official/official-ranks.json').open())if r['Place']==1]
assert winner==[HISTORICAL_WINNER]
h={}
with (w/'official/official-scores.csv').open()as f:
 rr=csv.reader(f)
 assert next(rr)==['min','1000000000','https://img.atcoder.jp/ahc056/zUbWUSnS.html']
 for name,*r in rr:
  assert name not in h and len(r)==N
  h[name]=array('q',map(int,r))
assert len(h)==1105
ref=[min(x for x in c if x>0) for c in zip(*h.values(),strict=True)]
prior={}
for f in sorted((w/'prior').glob('cases-*.csv')):
 for x in csv.DictReader(f.open()):
  i=int(x['i']);assert i not in prior;prior[i]=x
assert len(prior)==N
for i,x in prior.items():
 assert x['seed']==seeds[i] and x['input_sha']==data_hash[i]
 assert int(x['base_archive'])==ref[i] and int(x['winner_raw'])==h[HISTORICAL_WINNER][i]
 assert x['new_legal']==x['new_within_limit']=='1'
vv={'prior47':[int(prior[i]['new_score'])for i in range(N)]}
rows={}
for f in sorted((w/'results').glob('shard-*.csv')):
 for x in csv.DictReader(f.open()):
  i=int(x['case']);k=x['arm'];q=(i,k)
  assert q not in rows and k in ('old','new') and 0<=i<N
  assert x['seed']==seeds[i] and x['input_sha']==data_hash[i] and all(x[z]==meta[i][z]for z in ('N','K','T','X'))
  assert x['legal']in ('0','1') and int(x['within_limit'])==int(float(x['wall'])<2.)
  if x['legal']=='1':assert int(x['moves'])==int(x['X']) and int(x['score'])==int(x['C'])+int(x['Q'])
  if a.replay_all:
   b=(w/'outputs'/f.stem/f"{x['case']}.{k}.out").read_bytes();assert sha(b)==x['output_sha']
   if x['legal']=='1':
    dat=(w/'in'/f"{x['case']}.txt").read_bytes()
    assert replay(dat,b)==tuple(int(x[j])for j in ('score','C','Q','M','moves','trace'))
    seq=replay(dat,b,True)
    assert sha('\n'.join(','.join(map(str,v))for v in seq).encode())==x['move_sha']
  rows[q]=x
assert len(rows)==2*N
for k in ('old','new'):
 vv[k]=[int(rows[i,k]['score'])if rows[i,k]['legal']==rows[i,k]['within_limit']=='1' else 0 for i in range(N)]
bases={'history':ref,'old_only':combine(ref,vv['old']),'new_only':combine(ref,vv['new']),
       'common':combine(ref,vv['old'],vv['new']),'prior_only':combine(ref,vv['prior47']),
       'prior_new_common':combine(ref,vv['prior47'],vv['new'])}
boards={};totals={};same={}
for key,b in bases.items():
 t=tuple(b)
 if t not in same:same[t]={k:scoring(x,b)for k,x in h.items()}
 boards[key]=same[t];totals[key]={k:scoring(x,b)for k,x in vv.items()}
def place(key,k):
 v=totals[key][k];z=boards[key].values()
 return [1+sum(u>v for u in z),sum(u==v for u in z)]
def fmtbasis(key,b):
 board=boards[key]
 return dict(minima_sha256=sha(('\n'.join(map(str,b))+'\n').encode()),changed=sum(x!=y for x,y in zip(b,ref,strict=True)),
  official_original_winner=board[HISTORICAL_WINNER],historical_best=max(board,key=board.get),historical_best_points=max(board.values()),
  own=totals[key],rank_if_one_added={k:place(key,k)for k in vv})
assert max(boards['history'],key=boards['history'].get)==HISTORICAL_WINNER
assert boards['history'][HISTORICAL_WINNER]==1899994171242
assert totals['prior_only']['prior47']==1233795659841 and place('prior_only','prior47')[0]==47
summary=dict(cases=N,historical_participants=len(h),input_order_sha256=ORD,
 file_hashes=OFF,source=PINS,all_outputs_independently_replayed=a.replay_all,
 bases={key:fmtbasis(key,b)for key,b in bases.items()})
summary['old_single_rank']=place('old_only','old')
summary['new_single_rank']=place('new_only','new')
summary['common_gap_to_first']=max(boards['common'].values())-totals['common']['new']
summary['new_common_delta_vs_old']=totals['common']['new']-totals['common']['old']
summary['new_common_delta_vs_prior47']=totals['prior_new_common']['new']-totals['prior_new_common']['prior47']
summary['same_old_new_move']=sum(rows[i,'old']['move_sha']==rows[i,'new']['move_sha']for i in range(N))
summary['same_old_prior_score']=sum(vv['old'][i]==vv['prior47'][i]for i in range(N))
summary['same_old_prior_output']=sum(rows[i,'old']['output_sha']==prior[i]['new_output_sha']for i in range(N))
good=[i for i in range(N)if vv['old'][i]>0 and vv['new'][i]>0]
summary['head_to_head_raw']={k:paired(vv['new'],vv['old'],ids)for k,ids in {
 'all_valid':good,'X_le_1000':[i for i in good if int(meta[i]['X'])<=1000],
 'X_1001_2000':[i for i in good if 1000<int(meta[i]['X'])<=2000],
 'X_gt_2000':[i for i in good if int(meta[i]['X'])>2000],
 'same_motion':[i for i in good if rows[i,'old']['move_sha']==rows[i,'new']['move_sha']],
 'new_motion':[i for i in good if rows[i,'old']['move_sha']!=rows[i,'new']['move_sha']]
 }.items()if ids}
summary['head_to_head_raw_vs_prior47']=paired(vv['new'],vv['prior47'],[i for i in range(N)if vv['new'][i]>0])
bad=[i for i in good if vv['new'][i]>vv['old'][i]]
summary['loss_breakdown']={'delta_counts':dict(Counter(vv['new'][i]-vv['old'][i]for i in bad)),
 'max_eight':[dict(file=meta[i]['file'],X=int(meta[i]['X']),N=int(meta[i]['N']),old=vv['old'][i],new=vv['new'][i],
       old_time=float(rows[i,'old']['wall']),new_time=float(rows[i,'new']['wall']))
  for i in sorted(bad,key=lambda i:(-(vv['new'][i]-vv['old'][i]),-(vv['new'][i]-vv['old'][i])/vv['old'][i],i))[:8]]}
summary['performance']={}
for k in ('old','new'):
 z=[rows[i,k]for i in range(N)]
 ts=[float(x['wall'])for x in z];cs=[float(x['cpu'])for x in z]
 summary['performance'][k]=dict(legal=sum(int(x['legal'])for x in z),within_2=sum(int(x['within_limit'])for x in z),
  exact_shortest=sum(x['legal']=='1' and x['moves']==x['X'] for x in z),C_sum=sum(int(x['C'])for x in z),
  Q_sum=sum(int(x['Q'])for x in z),M_sum=sum(int(x['M'])for x in z),wall_median=statistics.median(ts),
  wall_max=max(ts),wall_p99=sorted(ts)[1979],cpu_median=statistics.median(cs),cpu_max=max(cs),cpu_total=sum(cs),
  max_case=max(z,key=lambda x:float(x['wall']))['case'],failures=dict(Counter(x['reason']for x in z if x['reason'])))
out.mkdir(parents=True)
for j in range(0,N,100):
 with (out/f'cases-{j//100:02}.csv').open('w',newline='')as f:
  writer=None
  for i in range(j,min(N,j+100)):
   x={'i':i,**meta[i],'input_sha':data_hash[i]}
   for k,b in bases.items():x['base_'+k]=b[i]
   x['winner_raw']=h[HISTORICAL_WINNER][i];x['prior47_raw']=vv['prior47'][i];x['prior47_output_sha']=prior[i]['new_output_sha']
   for k in ('old','new'):
    for f0 in ('score','C','Q','M','moves','trace','move_sha','output_sha','wall','cpu','cpu_id','legal','within_limit','reason'):
     x[f'{k}_{f0}']=rows[i,k][f0]
    x[f'{k}_relative_common']=relative(bases['common'][i],vv[k][i])
   x['winner_relative_common']=relative(bases['common'][i],h[HISTORICAL_WINNER][i])
   if writer is None:writer=csv.DictWriter(f,list(x),lineterminator='\n');writer.writeheader()
   writer.writerow(x)
with (out/'historical_reranked.csv').open('w',newline='')as f:
 writer=csv.writer(f,lineterminator='\n');writer.writerow(['user',*bases])
 for key in sorted(h):writer.writerow([key,*[z[key]for z in boards.values()]])
(out/'summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2)+'\n')
print(json.dumps(summary,ensure_ascii=False,indent=2))
