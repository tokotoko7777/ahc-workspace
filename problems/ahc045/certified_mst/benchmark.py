#!/usr/bin/env python3
"""Score official interactive output and independently rerun its query oracle."""
import argparse
from collections import defaultdict
import csv
import hashlib
from itertools import combinations
from math import isqrt
from pathlib import Path
import re
import signal
import subprocess
import tempfile
from time import monotonic


def sha(x):
    return hashlib.sha256(x).hexdigest()


class DSU:
    def __init__(self, n):
        self.parent = list(range(n))

    def root(self, u):
        while self.parent[u] != u:
            self.parent[u] = self.parent[self.parent[u]]
            u = self.parent[u]
        return u

    def join(self, a, b):
        a, b = self.root(a), self.root(b)
        if a == b:
            return False
        self.parent[b] = a
        return True


class Instance:
    def __init__(self, raw):
        data = raw.splitlines(keepends=True)
        self.n,self.m,self.q,self.l,self.w = map(int, data[0].split())
        self.sizes = list(map(int,data[1].split()))
        assert len(self.sizes) == self.m and len(data) == 2*self.n+2
        self.public_input = b"".join(data[:self.n+2])
        self.xy = [tuple(map(int,row.split())) for row in data[self.n+2:]]
        self.oracle_cache = {}
        self.pin_score = {}

    def length(self, u,v):
        x,y = self.xy[u]
        a,b = self.xy[v]
        return isqrt((x-a)**2+(y-b)**2)

    def question(self, line):
        p = line.split()
        ids = tuple(map(int,p[2:]))
        assert p[0] == b"?" and len(ids) == int(p[1]) and self.l >= len(ids) >= 2
        assert len(set(ids)) == len(ids) and all(0 <= v < self.n for v in ids)
        return ids

    def oracle(self, ids):
        key = tuple(sorted(ids))
        if key not in self.oracle_cache:
            weighted = sorted((self.length(a,b),a,b) for a,b in combinations(key,2))
            ds = DSU(self.n)
            tree = sorted((a,b) for _,a,b in weighted if ds.join(a,b))
            assert len(tree) == len(key)-1
            self.oracle_cache[key] = b"".join(f"{a} {b}\n".encode() for a,b in tree)
        return self.oracle_cache[key]

    def exact_group_minimum(self, cities):
        # Independent dense Prim; lex tie order does not affect length.
        k = len(cities)
        done = [False]*k
        key = [10**9]*k
        key[0] = 0
        s = 0
        for _ in range(k):
            j = min((i for i in range(k) if not done[i]),key=key.__getitem__)
            done[j] = True
            s += key[j]
            a,b = self.xy[cities[j]]
            for i,v in enumerate(cities):
                if not done[i]:
                    x,y = self.xy[v]
                    d2 = (a-x)**2+(b-y)**2
                    if d2<key[i]**2:
                        key[i] = isqrt(d2)
        return s

    def transcript(self,out):
        rows = iter(out.splitlines())
        questions = []
        for p in rows:
            if p == b"!":
                break
            questions.append(self.question(p))
        else:
            raise ValueError("missing answer marker")
        assert len(questions) <= self.q
        cities,score = [],0
        where = [-1]*self.n
        for g,k in enumerate(self.sizes):
            group = tuple(map(int,next(rows).split()))
            assert len(group)==k
            ds = DSU(self.n)
            for u in group:
                assert 0<=u<self.n and where[u]==-1
                where[u] = g
            for _ in range(k-1):
                a,b = map(int,next(rows).split())
                assert 0<=a<self.n and 0<=b<self.n and where[a]==g and where[b]==g
                assert ds.join(a,b)
                score += self.length(a,b)
            cities.append(group)
        assert next(rows,None) is None and min(where)>=0
        key = tuple(cities)
        if key not in self.pin_score:
            self.pin_score[key] = sum(self.exact_group_minimum(group) for group in cities)
        return questions,cities,score,self.pin_score[key]

    def replay(self,solver,expected):
        def timeout(*_):
            raise TimeoutError("independent solver replay")
        signal.signal(signal.SIGALRM,timeout)
        signal.alarm(8)
        p = None
        try:
            with tempfile.TemporaryFile() as err:
                p = subprocess.Popen([solver],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=err)
                p.stdin.write(self.public_input)
                p.stdin.flush()
                produced = bytearray()
                while True:
                    row = p.stdout.readline()
                    if not row:
                        raise ValueError("early EOF in independent replay")
                    produced += row
                    if row.strip() == b"!":
                        break
                    ids = self.question(row)
                    p.stdin.write(self.oracle(ids))
                    p.stdin.flush()
                p.stdin.close()
                produced.extend(p.stdout.read())
                assert p.wait(timeout=2)==0
                assert bytes(produced).split()==expected.split(), "independent oracle changes final actions"
        finally:
            signal.alarm(0)
            if p and p.poll() is None:
                p.kill()
                p.wait()


def main():
    p = argparse.ArgumentParser()
    p.add_argument("tester",type=lambda x:Path(x).resolve())
    p.add_argument("inputs",type=Path)
    p.add_argument("manifest",type=Path)
    p.add_argument("out",type=Path)
    p.add_argument("arms",nargs="+",help="name=solver")
    p.add_argument("--prefix",type=int,default=-1,help="default: require full query equality")
    p.add_argument("--require-matched-count",action="store_true")
    a=p.parse_args()
    arms={k:Path(v).resolve() for k,v in (x.split("=",1) for x in a.arms)}
    a.out.mkdir(parents=True,exist_ok=True)
    by_arm=defaultdict(list)
    fields=["file","seed","input_sha256","m","q","l","w","arm","length","true_fixed_group_min","queries",
            "query_sha256","group_sha256","wall_s","reported","constraints","extra_sweeps","initial_rejected",
            "swaps","also_rejected","remaining","time_stops","dead","proofs_checked","arm_diag"]
    with (a.out/"results.csv").open("w",newline="") as dest:
        writer=csv.DictWriter(dest,fieldnames=fields)
        writer.writeheader()
        for i,row in enumerate(csv.DictReader(a.manifest.open())):
            case=a.inputs/(row["file"]+".txt")
            raw=case.read_bytes()
            d=Instance(raw)
            assert int(row["M"])==d.m and int(row["Q"])==d.q and int(row["L"])==d.l and int(row["W"])==d.w
            names=list(arms)
            names=names[i%len(names):]+names[:i%len(names)]
            query_sets,groups,prefixes=[],[],[]
            for name in names:
                solver=arms[name]
                t=monotonic()
                r=subprocess.run([a.tester,solver],input=raw,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
                                 timeout=2.25,check=True)
                wall=monotonic()-t
                assert wall<2
                score=re.findall(rb"(?m)^Score = (\d+)$",r.stderr)
                assert len(score)==1 and int(score[0])>0,r.stderr
                query,group,length,minimum=d.transcript(r.stdout)
                assert int(score[0])==length and length>=minimum
                d.replay(solver,r.stdout)
                diag=re.findall(rb"(?m)^CERT ((?:\d+ ?)+)$",r.stderr)
                if diag:
                    vals=list(map(int,diag[0].split()))
                    assert len(vals)==10 and vals[0]==len(query) and vals[8]==0
                else:
                    vals=[""]*10
                other=[x.decode() for x in r.stderr.splitlines() if x.startswith(b"FOCUS ")]
                if other:
                    prefix,tail,chosen,omits=map(int,other[0].split()[1:])
                    assert prefix+tail==len(query) and 0<=omits<=chosen<=tail
                    prefixes.append(prefix)
                query_sets.append(query)
                groups.append(group)
                row_out=dict(zip(fields,[case.stem,row["seed"],sha(raw),d.m,d.q,d.l,d.w,name,length,minimum,len(query),
                    sha(repr(query).encode()),sha(repr(group).encode()),f"{wall:.7f}",*vals,";".join(other)],strict=True))
                writer.writerow(row_out)
                dest.flush()
                by_arm[name].append(row_out)
            assert all(x==groups[0] for x in groups)
            if a.prefix<0:
                assert all(x==query_sets[0] for x in query_sets),[len(x) for x in query_sets]
            elif a.prefix==0:
                exact=min(d.q,sum(3<=g<=d.l for g in d.sizes))
                k=len(query_sets[0])-min(110,(len(query_sets[0])-exact)//3)
                if prefixes:
                    assert len(prefixes)==len(arms) and set(prefixes)=={k}
                assert all(x[:k]==query_sets[0][:k] for x in query_sets), "changed fixed prefix"
            else:
                assert all(x[:a.prefix]==query_sets[0][:a.prefix] for x in query_sets)
            if a.require_matched_count:
                assert all(len(x)==len(query_sets[0]) for x in query_sets)
            print(case.stem,d.m,d.l,d.w,*(f"{k}:{by_arm[k][-1]['length']}/{by_arm[k][-1]['queries']}/{by_arm[k][-1]['swaps']}" for k in arms),flush=True)
    print({name:(sum(r["length"] for r in ou),max(float(r["wall_s"]) for r in ou)) for name,ou in by_arm.items()},flush=True)

if __name__=="__main__":
    main()
