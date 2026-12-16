#!/usr/bin/env python3
"""Development shadow: exact best crop identities for unchanged occupied turns."""
import argparse,csv,hashlib,random,subprocess,tempfile,time
from collections import defaultdict
from pathlib import Path
from replay import parse,replay

def rematch(case,out):
    _,_,_,_,_,crops=parse(case)
    vals=list(map(int,out.split()))
    jobs=list(zip(vals[1::4],vals[2::4],vals[3::4],vals[4::4],strict=True))
    assert vals[0]==len(jobs)
    daypool=defaultdict(lambda:defaultdict(list))
    mask=defaultdict(int)
    slots=defaultdict(list)
    oldscore=0
    for i,(s,d) in enumerate(crops,1):
        daypool[d][s].append(i);mask[d]|=1<<s
    for i,(j,r,c,p) in enumerate(jobs):
        s,d=crops[j-1];oldscore+=d-s+1
        slots[d].append((p,i))
    gain=0
    picks=[0]*len(jobs)
    for d,ss in slots.items():
        for p,i in sorted(ss,reverse=True):
            can=mask[d]&- (1<<p)
            assert can
            bit=can&-can
            s=bit.bit_length()-1
            bag=daypool[d][s]
            j=bag.pop()
            if not bag:mask[d]^=bit
            picks[i]=j;gain+=d-s+1
    assert gain>=oldscore
    if gain==oldscore:return out,0
    assert len(set(picks))==len(picks)
    lines=[str(len(jobs))]
    for j, (k,r,c,p) in zip(picks,jobs,strict=True):
        s,d=crops[j-1]
        assert d==crops[k-1][1] and p<=s
        lines.append(f'{j} {r} {c} {p}')
    return ('\n'.join(lines)+'\n').encode(),(gain-oldscore)

def test():
    import itertools
    rng=random.Random(8753624)
    cases=8500
    for _ in range(cases):
        vals=sorted(rng.choices(range(1,9),k=rng.randrange(1,8)))
        current=rng.sample(vals,rng.randrange(len(vals)+1))
        starts=[rng.randint(1,s) for s in current]
        cur=vals.copy();lowest=0
        for p in sorted(starts,reverse=True):
            i=next(i for i,s in enumerate(cur) if s>=p)
            lowest+=cur.pop(i)
        optimum=min(sum(ss) for ss in itertools.permutations(vals,len(starts))
                    if all(s>=p for s,p in zip(ss,starts,strict=True)))
        assert lowest==optimum,(vals,starts,lowest,optimum)
    print(f'{cases} synthetic threshold assignments exact',flush=True)

def measure(a):
    rows=list(csv.DictReader(a.scores.open()))
    rows=[r for r in rows if r["arm"] in a.arms]
    count={r['arm']:0 for r in rows}
    assert count
    with tempfile.TemporaryDirectory() as td, a.output.open('w') as f:
        t=Path(td)
        writer=csv.DictWriter(f,fieldnames=['file','arm','old_score','new_score','gain','post_cpu_s','output_sha'],lineterminator='\n')
        writer.writeheader()
        for r in rows:
            arm=r["arm"];inp=a.inputs/(r['file']+'.txt')
            old=(a.plans/f"{r['file']}.{arm}.{r['rep']}.out").read_bytes()
            assert hashlib.sha256(old).hexdigest()==r['output_sha']
            raw=inp.read_bytes();assert hashlib.sha256(raw).hexdigest()==r['input_sha']
            start=time.process_time()
            new,g=rematch(raw,old)
            d=time.process_time()-start
            old_s=int(r['score']);new_s=replay(raw,new)[0]
            assert new_s==old_s+g*25
            of=t/'solution.txt';of.write_bytes(new)
            official=subprocess.check_output([a.vis.resolve(),inp.resolve(),of],cwd=t,text=True,timeout=6)
            assert official.strip()==f'Score = {new_s}',(r,new_s,official)
            writer.writerow(dict(file=r['file'],arm=arm,old_score=old_s,new_score=new_s,gain=g*25,
                                 post_cpu_s=f'{d:.8f}',output_sha=hashlib.sha256(new).hexdigest()))
            count[arm]+=1
    print(count,flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--check',action='store_true')
    for q in ('vis','inputs','plans','scores','output'):p.add_argument('--'+q,type=Path)
    p.add_argument('--arms',nargs='+',default=['incumbent','lazy','repr1'])
    a=p.parse_args()
    if a.check:test()
    if a.vis:measure(a)
