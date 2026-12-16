"""Could the same actual prior queries certify a new whole MST, without allocating a question?"""
import csv,json,subprocess,sys
from pathlib import Path
from verify_path_certificate import mst
from independent import score
tester,solver,out=map(Path,sys.argv[1:4])
output=[]
for sd in map(Path,sys.argv[4:]):
    for row in csv.DictReader((sd/'meta.csv').open()):
        data=(sd/'in'/(row['file']+'.txt')).read_bytes()
        s=subprocess.run([str(tester),str(solver)],input=data,capture_output=True,check=True,timeout=2.35)
        audit=score(data,s.stdout)
        assert f"Score = {audit['score']}\n".encode() in s.stderr
        lines=s.stdout.splitlines();q=lines.index(b"!")
        questions=[tuple(map(int,r.split()[2:])) for r in lines[:q]]
        n,m,Q,L,_=map(int,data.splitlines()[0].split())
        xy=[tuple(map(int,line.split())) for line in data.splitlines()[n+2:]]
        assert len(xy)==n
        groups=[];owner={};at=q+1
        for g,k in enumerate(map(int,data.splitlines()[1].split())):
            ids=tuple(map(int,lines[at].split()));at+=k
            groups.append(ids)
            for u in ids:owner[u]=g
        prior=[mst(ids,xy) if len(ids)<=L else [] for ids in groups]
        leaves=[[] for _ in groups]
        for i,es in enumerate(prior):
            deg={a:0 for a in groups[i]}
            for a,b,_ in es:deg[a]+=1;deg[b]+=1
            for a,b,_ in es:
                if deg[b]==1:leaves[i].append((a,b))
                if deg[a]==1:leaves[i].append((b,a))
        wins={};checked=paths=certs=0
        for k,C in enumerate(questions):
            single=[u for u in C if len(groups[owner[u]])==1]
            if not single:continue
            E=mst(C,xy);adj={v:[] for v in C}
            C=set(C)
            for a,b,_ in E:adj[a].append(b);adj[b].append(a)
            for B in sorted(set(owner[v] for v in C)):
                if not all(u in C for u in groups[B]):continue
                for v,w in leaves[B]:
                    for a in single:
                        checked+=1
                        adjidx={}
                        def dfs(u,p):
                            adjidx[u]=p
                            for v in adj[u]:
                                if p!=v:dfs(v,u)
                        dfs(v,-1)
                        c=w
                        while adjidx[c]!=v:c=adjidx[c]
                        if c!=a:continue
                        paths+=1
                        S=set(groups[B]);S.remove(w);S.add(a)
                        tree=[(r,s,d) for r,s,d in E if r in S and s in S]
                        if len(tree)!=len(S)-1:continue
                        certs+=1
                        # Independent use of truth only to score the observed-action result.
                        assert tree==mst(S,xy)
                        gain=sum(d for _,_,d in prior[B])-sum(d for _,_,d in tree)
                        assert gain>=0
                        wins.setdefault((owner[a],B, a,w),[gain,k])
        # Oracle diagnostic only: ordering by true realized gain here provides ceiling, not a live arm.
        busy=set();ideal=checked_mov=0
        for (A,B,a,b),(g,k) in sorted(wins.items(),key=lambda v:-v[1][0]):
            if g>0 and A not in busy and B not in busy:
                busy.update((A,B));ideal+=g;checked_mov+=1
        output.append(dict(seed=row['seed'],M=m,Qused=q,checked=checked,path=paths,certs=certs,
            offers=len(wins),ideal_greedy=ideal,ideal_count=checked_mov,score=audit['score']))
out.write_text(json.dumps(output,indent=2)+'\n')
