#!/usr/bin/env python3
"""Sequential official and independent trace verification for AHC056."""
from __future__ import annotations
import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path

SPLITS={"dev":8,"primary":20,"bare":8}
DIAG=("scheduled","warm_cost","model_cost","shortest","routes","compiles","unused_drop","merge_tries",
      "merge_ok","cascade_ok","extra_unions","direction_conflicts","sweeps","rule_visits","warm_trace","final_trace")
HEAD=("split","seed","arm","score","colors","states","rules","steps","trace","solver_seconds")+DIAG
def seeds(split):
    return [int.from_bytes(hashlib.sha256(f"ahc056/quotient-closure-20261215/v1/{split}/{i}".encode()).digest()[:8],"little") for i in range(SPLITS[split])]

def replay(data,out,exact_sequence=False):
    rows=data.splitlines();n,k,t=map(int,rows[0].split())
    horiz=rows[1:n+1];vert=rows[n+1:2*n]
    goals=[tuple(map(int,row.split())) for row in rows[2*n:]]
    assert len(goals)==k
    rows=out.splitlines()
    c,q,m=map(int,rows[0].split())
    assert 1<=c<=n**4 and 1<=q<=n**4 and 0<=m<=t and len(rows)==n+1+m
    board=[list(map(int,row.split())) for row in rows[1:n+1]]
    assert len(board)==n and all(len(row)==n and all(0<=a<c for a in row) for row in board)
    rules={}
    for row in rows[n+1:]:
        u,v,a,s,d=row.split()
        u,v,a,s=int(u),int(v),int(a),int(s)
        assert 0<=u<c and 0<=a<c and 0<=v<q and 0<=s<q
        index=b"UDLRS".index(d)
        assert (u,v) not in rules
        rules[u,v]=(a,s,index)
    y,x=goals[0]; state=0;seen=1;steps=0;dg=1469598103934665603
    sequence=[]
    while seen<k and steps<t:
        b=rules.get((board[y][x],state))
        if b is None:break
        nc,state,d=b
        if exact_sequence:sequence.append((y,x,d))
        dg=((dg^(1+(y*n+x)*5+d))*1099511628211)&((1<<64)-1)
        board[y][x]=nc
        if d==0 and y>0 and vert[y-1][x]==48:y-=1
        elif d==1 and y<n-1 and vert[y][x]==48:y+=1
        elif d==2 and x>0 and horiz[y][x-1]==48:x-=1
        elif d==3 and x<n-1 and horiz[y][x]==48:x+=1
        steps+=1
        if (y,x)==goals[seen]:seen+=1
    assert seen==k,(seen,k,steps,t)
    if exact_sequence:return sequence
    return c+q,c,q,m,steps,dg

def evaluate(vis,exe,inp,ans,expected_steps=None,prefix=()):
    data=inp.read_bytes()
    begin=time.perf_counter_ns()
    run=subprocess.run([*prefix,exe],input=data,check=True,capture_output=True,timeout=2.5)
    elapsed=(time.perf_counter_ns()-begin)/1e9
    assert elapsed<2,(inp,exe,elapsed)
    result=replay(data,run.stdout)
    ans.write_bytes(run.stdout)
    j=subprocess.run([*prefix,vis,inp,ans],cwd=ans.parent,check=True,capture_output=True,timeout=8)
    z=re.fullmatch(rb"Score = (\d+)\s*",j.stdout)
    assert z and int(z[1])==result[0],(inp,exe,j.stdout)
    diag=re.search(rb"^Q (.*)$",run.stderr,re.M)
    prior=re.search(rb"^base=(\d+) cost=(\d+) steps=(\d+)",run.stderr,re.M)
    if diag:
        d=list(map(int,diag[1].split()))
        assert len(d)==len(DIAG) and d[2]==result[0] and d[3]==result[4] and d[-1]==result[5]
    elif prior:
        assert int(prior[2])==result[0] and int(prior[3])==result[4]
        d=[int(prior[1]),result[0],result[0],result[4]]+[""]*12
    else:d=[""]*len(DIAG)
    if expected_steps is not None:assert expected_steps==result[4]
    return [*result,f"{elapsed:.9f}",*d]

def main():
    p=argparse.ArgumentParser()
    for k in ("gen","vis","work","csv"):p.add_argument(k,type=lambda x:Path(x).resolve())
    p.add_argument("split",choices=SPLITS)
    p.add_argument("arm",nargs="+")
    a=p.parse_args()
    case_seeds=seeds(a.split)
    arms=[(name,Path(exe).resolve()) for name,exe in (v.split(":",1) for v in a.arm)]
    a.work.mkdir(parents=True,exist_ok=True)
    sf=a.work/"seeds.txt";sf.write_text("".join(f"{s}\n" for s in case_seeds))
    cases=a.work/"inputs"
    generated=subprocess.run([a.gen,sf,"-d",cases,"-v"],check=True,capture_output=True,text=True)
    metadata=list(csv.DictReader(generated.stdout.splitlines()))
    assert [int(r["seed"]) for r in metadata]==case_seeds
    with a.csv.open("w",newline="") as f,(a.work/"seed-manifest.csv").open("w") as details:
        w=csv.writer(f,lineterminator="\n");w.writerow(HEAD)
        details.write("split,index,seed,input_sha256,X\n")
        for i,(s,row) in enumerate(zip(case_seeds,metadata,strict=True)):
            case=cases/(row["file"]+".txt")
            details.write(f"{a.split},{i},{s},{hashlib.sha256(case.read_bytes()).hexdigest()},{row['X']}\n")
            rotated=arms[i%len(arms):]+arms[:i%len(arms)]
            if i%2:rotated.reverse()
            observed=[]
            for label,exe in rotated:
                rr=evaluate(a.vis,exe,case,a.work/f"{i:04}.{label}.out",int(row["X"]))
                warm=rr[8],rr[-2]
                if warm[1]!="":observed.append(warm)
                if label in ("strict","closure","lookahead"):
                    assert rr[5]==warm[1],(a.split,s,label)
                w.writerow([a.split,s,label,*rr]);f.flush()
            if observed:assert len(set(observed))==1
            print(f"{a.split} {i+1}/{len(case_seeds)}",flush=True)
if __name__=="__main__":main()
