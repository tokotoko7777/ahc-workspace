#!/usr/bin/env python3
import csv,hashlib,json,os,re,subprocess,sys,time,resource
from pathlib import Path
from replay import replay
from render_replay import replay_rgb
out=Path(sys.argv[1]).resolve();out.mkdir();(raw:=out/'raw').mkdir();(wd:=out/'visrun').mkdir()
here=Path.cwd();vis=here/'official/tools/target/release/vis'
case=(here/'run/k4-dual-hold-short/in/0000.txt').resolve();inp=case.read_bytes()
m=next(csv.DictReader((here/'run/k4-dual-hold-short/meta.csv').open()))
assert hashlib.sha256(inp).hexdigest()==m['sha256'] and os.sched_getaffinity(0)=={6}
assert tuple(map(int,inp.splitlines()[0].split()))[:4]==(20,4,1000,4000)
A=('A',here/'bin/render_only','render');D=('D',here/'bin/k4_dual','dual-portfolio')
SH=lambda b:hashlib.sha256(b).hexdigest()
def pick(s,tag):
    z,=[l for l in s.splitlines() if l.startswith(tag+' ')]
    keys=z.split()[1:]
    return dict(zip(keys[::2],keys[1::2],strict=True))
def resource_cpu():
    q=resource.getrusage(resource.RUSAGE_CHILDREN)
    return q.ru_utime+q.ru_stime
def test(method,group,mode,work):
    lab,exe,arm=mode;stem=f'{group}.{lab}.{len(rows):02}'
    a=time.monotonic_ns();cpu=resource_cpu()
    s=subprocess.run([exe,arm,str(work)],input=inp,capture_output=True,check=True,timeout=8)
    took=(time.monotonic_ns()-a)/1e9;ct=resource_cpu()-cpu
    st=s.stderr.decode();t=pick(st,'TRACE048');v=pick(st,'RUN048')
    assert t['fixed']==str(work) and v['use_fraction']=='0'
    if lab=='D':
        arm=pick(st,'K4DUAL')
        assert arm['applicable']==arm['build_us']==arm['chosen']==arm['q19_done']==arm['q38_done']=='0'
    o=raw/(stem+'.out');o.write_bytes(s.stdout);(raw/(stem+'.err')).write_bytes(s.stderr)
    c=subprocess.run([vis,case,o],cwd=wd,check=True,capture_output=True,timeout=10)
    (raw/(stem+'.judge')).write_bytes(c.stdout);assert not c.stderr
    score=int(re.fullmatch(rb'Score = (\d+)\s*',c.stdout)[1])
    r,_=replay_rgb(inp,s.stdout);q=replay(inp,s.stdout)
    assert score==r[0]==q[0]==int(v['actual']) and r[1]==q[1] and r[2]==q[2]<=4000
    row=dict(mode=method,block=group,arm=lab,work=work,wall_s=took,cpu_s=ct,sha=SH(s.stdout),
        score=score,ops=r[2],pours=r[1],input_sha=m['sha256'],**{k:t[k] for k in t if k not in ('fixed','incumbent')})
    rows.append(row)
    print(stem, score, t['completed'],t['integer_hash'], round(took,4),round(ct,4),flush=True)
    return row
rows=[];pairs=[]
for rep in range(2):
    block=([(A,A),(A,D),(D,D),(D,A)] if rep==0 else [(D,D),(D,A),(A,A),(A,D)])
    for i,which in enumerate(block):
        name=f'timed.{rep*4+i:02}';r=[test('timed',name,w,0) for w in which]
        pairs.append(dict(kind=''.join(x['arm'] for x in r),work=0,score=[x['score'] for x in r],
            completed=[x['completed'] for x in r],same=r[0]['sha']==r[1]['sha']))
for w in (1,12,30):
    r=[test('fixed',f'fixed.{w:02}',a,w) for a in ((A,D) if w%2 else (D,A))]
    pairs.append(dict(kind='fixed',work=w,score=[x['score'] for x in r],
        completed=[x['completed'] for x in r],same=r[0]['sha']==r[1]['sha']))
assert len(rows)==22 and len(pairs)==11
summ=dict(pairs=pairs,fixed_identical=all(g['same'] for g in pairs if g['kind']=='fixed'),
          timed_AA_mismatch=sum(not p['same'] for p in pairs if p['kind']=='AA'),
          timed_AD_mismatch=sum(not p['same'] for p in pairs if p['kind'] in ('AD','DA')),
          timed_DD_mismatch=sum(not p['same'] for p in pairs if p['kind']=='DD'),
          timed_unique_hashes={c:len(set(x['sha'] for x in rows if x['arm']==c and x['mode']=='timed')) for c in 'AD'},
          old_only_scores=sorted(set(x['score'] for x in rows if x['arm']=='A' and x['mode']=='timed')),
          protected_portfolio_scores=sorted(set(x['score'] for x in rows if x['arm']=='D' and x['mode']=='timed')))
with (out/'repeats.csv').open('w') as f:
    wr=csv.DictWriter(f,rows[0].keys());wr.writeheader();wr.writerows(rows)
(out/'summary.json').write_text(json.dumps(summ,indent=2)+'\n')
print(json.dumps(summ,indent=2))
