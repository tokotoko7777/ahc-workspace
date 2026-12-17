#!/usr/bin/env python3
import argparse,csv,hashlib,math,os,re,resource,subprocess,time
from pathlib import Path
from render_replay import replay_rgb
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/render_only'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
p.add_argument('--work',type=int,default=0)
a=p.parse_args()
assert os.sched_getaffinity(0)=={6}
a.dst.mkdir(parents=True,exist_ok=False)
modes=['old','shadow','render']
B=a.bin.resolve();V=a.vis.resolve()
nan='-'
with (a.dst/'score.tsv').open('w') as ledger:
 print('cohort\tcase\tseed\tK\tT\tD\tarm\trep\tcost\tpours\tops\terror\tcommon\tinteger\tlegacy_cost\tmoving_cost\twall\tcpu\tsha256\tcommon_sha\tinteger_sha\tlegacy_sha\tmoving_sha\tcomment',file=ledger,flush=True)
 seq=0
 for d in a.cohorts:
  for r in csv.DictReader((d/'meta.csv').open()):
   case=r['file'];lbl=d.name+'.'+case
   inp=(d/'in'/(case+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   order=modes[seq%3:]+modes[:seq%3]
   if seq%2:order.reverse()
   queue=[(arm,0) for arm in order]
   if 'rendholdshort' in d.name:
    ab=['old','render'] if seq%2 else ['render','old']
    queue += [(arm,1) for arm in ab]+[(arm,2) for arm in reversed(ab)]
   checked={}
   for arm,rep in queue:
    prefix=(a.dst/(lbl+f'.{arm}.r{rep}')).resolve()
    Q0=resource.getrusage(resource.RUSAGE_CHILDREN)
    t=time.perf_counter_ns()
    run=subprocess.run([B,arm,str(a.work),prefix],input=data,capture_output=True,check=True,timeout=12 if a.work else 2.95)
    wall=(time.perf_counter_ns()-t)/1e9
    Q1=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=Q1.ru_utime-Q0.ru_utime+Q1.ru_stime-Q0.ru_stime
    Path(str(prefix)+'.out').write_bytes(run.stdout)
    Path(str(prefix)+'.err').write_bytes(run.stderr)
    log=run.stderr.decode().splitlines()
    lin=next(x for x in log if x.startswith('RENDER048 ')).split()[1:]
    tele={k:int(v) for k,v in zip(lin[::2],lin[1::2],strict=True)}
    assert tele['legacy'] in (0,1) and tele['moving']==(arm!='old' and tele['legacy'])
    files=[('actual','.out'),('common','.common.out'),('integer','.integer.out')]
    for tag in ('legacy','moving'):
     aux=Path(str(prefix)+'.'+tag+'.out')
     assert aux.is_file()==bool(tele[tag])
     if tele[tag]:files.append((tag,'.'+tag+'.out'))
    measured={}
    for tag,ext in files:
     f=Path(str(prefix)+ext);bits=f.read_bytes();h=hashlib.sha256(bits).hexdigest()
     if h not in checked:
      ans,delivered=replay_rgb(data,bits)
      z=subprocess.run([V,inp,f],cwd=a.dst,capture_output=True,check=True,timeout=8)
      m=re.fullmatch(rb'Score = (\d+)\s*',z.stdout)
      assert m and ans[0]==int(m[1]),(d,case,arm,tag,ans,z.stdout)
      checked[h]=(ans,delivered)
     measured[tag]=(checked[h][0],h,checked[h][1])
    actual,ha,_=measured['actual'];common,hc,_=measured['common'];integer,hi,_=measured['integer']
    a0,hs0,rgb0=measured.get('legacy',((None,None,None,None),nan,()))
    a1,hs1,rgb1=measured.get('moving',((None,None,None,None),nan,()))
    assert re.search(rb' actual (\d+) use_fraction',run.stderr)[1]==str(actual[0]).encode()
    assert re.search(rb' common (\d+) common_pours',run.stderr)[1]==str(common[0]).encode()
    assert re.search(rb' incumbent (\d+) finalist_events',run.stderr)[1]==str(integer[0]).encode()
    assert actual[0]<=common[0]<=integer[0] and actual[2]<=int(r['T'])
    if a0[0] is not None:
     assert a0[1:3]==(tele['legacy_pours'],tele['legacy_ops'])
     assert common[0]==min(a0[0],integer[0])
    else:
     assert ha==hc==hi and tele['draw_us']==0
    if a1[0] is not None:
     assert a1[1:3]==(tele['moving_pours'],tele['moving_ops'])
     assert math.isclose(a1[-1],a0[-1],abs_tol=1e-8,rel_tol=0)
     assert all(abs(x-y)<=1e-10 for u,v in zip(rgb0,rgb1,strict=True) for x,y in zip(u,v,strict=True))
     assert a0[0]-a1[0]==int(r['D'])*(a0[1]-a1[1])
     assert a1[1]<=a0[1] and a1[2]<=a0[2]
    if arm!='render' or hs1==nan or a1[0]>=common[0]:
     assert ha==hc
    else:
     assert ha==hs1
    print(d.name,case,r['seed'],r['K'],r['T'],r['D'],arm,rep,*actual[:3],f'{actual[-1]:.16g}',common[0],integer[0],
          a0[0] if a0[0] is not None else nan,a1[0] if a1[0] is not None else nan,
          f'{wall:.9f}',f'{cpu:.9f}',ha,hc,hi,hs0,hs1,' | '.join(log),sep='\t',file=ledger,flush=True)
   seq+=1
   print('case',seq,lbl,'verified distinct outputs',len(checked),flush=True)
