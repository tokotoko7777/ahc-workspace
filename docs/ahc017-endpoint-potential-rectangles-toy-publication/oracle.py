#!/usr/bin/env python3
"""Independent Floyd and exhaustive pairs for endpoint rectangle toys only."""
import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
from functools import lru_cache
import json
from pathlib import Path

INF = 10**9
ARMS = ("Aold", "Bgap", "Hshadow", "Crect")


@dataclass(frozen=True)
class Case:
    name: str
    n: int
    days: int
    cap: int
    back: int
    slots: int
    pool: tuple
    edges: tuple
    roots: tuple
    labels: tuple


def assemble(name, graph, donors, back, slots=1, extra_b=(), roots=((0,), (0,))):
    names = tuple(z[0] for z in graph)
    assert len(names) == len(set(names)) and back not in donors
    aux = 2
    es = []
    for tag, u, v, w in graph:
        if tag in donors:
            work = 0
        elif tag == back or tag in extra_b:
            work = 1
        else:
            work = aux
            aux += 1
        es.append((u, v, w, work))
    n = 1+max(max(e[0], e[1]) for e in es)
    return Case(name, n, aux, 3, names.index(back), slots,
                tuple(names.index(z) for z in donors), tuple(es), roots, names)


def parallel(name, *, arm=20, back="g", extra=False, slots=1):
    # 0=h, 1=u, 2=v, 3=z, 4=x, 5=y, 6/7 left, 8/9 right.
    graph = [("f",4,5,1), ("e",1,2,2), ("p",1,3,1), ("g",0,3,100),
             ("hu",0,1,10), ("hv",0,2,10), ("vz",2,3,1),
             ("hx",0,4,arm), ("hy",0,5,arm)]
    for i in range(6,10):
        graph.extend(((f"pad{i}",1 if i<8 else 2,i,1), (f"padH{i}",0,i,11)))
    if extra:
        graph.extend((("jx",10,4,45),("hj",0,10,5)))
    return assemble(name, graph, ("f","e","p"), back, slots, ("hx",) if extra else ())


def equal_route(name, alt):
    # Equal root-to-s trees via vertices k=3 and l=4. Low vertex k is found first.
    graph = [("f",3,4,6), ("e",0,1,1), ("uh",0,2,6), ("hv",2,1,6),
             ("uk",0,3,1), ("ks",3,5,1), ("ul",0,4,1), ("ls",4,5,alt), ("hs",2,5,20)]
    return assemble(name, graph, ("f","e"), "ks", roots=((2,), (2,)))


def narrow(name, edgeLen):
    graph = [("f",3,5,50), ("e",0,1,edgeLen), ("uh",0,2,2), ("hv",2,1,2),
             ("g",2,3,20), ("ul",0,3,2), ("ul2",0,4,2), ("vr",1,5,2), ("vr2",1,6,2),
             ("lh",2,4,4), ("rh",2,5,4), ("rh2",2,6,4)]
    return assemble(name, graph, ("f","e"), "g", roots=((2,), (2,)))


def definitions():
    return (parallel("parallel_1"),parallel("approach_vz_closed",back="vz"),
            parallel("receiver_negative",extra=True),
            parallel("reverse_overlap_2",arm=7,slots=2),
            equal_route("tight_alternative",1),equal_route("tight_unknown_then_absent",2),
            narrow("weak_certificate",3),narrow("no_certificate_fallback",5))


def fixtures(path):
    cases = definitions()
    rows = [str(len(cases))]
    for t in cases:
        rows.append(" ".join(map(str,(t.name,t.n,t.days,t.cap,0,1,t.back,t.slots,len(t.edges),len(t.pool)))))
        for e in t.edges:
            rows.append(" ".join(map(str,e)))
        rows.append(" ".join(map(str,t.pool)))
        for r in t.roots:
            rows.append(" ".join(map(str,(len(r),*r))))
    path.write_text("\n".join(rows)+"\n", encoding="utf-8")


class Exact:
    def __init__(self,t):
        self.t=t
        self.by_day=tuple(frozenset(i for i,e in enumerate(t.edges) if d==e[3]) for d in range(t.days))
        assert len(set().union(*self.by_day))==len(t.edges)
        assert sum(map(len,self.by_day))==len(t.edges)
        self.ga,self.gb=self.by_day[:2]
        self.base=self.paths(frozenset())
        self.olda,self.oldb=self.paths(self.ga),self.paths(self.gb)
        self.base_abs=sum(map(sum,self.base))
        assert all(self.connected(self.paths(d)) and len(d)<=t.cap for d in self.by_day)
        self.old_abs=[self.absolute(self.paths(d)) for d in self.by_day]
        self.raw=sum(self.old_abs)
        self.denom=t.days*t.n*(t.n-1)
        self.only_minus_return=self.paths(self.ga|{t.back})
        self.old_fixed=self.sample(self.olda,self.oldb)
        self.deg=Counter(a for u,v,*_ in t.edges for a in (u,v))
        self.swaps={}
        for i in t.pool:
            sa=(self.ga-{i})|{t.back};sb=(self.gb-{t.back})|{i}
            all_days=(sa,sb,*self.by_day[2:])
            assert self.calendar(all_days)
            xa,xb=self.paths(sa),self.paths(sb)
            da,db=self.absolute(xa)-self.old_abs[0],self.absolute(xb)-self.old_abs[1]
            val=self.raw+da+db
            self.swaps[i]={"v":(da,db,val,self.round(val),int(self.connected(xa) and self.connected(xb))),
                           "xa":xa,"xb":xb,"proxy":self.sample(xa,xb)-self.old_fixed,
                           "gain":self.olda[t.edges[i][0]][t.edges[i][1]]-t.edges[i][2]}

    def calendar(self, days):
        ids=Counter(e for day in days for e in day)
        return len(ids)==len(self.t.edges) and all(x==1 for x in ids.values()) and all(len(y)<=self.t.cap for y in days)

    @lru_cache(None)
    def paths(self, closed):
        n=self.t.n
        d=[[0 if i==j else INF for j in range(n)] for i in range(n)]
        for e,(u,v,w,_) in enumerate(self.t.edges):
            if e not in closed:
                d[u][v]=min(d[u][v],w)
                d[v][u]=d[u][v]
        for k in range(n):
            ref=d[k]
            for a in d:
                w=a[k]
                if w>=INF:
                    continue
                for j,b in enumerate(ref):
                    if w+b<a[j]:
                        a[j]=w+b
        return tuple(tuple(x) for x in d)

    @staticmethod
    def connected(matrix):
        return INF not in matrix[0]

    def absolute(self,d):
        return sum(map(sum,d))-self.base_abs

    def round(self,raw):
        a,b=divmod(raw*1000,self.denom)
        return a+(b*2>=self.denom)

    def sample(self,a,b):
        return sum(sum((a,b)[i][r]) for i in (0,1) for r in self.t.roots[i])

    def open_only(self,e):
        return self.paths(self.ga-{e})

    def full_connect_scans(self, row):
        return sum(self.deg[i] for i,val in enumerate(row) if val<INF)


def decode(path):
    schema={
        "T": (("name","root","node"),("d","par","init","full")),
        "P": (("name","edge","mode","dir"),("cert","pairs","src","dst","columns","sort_cmp","search")),
        "E": (("name","edge"),("proxy","gap","dir")),
        "D": (("name",),("all_seq","skip","fill","checks")),
        "W": (("name","arm"),("picks",)),
        "L": (("name","arm","edge"),("da","db","raw","points","connected")),
        "R": (("name","arm"),("kept","raw","points","exact","rows","scans")),
        "M": (("name",),("raw","points","abs_a","abs_b","untouched","base_rows","base_scans",
                           "endpoint_rows","endpoint_scans","proxy_rows","proxy_scans","parent_steps","dag_scans")),
    }
    out=defaultdict(dict)
    text_keys={"name","arm"}
    list_keys={"all_seq","skip","fill","picks"}
    for row in path.read_text(encoding="utf-8").splitlines():
        tag,*fields=row.split("\t")
        ks,vs=schema[tag]
        assert len(fields)==len(ks)+len(vs),(tag,row)
        def value(f,key):
            if key in text_keys:return f
            if key in list_keys:return [] if f=="-" else list(map(int,f.split(",")))
            return int(f)
        keys=tuple(value(f,k) for f,k in zip(fields[:len(ks)],ks))
        vals={k:value(f,k) for f,k in zip(fields[len(ks):],vs)}
        assert keys not in out[tag]
        out[tag][keys]=vals
    return out


def mask(xs):
    return sum(1<<x for x in set(xs))


def analyze(path):
    tsv=decode(path)
    fixtures=definitions()
    stat=Counter()
    all_results={}
    all_certs={}
    status={}
    exacts={}
    expected=Counter()
    for t in fixtures:
        f=t.name; x=Exact(t);exacts[f]=x
        n=t.n; m=len(t.edges)
        roots={v for e in t.pool for v in t.edges[e][:2]}
        expected.update({"T":len(roots)*n,"P":len(t.pool)*6,"E":len(t.pool),"D":1,"W":len(ARMS),
                         "L":len(ARMS)*t.slots,"R":len(ARMS),"M":1})
        for r in roots:
            diag=[tsv["T"][f,r,v] for v in range(n)]
            assert tuple(t["d"] for t in diag)==x.olda[r]
            assert diag[r]["par"]==-1
            state=[None]*n;state[r]=True
            for v in sorted(range(n),key=lambda u:x.olda[r][u]):
                if r!=v:
                    pid=diag[v]["par"]
                    assert 0<=pid<m and pid not in x.ga
                    a,b,w,_=t.edges[pid]
                    assert v==a or v==b
                    u=b if v==a else a
                    assert x.olda[r][u]+w==x.olda[r][v] and state[u] is not None
                    state[v]=state[u] and pid!=t.back
                same=x.only_minus_return[r][v]==x.olda[r][v]
                assert x.only_minus_return[r][v]>=x.olda[r][v]
                assert state[v] is not None and (not state[v] or same)
                assert diag[v]["init"]==int(state[v])
                assert diag[v]["full"]==(1 if state[v] else 2 if same else 3)
                status[f,r,v]=(int(state[v]),diag[v]["full"])
                stat["path_slots"]+=1
                stat[f"verified_status_{diag[v]['full']}"]+=1
        a0=x.raw
        meta=tsv["M"][f,]
        assert tuple(meta[k] for k in ("raw","points","abs_a","abs_b","untouched"))==(
            a0,x.round(a0),*x.old_abs[:2],a0-sum(x.old_abs[:2]))
        b=(t.days+1)*n
        assert (meta["base_rows"],meta["base_scans"])==(b,b*2*m)
        assert (meta["endpoint_rows"],meta["endpoint_scans"],meta["parent_steps"])==(
            len(roots),len(roots)*2*m,len(roots)*(n-1))
        assert meta["dag_scans"]==sum(x.deg[v] for r in roots for v in range(n)
                                       if x.only_minus_return[r][v]==x.olda[r][v])
        src_cost=sum(map(len,t.roots))
        assert meta["proxy_rows"]==(1+len(t.pool))*src_cost
        initial=(x.olda,x.oldb)
        pr_cost=sum(x.full_connect_scans(a[r]) for side,a in enumerate(initial) for r in t.roots[side])
        for e in t.pool:
            out=x.swaps[e]
            for side,a in enumerate((out["xa"],out["xb"])):
                pr_cost+=sum(x.full_connect_scans(a[r]) for r in t.roots[side])
        assert meta["proxy_scans"]==pr_cost
        for key,val in meta.items():
            if key.endswith(("_rows","_scans","_steps")):stat[key]+=val
        cert={}
        for e in t.pool:
            for mode in (0,1,2):
                for direction in (0,1):
                    u,v,weight,_=t.edges[e]
                    if direction:u,v=v,u
                    row_u,row_v=x.olda[u],x.olda[v]
                    def keeping(root,i):
                        init,audit=status[f,root,i]
                        return mode==0 or (init==1 if mode==1 else audit in (1,2))
                    ss=[s for s in range(n) if keeping(u,s)]
                    tt=[r for r in range(n) if keeping(v,r)]
                    after=x.open_only(e) if mode==0 else x.swaps[e]["xa"]
                    ps={}
                    unoriented=set()
                    for s in ss:
                        for r in tt:
                            val=(row_u[r]-row_v[r]-weight)-2*row_u[s]
                            if val<=0:continue
                            assert row_u[r]>row_u[s]
                            assert (min(s,r),max(s,r)) not in unoriented
                            unoriented.add((min(s,r),max(s,r)))
                            assert after[s][r]<=row_u[s]+weight+row_v[r]
                            assert x.olda[s][r]-after[s][r]>=val
                            ps[(s,r)]=val
                    row=tsv["P"][f,e,mode,direction]
                    assert (row["cert"],row["pairs"],row["src"],row["dst"],row["columns"])==(
                        2*sum(ps.values()),len(ps),mask(s for s,_ in ps),mask(v for _,v in ps),len(tt))
                    assert row["sort_cmp"]>=0 and 0<=row["search"]<=len(ss)*(len(tt).bit_length())
                    stat[f"columns_mode_{mode}"]+=row["columns"]
                    stat[f"sort_cmp_mode_{mode}"]+=row["sort_cmp"]
                    stat[f"binary_probes_mode_{mode}"]+=row["search"]
                    stat["ordered_proof_witnesses"]+=len(ps)
                    cert[e,mode,direction]=(row,ps)
        all_certs[f]=cert
        aorder=sorted(t.pool,key=lambda e:(x.swaps[e]["proxy"],e))
        border=sorted(t.pool,key=lambda e:(-x.swaps[e]["gain"],e))
        def direct(e):
            return max((0,1),key=lambda z:(cert[e,1,z][0]["cert"],-z))
        for e in t.pool:
            assert tsv["E"][f,e]=={"proxy":x.swaps[e]["proxy"],"gap":x.swaps[e]["gain"],"dir":direct(e)}
        def row(e):
            return cert[e,1,direct(e)][0]
        def orientations(e,z):
            a,b=row(e),row(z)
            return bool(a["src"]&b["src"] and a["dst"]&b["dst"]),bool(a["src"]&b["dst"] and a["dst"]&b["src"])
        corder=sorted(t.pool,key=lambda e:(-row(e)["cert"],e))
        diverse=[]; skips=[]; fill=[]; checks=0
        for e in corder:
            if len(diverse)==t.slots:break
            if not row(e)["cert"]:continue
            hit=False
            for z in diverse:
                checks+=1
                if any(orientations(e,z)):hit=True;break
            if hit:
                skips.append(e)
                continue
            diverse.append(e)
        for e in aorder:
            if len(diverse)==t.slots:break
            if e not in diverse:
                diverse.append(e);fill.append(e)
        assert tsv["D"][f,]=={"all_seq":corder,"skip":skips,"fill":fill,"checks":checks}
        all_results[f]={"before":meta,"arms":{},"pool":{},"overlap":tsv["D"][f,]}
        for e in t.pool:
            best0=max(cert[e,0,side][0]["cert"] for side in (0,1))
            best1=max(cert[e,1,side][0]["cert"] for side in (0,1))
            best2=max(cert[e,2,side][0]["cert"] for side in (0,1))
            assert best1<=best2<=best0
            all_results[f]["pool"][t.labels[e]]={
                "raw_change":list(x.swaps[e]["v"][:2]),"raw":x.swaps[e]["v"][2],
                "points":x.swaps[e]["v"][3],"proxy":x.swaps[e]["proxy"],"gap":x.swaps[e]["gain"],
                "proof_pre":best0,"proof_surviving":best1,"proof_tight":best2,
                "direction":direct(e)}
        orders=[aorder[:t.slots],border[:t.slots],aorder[:t.slots],diverse]
        for arm, pick in zip(ARMS,orders):
            assert tsv["W"][f,arm]["picks"]==pick and len(set(pick))==t.slots
            meas=[]
            for e in pick:
                out=x.swaps[e];r=tsv["L"][f,arm,e]
                assert tuple(r[k] for k in ("da","db","raw","points","connected"))==out["v"]
                meas.append(r)
            selectable=[e for e in pick if x.swaps[e]["v"][-1] and x.swaps[e]["v"][-2]<x.round(a0)]
            if selectable:
                chosen=min(selectable,key=lambda e:(x.swaps[e]["v"][3],x.swaps[e]["v"][2],e))
                score=x.swaps[chosen]["v"][3];raw=x.swaps[chosen]["v"][2]
            else:
                chosen=-1;score=x.round(a0);raw=a0
            rows=2*n*t.slots
            scans=sum(x.full_connect_scans(r) for e in pick for key in ("xa","xb") for r in x.swaps[e][key])
            assert tsv["R"][f,arm]=={"kept":chosen,"raw":raw,"points":score,"exact":t.slots,"rows":rows,"scans":scans}
            stat[f"exact_{arm}"]+=t.slots; stat[f"exact_rows_{arm}"]+=rows
            all_results[f]["arms"][arm]=dict(tsv["R"][f,arm], picked=[t.labels[e] for e in pick],
                                               kept_label=t.labels[chosen] if chosen>=0 else "-", leaves=meas)
        assert tsv["R"][f,"Aold"]==tsv["R"][f,"Hshadow"]
        stat["overlap_skips"]+=len(skips);stat["fallback_add"]+=len(fill)
    assert all(len(tsv[tag])==qty for tag,qty in expected.items())
    # Pre-registered hand-checked witnesses: separate ranking, paired gain, path loss, and proof unknown.
    r=all_results["parallel_1"]
    assert r["arms"]["Bgap"]["picked"]==["f"] and r["arms"]["Aold"]["picked"]==["f"]
    assert r["arms"]["Crect"]["picked"]==["p"]
    assert r["pool"]["e"]["proof_surviving"]==400 and r["pool"]["p"]["proof_surviving"]==420
    assert r["pool"]["p"]["raw_change"]==[-444,12] and r["pool"]["f"]["raw_change"]==[-78,78]
    op=exacts["parallel_1"]
    assert all(min(op.open_only(e)[s][v] for e in op.t.pool)==op.paths(op.ga-set(op.t.pool))[s][v]
               for s in range(op.t.n) for v in range(op.t.n))
    rr=all_results["receiver_negative"]
    assert rr["pool"]["f"]["raw_change"][0]==-78 and sum(rr["pool"]["f"]["raw_change"])>=60
    assert rr["arms"]["Bgap"]["picked"]==["f"] and rr["arms"]["Bgap"]["kept"]==-1
    z=exacts["approach_vz_closed"];ep=z.t.labels.index("p")
    assert z.olda[6][2]==z.swaps[ep]["xa"][6][2]==21
    assert (6,2) in all_certs[z.t.name][ep,0,0][1]
    assert (6,2) not in all_certs[z.t.name][ep,1,0][1] and (6,2) not in all_certs[z.t.name][ep,2,0][1]
    ol=all_results["reverse_overlap_2"]; z=exacts["reverse_overlap_2"]
    e,p=z.t.labels.index("e"),z.t.labels.index("p")
    ca=all_certs[z.t.name][e,1,0][0];cb=all_certs[z.t.name][p,1,1][0]
    assert not (ca["src"]&cb["src"] and ca["dst"]&cb["dst"])
    assert (ca["src"]&cb["dst"] and ca["dst"]&cb["src"])
    assert e in ol["overlap"]["skip"] and ol["arms"]["Crect"]["picked"]==["p","f"]
    for name,st in (("tight_alternative",2),("tight_unknown_then_absent",3)):
        z=exacts[name]; e=z.t.labels.index("e")
        assert status[name,0,5]==(0,st)
        assert (5,1) not in all_certs[name][e,1,0][1]
        assert ((5,1) in all_certs[name][e,2,0][1])==(st==2)
        assert z.olda[5][1]==14 and z.swaps[e]["xa"][5][1]==3+(st==3)
    n=exacts["weak_certificate"];e=n.t.labels.index("e")
    assert n.olda[3][5]-n.swaps[e]["xa"][3][5]==1
    assert all((3,5) not in all_certs[n.t.name][e,2,side][1] and
               (5,3) not in all_certs[n.t.name][e,2,side][1] for side in (0,1))
    z=all_results["no_certificate_fallback"]
    assert not any(r["proof_surviving"] for r in z["pool"].values())
    assert z["arms"]["Aold"]["picked"]==z["arms"]["Crect"]["picked"]
    paired={}
    for arm in ARMS[:-1]:
        paired[arm]=dict(Counter("W" if x["arms"]["Crect"]["points"]<x["arms"][arm]["points"]
                                 else "T" if x["arms"]["Crect"]["points"]==x["arms"][arm]["points"]
                                 else "L" for x in all_results.values()))
    return {"scope":"fixed synthetic only, no contest inputs or timing","fixtures":len(fixtures),
            "literal_lines":sum(expected.values()),"counter":dict(sorted(stat.items())),
            "paired_C_lower_better":paired,"data":all_results}


def main():
    p=argparse.ArgumentParser()
    g=p.add_mutually_exclusive_group(required=True)
    g.add_argument("--fixtures",type=Path)
    g.add_argument("--check",type=Path)
    a=p.parse_args()
    if a.fixtures:fixtures(a.fixtures)
    else: print(json.dumps(analyze(a.check),indent=2,ensure_ascii=False))


if __name__=="__main__":
    main()
