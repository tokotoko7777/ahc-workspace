#!/usr/bin/env python3
"""One frozen artificial Q20 480-ms matrix; separate from natural and formal runners."""
import argparse
import csv
from decimal import Decimal as Dec, ROUND_FLOOR, localcontext
from hashlib import sha256
import json
from pathlib import Path
import subprocess

FIXTURES = ("mono15","space15","cluster15","mono20","space20","cluster20")
ARMS = ("LG","LU","MG","MU")
BOUNDARIES = (("mono15","w17"),("cluster20","w17"),("mono15","w18"),("cluster20","w18"))
H, T, D = 1000, 24000, 120
POLLS = ("setup","search3","search4","accounts","physical-render",
         "old-score-proof","new-score-proof","output-commit")


def fnv(raw):
    h=14695981039346656037
    for byte in raw:
        h=((h^byte)*1099511628211)&((1<<64)-1)
    return h


def att(x):
    return sha256(x).hexdigest()


def dump(path, obj):
    path.write_text(json.dumps(obj,indent=2,sort_keys=True)+"\n",encoding="utf-8")


def fields(raw, head):
    line=[s for s in raw.decode("utf-8",errors="replace").splitlines() if s.startswith(head+" ")]
    assert len(line)==1,(head,len(line))
    data={}
    for pair in line[0].split()[1:]:
        k,v=pair.split("=",1)
        assert k not in data
        try:
            data[k]=int(v)
        except ValueError:
            data[k]=v
    return data


def command(exe,argv,root,timeout,raw=None):
    root.mkdir()
    arr=[str(exe),*map(str,argv)]
    dump(root/"argv.json",arr)
    try:
        p=subprocess.run(arr,input=raw,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=timeout)
    except subprocess.TimeoutExpired as e:
        (root/"stdout").write_bytes(e.stdout or b"")
        (root/"stderr").write_bytes(e.stderr or b"")
        (root/"timeout").write_text(str(timeout)+"\n")
        raise
    (root/"stdout").write_bytes(p.stdout)
    (root/"stderr").write_bytes(p.stderr)
    (root/"exit").write_text(str(p.returncode)+"\n")
    p.check_returncode()
    return p.stdout,p.stderr


def header(inp,name):
    data=inp.decode("ascii").splitlines()
    n,k,h,t,d=map(int,data[0].split())
    assert n==20 and k==int(name[-2:]) and (h,t,d)==(H,T,D) and len(data)==1+k+h
    p=[]
    for line in data[1:]:
        tokens=line.split()
        assert len(tokens)==3 and all(len(s)==7 and s[1]=="." for s in tokens)
        rgb=tuple(Dec(v) for v in tokens)
        assert all(0<=x<=1 for x in rgb)
        p.append(rgb)
    return k,p[:k],p[k:]


def board_shape(out):
    rows=out.decode("ascii").splitlines()
    assert 39+H<=len(rows)<=39+T
    ops=[tuple(map(int,row.split())) for row in rows[39:]]
    o,v=len(ops),sum(a[0]==1 for a in ops)
    assert H<=v<=o and sum(a[0]==2 for a in ops)==H
    return rows,ops,o,v


def replay(inp,name,out):
    """Independent 45-decimal graph replay; uncertain integer if near a half."""
    k,colors,y=header(inp,name)
    rows,ops,O,V=board_shape(out)
    NN=400
    edge=[set() for _ in range(NN)]
    for r,row in enumerate(rows[:39]):
        a=list(map(int,row.split()))
        assert len(a)==(19 if r<20 else 20) and set(a)<={0,1}
        for j,wall in enumerate(a):
            u=(r if r<20 else r-20)*20+j
            v=u+(1 if r<20 else 20)
            if not wall:
                edge[u].add(v);edge[v].add(u)

    def comp(start):
        out={start};q=[start]
        for u in q:
            for v in edge[u]:
                if v not in out:
                    out.add(v);q.append(v)
        return frozenset(out)

    groups={}
    pool={}
    def setgroup(key,state):
        pool[key]=state
        for u in key:
            groups[u]=key

    def pos(r,c):
        assert 0<=r<20 and 0<=c<20
        return 20*r+c

    with localcontext() as ctx:
        ctx.prec=45
        z=Dec(0)
        one=Dec(1)
        slack=Dec("1e-34")
        min_draw=Dec("0.999999")
        for u in range(NN):
            if u not in groups:
                setgroup(comp(u),(z,(z,z,z)))
        H0=V0=0
        total=z
        for op,r,c,*p in ops:
            u=pos(r,c)
            a=groups[u]
            volume,mass=pool[a]
            if op==1:
                i,=p
                assert 0<=i<k and volume<=len(a)+slack
                q=max(z,min(one,len(a)-volume))
                pool[a]=(volume+q,tuple(m+q*s for m,s in zip(mass,colors[i])))
                V0+=1
            elif op in (2,3):
                assert not p
                if op==2:
                    assert H0<H and volume+slack>=min_draw,(name,H0,volume)
                    total+=sum((m/volume-x)**2 for m,x in zip(mass,y[H0])).sqrt()
                    H0+=1
                nv=max(z,volume-one)
                pool[a]=(nv,tuple(m*nv/volume for m in mass) if nv else (z,z,z))
            else:
                assert op==4
                rr,cc=p
                assert abs(rr-r)+abs(cc-c)==1
                v=pos(rr,cc)
                b=groups[v]
                if v in edge[u]:
                    assert a==b
                    edge[u].remove(v);edge[v].remove(u)
                    a1=comp(u)
                    if v not in a1:
                        a2=a-a1
                        del pool[a]
                        ratio=Dec(len(a1))/len(a)
                        setgroup(a1,(volume*ratio,tuple(m*ratio for m in mass)))
                        setgroup(a2,(volume*(1-ratio),tuple(m*(1-ratio) for m in mass)))
                else:
                    edge[u].add(v);edge[v].add(u)
                    if a!=b:
                        v2,m2=pool[b]
                        del pool[a];del pool[b]
                        setgroup(a|b,(volume+v2,tuple(m+n for m,n in zip(mass,m2))))
        assert H0==H and V0==V
        error=total*10000
        # Avoid treating numerical evidence near round-half-up as certification.
        tol=Dec("1e-26")
        low=int((error+Dec("0.5")-tol).to_integral_value(rounding=ROUND_FLOOR))
        high=int((error+Dec("0.5")+tol).to_integral_value(rounding=ROUND_FLOOR))
        material=1+D*(V-H)
        return dict(O=O,V=V,H=H0,lo=material+low,hi=material+high,
                    material=material,error_scaled=str(error))


def capture(exe,root):
    info={}
    base=root/"old"
    base.mkdir()
    for name in FIXTURES:
        place=base/name
        place.mkdir()
        inp,_=command(exe,["fixture",name],place/"fixture",4)
        k,*_=header(inp,name)
        old,log=command(exe,["capture",name],place/"capture",8)
        a=fields(log,"Q20MATRIX_CAPTURE")
        assert (a["K"],a["H"],a["T"],a["D"])==(k,H,T,D) and a["old_fnv"]==fnv(old)
        assert 0<=a["warm_observed"]<=18 and a["old_score"]>=1
        _,_,O,V=board_shape(old)
        # No challenger call until all old bytes and exact observed warm are frozen.
        a.update(id=name,input_fnv=fnv(inp),input_sha=att(inp),old_sha=att(old),old_O=O,old_V=V)
        cap=(f"Q20_MATRIX_OLD1 {name} {a['old_score']} {a['warm_observed']} {O} {V} "
             f"{a['old_fnv']} {a['input_fnv']}\n").encode("ascii")+old
        a["capsule_sha"]=att(cap)
        (place/"capsule").write_bytes(cap)
        info[name]=a
    dump(root/"old-freeze.json",info)
    (root/"old-freeze.sha256").write_text(att((root/"old-freeze.json").read_bytes())+"\n")
    return info


def rota(i):
    i%=len(ARMS)
    return ARMS[i:]+ARMS[:i]


def planned():
    p=[(n,"observed",arm) for i,n in enumerate(FIXTURES) for arm in rota(i)]
    p.extend((n,c,arm) for i,(n,c) in enumerate(BOUNDARIES) for arm in rota(i+len(FIXTURES)))
    return p


def probe(exe,root):
    for i,(name,context,arm) in enumerate(planned()):
        capsule=(root/"old"/name/"capsule").read_bytes()
        path=root/"probes"/f"{i:02d}-{name}-{context}-{arm}"
        command(exe,["probe",name,arm,context,path/"candidate.out",path/"prefix"],path,3,capsule)


def equal_proof(p):
    return p["lo"]==p["hi"]


def old_audit(root,a):
    p=root/"old"/a["id"]
    inp=(p/"fixture/stdout").read_bytes()
    old=(p/"capture/stdout").read_bytes()
    capsule=(p/"capsule").read_bytes()
    assert att(inp)==a["input_sha"] and att(old)==a["old_sha"] and att(capsule)==a["capsule_sha"]
    cert=replay(inp,a["id"],old)
    assert (a["old_O"],a["old_V"])==(cert["O"],cert["V"])
    a=dict(a,independent=cert)
    if not equal_proof(cert):
        a["old_precision"]="independent-ambiguous"
    elif a["old_score"]==cert["lo"]:
        a["old_precision"]="same-singleton"
    else:
        a["old_precision"]="claimed-differs-not-eligible-for-certificate"
    return inp,old,a


def readback(root):
    frozen=(root/"old-freeze.json").read_bytes()
    assert (root/"old-freeze.sha256").read_text().strip()==att(frozen)
    rows=[];prefixes={};completed_by_case={};physical={}
    ref={n:old_audit(root,a) for n,a in json.loads(frozen).items()}
    for i,(name,context,arm) in enumerate(planned()):
        p=root/"probes"/f"{i:02d}-{name}-{context}-{arm}"
        inp,old,refa=ref[name]
        assert (p/"exit").read_text().strip()=="0"
        d=fields((p/"stderr").read_bytes(),"Q20MATRIX_PROBE")
        assert (d["id"],d["context"],d["arm"])==(name,context,arm)
        assert (d["case_fnv"],d["old_at"],d["old_O"],d["old_V"],d["old_fnv"],d["warm_observed"])==(
                refa["input_fnv"],refa["old_score"],refa["old_O"],refa["old_V"],
                refa["old_fnv"],refa["warm_observed"])
        assert d["warm_used"]==(refa["warm_observed"] if context=="observed" else int(context[1:]))
        assert d["poll_total"]==sum(d["poll_"+ph] for ph in POLLS)
        assert d["slice_us"]==480000 and d["late"] in (0,1)
        assert 0<=d["q3"]<=H and 0<=d["q4_seen"]<=d["q4_positive"]<=H
        if arm.startswith("L"):
            assert d["m_emit"]==d["m_index"]==d["m_query"]==0
        elif d["q3"]:
            assert d["m_started"]>=d["m_complete"]>=d["q3"] and d["m_index"]>0
        veto=(arm.endswith("G") and d["warm_used"]<18)
        assert veto==(d["reason"]=="old-warm-incomplete")
        if veto:
            assert d["poll_total"]==d["q3"]==d["search_algo_done"]==d["whole_complete"]==0
        prefix=[list(map(int,l.split())) for l in (p/"prefix").read_text().splitlines()]
        assert len(prefix)==d["q3"]
        for j,(q,v) in enumerate(prefix,1):
            assert q==j
            assert prefixes.setdefault((name,j),v)==v,("same canonical prefix",name,arm,context,j)
        candidate=p/"candidate.out"
        chosen=(p/"stdout").read_bytes()
        assert fnv(chosen)==d["chosen_fnv"]
        ready=bool(d["whole_complete"])
        assert ready==candidate.exists()
        assert not ready or (not d["late"] and d["search_algo_done"] and d["q3"]==H and
                             d["q4_seen"]==d["q4_positive"])
        if ready:
            c=candidate.read_bytes()
            assert fnv(c)==d["candidate_fnv"]
            digest=att(c)
            signature=(digest,d["qbest"],d["candidate_O"],d["candidate_V"])
            assert completed_by_case.setdefault(name,signature)==signature,("completed candidate invariance",name,arm,context)
            if (name,digest) not in physical:
                physical[name,digest]=replay(inp,name,c)
            cp=physical[name,digest]
            assert (d["candidate_O"],d["candidate_V"])==(cp["O"],cp["V"])
            assert cp["lo"]<=d["qbest"]<=cp["hi"],(name,arm,context,cp,d["qbest"])
            d["candidate_sha"]=digest
            d["candidate_independent"]=cp
        else:
            assert not d["selected"] and d["candidate_O"]==-1 and d["candidate_V"]==-1
        if d["selected"]:
            assert ready and chosen==c and d["proof_promote"]
            assert d["q_old_lo"]==d["q_old_hi"]==d["old_at"]
            assert d["q_new_lo"]==d["q_new_hi"]==d["qbest"] and d["qbest"]<d["old_at"]
            assert refa["independent"]["lo"]<=d["old_at"]<=refa["independent"]["hi"]
            assert (d["realised_O"],d["realised_V"])==(cp["O"],cp["V"])
        else:
            assert chosen==old and (d["realised_O"],d["realised_V"])==(refa["old_O"],refa["old_V"])
        d["chosen_sha"]=att(chosen)
        d["old_precision"]=refa["old_precision"]
        d["guard_veto"]=veto
        rows.append(d)
    assert len(rows)==40
    def count(rs):
        return {arm:dict(rows=sum(d["arm"]==arm for d in rs),
                         complete=sum(d["whole_complete"] for d in rs if d["arm"]==arm),
                         search_done=sum(d["search_algo_done"] for d in rs if d["arm"]==arm),
                         selected=sum(d["selected"] for d in rs if d["arm"]==arm),
                         veto=sum(d["guard_veto"] for d in rs if d["arm"]==arm))
                for arm in ARMS}
    primary=[x for x in rows if x["context"]=="observed"]
    boundary=[x for x in rows if x["context"]!="observed"]
    assert (len(primary),len(boundary))==(24,16)
    dump(root/"summary.json",dict(engine="fixed artificial only",old_freeze=att(frozen),
         old={n:a for n,(_,_,a) in ref.items()},primary_counts=count(primary),
         boundary_counts=count(boundary),rows=rows,
         unique_canonical_prefixes=len(prefixes),distinct_complete_candidates=len(physical)))
    cols=("id","context","arm","warm_observed","warm_used","old_at","old_O","reason","phase",
          "guard_veto","q3","q4_seen","q4_positive","search_algo_done","whole_complete","selected",
          "qbest","candidate_O","realised_O","realised_claim","old_precision","late","verify_us",
          "poll_total",*("poll_"+ph for ph in POLLS))
    with (root/"summary.csv").open("x",encoding="utf-8",newline="") as f:
        w=csv.DictWriter(f,fieldnames=cols,extrasaction="ignore")
        w.writeheader();w.writerows(rows)
    print("observed",count(primary),"boundary",count(boundary))


def main():
    pa=argparse.ArgumentParser()
    pa.add_argument("binary",type=Path)
    pa.add_argument("out",type=Path)
    a=pa.parse_args()
    root=a.out.resolve()
    root.mkdir();(root/"probes").mkdir()
    exe=a.binary.resolve()
    dump(root/"preregistered-order.json",planned())
    (root/"binary.sha256").write_text(att(exe.read_bytes())+"\n")
    capture(exe,root)
    probe(exe,root)
    readback(root)


if __name__=="__main__":
    main()
