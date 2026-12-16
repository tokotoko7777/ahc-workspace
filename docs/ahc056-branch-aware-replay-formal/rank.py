#!/usr/bin/env python3
"""Candidate-specific historical insertions, and cross-reference scores on each common basis."""
import argparse,csv,hashlib,json,statistics,sys
from array import array
from collections import Counter
from pathlib import Path
sys.dont_write_bytecode=True
from bench import replay
sha=lambda x:hashlib.sha256(x).hexdigest()
M=10**9
N=2000
ORD='c9c9e337c35eccace0698af900acb9aedd89959462c2665a6e32d5cce9002427'
OLD='6d74622ecfb2018c5639cbb0e052bebe2c315b9f62f2bcb592d113e5dcc06c91'
NEW='f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7'
EXACT={'official-seeds.txt':'c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130',
'official-inputs.csv':'b28ae9fe0cc4042e2c8ab6de33107e238d956fd58f803c979d49f526604886c1',
'official-scores.csv':'1d27cbb3f26e08ec3ec8f81c2c63dae7bc7ff0a2b66945d3412591a3185c0116'}
def one(m,s):
    if s<=0:return 0
    q,r=divmod(M*m,s)
    ans=q+int(2*r>=s)
    assert ans==(2*M*m+s)//(2*s)
    return ans
def rel(ss,bb):return sum(one(b,s)for b,s in zip(bb,ss,strict=True))
def paired(a,b):
    d=[u-v for u,v in zip(a,b,strict=True)]
    return dict(delta=sum(d),wins=sum(x<0 for x in d),ties=d.count(0),losses=sum(x>0 for x in d),worst=max(d),
                largest_improvement=min(d),without_largest=sum(d)-min(0,min(d)))
def med(a):return statistics.median(a),max(a)
p=argparse.ArgumentParser()
p.add_argument('work',type=Path);p.add_argument('out',type=Path)
p.add_argument('--replay-all',action='store_true')
a=p.parse_args()
w=a.work;o=a.out;o.mkdir(exist_ok=False,parents=True)
for n,h in EXACT.items():assert sha((w/'official'/n).read_bytes())==h,n
assert sha((w/'source/old.cpp').read_bytes())==OLD
assert sha((w/'source/new.cpp').read_bytes())==NEW
meta0=(w/'official/official-inputs.csv').read_bytes();assert (w/'generated.csv').read_bytes()==meta0
metadata=list(csv.DictReader(meta0.decode().splitlines()))
seeds=(w/'official/official-seeds.txt').read_text().splitlines()
assert len(metadata)==len(seeds)==len(set(seeds))==N
datahash=[];order=hashlib.sha256()
for i,r in enumerate(metadata):
    assert r['file']==f'{i:04d}'and r['seed']==seeds[i]
    b=(w/'in'/f'{r["file"]}.txt').read_bytes();order.update(b);datahash.append(sha(b))
    assert list(map(int,b.splitlines()[0].split()))==[int(r[k])for k in ('N','K','T')]
assert order.hexdigest()==ORD
archive={}
with (w/'official/official-scores.csv').open()as f:
    rows=csv.reader(f)
    assert next(rows)==['min','1000000000','https://img.atcoder.jp/ahc056/zUbWUSnS.html']
    for name,*r in rows:
        assert len(r)==N and name not in archive
        archive[name]=array('q',map(int,r))
assert len(archive)==1105
ranks_src=w/'official/official-ranks.json'
if ranks_src.exists():
    ranks_raw=ranks_src.read_bytes()
    json_sha=sha(ranks_raw)
    winner_meta=next(x for x in json.loads(ranks_raw) if x['Place']==1)
else:
    winner_meta=json.loads((w/'official/results-identity.json').read_text())
    assert winner_meta['source']=='https://atcoder.jp/contests/ahc056/results/json'
    json_sha=winner_meta['official_results_json_sha_observed']
    assert len(json_sha)==64
assert winner_meta['Place']==1 and winner_meta['UserScreenName']=='saharan'
reference=[min(s for s in l if s>0)for l in zip(*archive.values(),strict=True)]
records={}
for f in sorted((w/'prior').glob('cases-*.csv')):
    for r in csv.DictReader(f.open()):
        i=int(r['case']);assert i not in records;records[i]=r
assert len(records)==N and all(records[i]['seed']==seeds[i] and records[i]['input_sha']==datahash[i] and
 int(records[i]['archive_best'])==reference[i] and int(records[i]['saharan'])==archive['saharan'][i]for i in range(N))
arch_old=[int(records[i]['candidate'])for i in range(N)]
out_rows={}
for f in sorted((w/'results').glob('shard-*.csv')):
    for r in csv.DictReader(f.open()):
        i=int(r['case']);k=(i,r['arm']);assert k not in out_rows and k[1]in ('old','new')
        assert r['seed']==seeds[i]and r['input_sha']==datahash[i] and all(r[x]==metadata[i][x]for x in ('N','K','T','X'))
        assert int(r['legal'])in (0,1) and int(r['within_limit'])==int(float(r['wall'])<2.)
        if int(r['legal']):
            assert int(r['moves'])==int(r['X']) and int(r['score'])==int(r['C'])+int(r['Q'])
        if a.replay_all:
            b=(w/'outputs'/f.stem/f"{r['case']}.{r['arm']}.out").read_bytes();assert sha(b)==r['output_sha']
            if int(r['legal']):
                dat=(w/'in'/f"{r['case']}.txt").read_bytes()
                assert replay(dat,b)==tuple(map(int,[r[v]for v in ('score','C','Q','M','moves','trace')]))
                path=replay(dat,b,True)
                assert sha('\n'.join(','.join(map(str,v))for v in path).encode())==r['move_sha']
        out_rows[k]=r
assert len(out_rows)==2*N
variants={'archived_old':arch_old}
for k in ['old','new']:
    variants[k]=[int(r['score'])if int(r['legal'])and int(r['within_limit'])else 0
                 for i in range(N)for r in [out_rows[i,k]]]
basis={'archive':reference}
for name,ss in variants.items():
    basis[name]=[min(b,s)if s>0 else b for b,s in zip(reference,ss,strict=True)]
board={name:{k:rel(v,bb)for k,v in archive.items()}for name,bb in basis.items()}
scores={name:{k:rel(v,bb)for k,v in variants.items()}for name,bb in basis.items()}
assert max(board['archive'],key=board['archive'].get)=='saharan'
assert board['archive']['saharan']==1899994171242
assert scores['archived_old']['archived_old']==1193707938146
def rank(k,name):
    v=scores[name][k]
    b=board[name];return [1+sum(s>v for s in b.values()),sum(s==v for s in b.values())]
summary=dict(cases=N,historical_participants=len(archive),input_order_sha256=ORD,
             archived_old_source=OLD,new_source=NEW,
             independent_replay_again=a.replay_all,
             metadata_rank_identity_only={'official_results_json_sha_observed':json_sha,
                'previous_snapshot_sha':'0c0727689eba2e4ee5b033ff4bc37bfe5ce5e5729f3aa0a9d838b7a2f313058a',
                'official_first':'saharan'},
             basis={
                 name:dict(minima_hash=sha(('\n'.join(map(str,bb))+'\n').encode()),updated_cases=sum(x<y for x,y in zip(bb,reference)),
                           saharan_value=board[name]['saharan'],top_historical=sorted(board[name].items(),key=lambda z:(-z[1],z[0]))[:3],
                           own_scores_referenced_without_joint_insertion=scores[name],
                           rank_of_single_variant=None if name=='archive'else rank(name,name))
                 for name,bb in basis.items()
             })
summary['comparisons']={k:paired(variants[k],variants['old'])for k in ('new','archived_old')if all(variants['old'])and all(variants[k])}
summary['new_common_gap_to_saharan']=board['new']['saharan']-scores['new']['new']
summary['new_common_gap_to_historical_first']=max(board['new'].values())-scores['new']['new']
summary['new_common_delta_vs_rerun_old']=scores['new']['new']-scores['new']['old']
summary['new_common_delta_vs_archived_old']=scores['new']['new']-scores['new']['archived_old']
summary['raw']={}
for k in ['old','new']:
    rr=[out_rows[i,k]for i in range(N)]
    mincpu,maxcpu=med([float(r['cpu'])for r in rr])
    medwall,maxwall=med([float(r['wall'])for r in rr])
    summary['raw'][k]=dict(total=sum(variants[k]),legal=sum(int(r['legal'])for r in rr),under_two=sum(int(r['within_limit'])for r in rr),
                        median_cpu=mincpu,max_cpu=maxcpu,median_wall=medwall,max_wall=maxwall,
                        longest_case=max(rr,key=lambda r:float(r['wall']))['case'],
                        colors=sum(int(r['C'])for r in rr),states=sum(int(r['Q'])for r in rr),rules=sum(int(r['M'])for r in rr),
                        failures=dict(Counter(r['reason']for r in rr if r['reason'])))
summary['raw']['archived_old']=dict(total=sum(arch_old))
summary['old_rerun_same_CQ_cases']=sum(a==b for a,b in zip(variants['old'],arch_old))
summary['old_rerun_output_sha_same']=sum(out_rows[i,'old']['output_sha']==records[i]['candidate_output_sha']for i in range(N))
summary['same_old_new_motion']=sum(out_rows[i,'old']['move_sha']==out_rows[i,'new']['move_sha']for i in range(N))
summary['basis']['archive']['known_old_reference_rank']=rank('archived_old','archive')
summary['basis']['archive']['known_new_reference_rank']=rank('new','archive')
for j in range(0,N,100):
    with (o/f'cases-{j//100:02d}.csv').open('w',newline='')as f:
        out=None
        for i in range(j,min(j+100,N)):
            rr=metadata[i]
            z={'i':i,**rr,'input_sha':datahash[i]}
            for b in basis:
                z[f'base_{b}']=basis[b][i]
            z.update(winner_raw=archive['saharan'][i],historical_old_raw=arch_old[i])
            for k in ('old','new'):
                r=out_rows[i,k]
                for field in ('score','C','Q','M','moves','trace','move_sha','output_sha','wall','cpu','cpu_id','legal','within_limit','reason'):
                    z[f'{k}_{field}']=r[field]
                z[f'{k}_relative_on_new_base']=one(basis['new'][i],variants[k][i])
            z['winner_relative_on_new_base']=one(basis['new'][i],archive['saharan'][i])
            if out is None:out=csv.DictWriter(f,list(z),lineterminator='\n');out.writeheader()
            out.writerow(z)
with (o/'historical_reranked.csv').open('w',newline='')as f:
    cw=csv.writer(f,lineterminator='\n');cw.writerow(['user',*basis])
    for name in sorted(archive):cw.writerow([name,*[b[name]for b in board.values()]])
(o/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps(summary,indent=2))
