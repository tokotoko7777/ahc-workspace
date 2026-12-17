#!/usr/bin/env python3
import csv,hashlib,json,os,re,subprocess,sys,time
from pathlib import Path
from render_replay import replay_rgb
from replay import replay
here=Path.cwd()
old=here/'bin/render_only';vis=here/'official/tools/target/release/vis'
out=Path(sys.argv[1]).resolve();out.mkdir()
(raw:=out/'raw').mkdir();(wd:=out/'visrun').mkdir()
matches={r['case']:r for r in csv.DictReader(Path(sys.argv[2]).open()) if r['mode']=='free38'}
assert len(matches)==6 and os.sched_getaffinity(0)=={6}
def sh(buf):return hashlib.sha256(buf).hexdigest()
ret=[]
for group in map(Path,sys.argv[3:]):
 for meta in csv.DictReader((group/'meta.csv').open()):
    case=group.name+'.'+meta['file'];f=(group/'in'/f"{meta['file']}.txt").resolve()
    buf=f.read_bytes();x=matches[case];assert sh(buf)==x['input_sha']==meta['sha256']
    st=time.monotonic_ns();p=subprocess.run([old,'render'],input=buf,capture_output=True,check=True,timeout=4)
    wall=(time.monotonic_ns()-st)/1e9
    o=raw/f'{case}.out';o.write_bytes(p.stdout);(raw/f'{case}.err').write_bytes(p.stderr)
    v=subprocess.run([vis,f,o],cwd=wd,capture_output=True,check=True,timeout=10)
    (raw/f'{case}.judge').write_bytes(v.stdout)
    assert not v.stderr
    score=int(re.fullmatch(rb'Score = (\d+)\s*',v.stdout)[1])
    s,ds=replay_rgb(buf,p.stdout);s2=replay(buf,p.stdout)
    assert s[0]==s2[0]==score and s[1]==s2[1] and s[2]==s2[2] and s[2]<=int(x['T']) and len(ds)==1000
    trace,=[z for z in p.stderr.decode().splitlines() if z.startswith('RUN048 ')]
    assert trace.endswith(f'actual {score} use_fraction 0')
    ret.append(dict(case=case,K=4,T=int(x['T']),D=int(x['D']),old_score=score,old_ops=s[2],old_pours=s[1],old_error=s[9],
        dual_q38=int(x['score']),dual_ops=int(x['ops']),dual_pours=int(x['pours']),dual_error=float(x['color_error']),
        full_q38=(not int(x['full_over_cap'])),gain=score-int(x['score']),old_wall=wall,input_sha=sh(buf),old_output_sha=sh(p.stdout),dual_output_sha=x['output_sha']))
    print(ret[-1],flush=True)
assert len(ret)==6
with (out/'compare.csv').open('w') as f:
    wr=csv.DictWriter(f,ret[0].keys());wr.writeheader();wr.writerows(ret)
d={}
for k,rs in [('all',ret),('full_gate',[x for x in ret if x['full_q38']]),('short',[x for x in ret if not x['full_q38']])]:
    d[k]=dict(n=len(rs),current=sum(x['old_score'] for x in rs),dual=sum(x['dual_q38'] for x in rs),wins=sum(x['gain']>0 for x in rs),losses=sum(x['gain']<0 for x in rs),max_old_wall=max(x['old_wall'] for x in rs))
(out/'summary.json').write_text(json.dumps(d,indent=2,sort_keys=True)+'\n')
print(json.dumps(d,indent=2,sort_keys=True))
