#!/usr/bin/env python3
"""One approved fixed-work diagnostic. No original solver, generator or official scorer."""
import csv
import datetime as dt
import fcntl
import hashlib
import io
import json
import os
import re
import sys
from collections import Counter
from pathlib import Path
from authorized_archive_reader import PACKS, INPUT_FIELDS, EXPECTED_ROSTER, OLD_SOURCE, LOCK_ID, archive_read, nofollow
from indexer import Parent, Recipe, Site, search, recipes_wall, propose, evaluate, patched, Reject
from oracle import Invalid, Program, check, compact, motion, read_grid, replay, shortest, semantic

ROOT=Path(__file__).resolve().parent
OUT=ROOT/"result"
ROLES=("OLD","WALL","S","RPLUS")
REQUIRED={"ROSTER.csv","PROTOCOL.md","authorized_archive_reader.py",
          "oracle.py","indexer.py","run_once.py","readback.py",
          "toy/positive.in","toy/positive.base.out","toy/next_read_negative.in","toy/next_read_negative.base.out",
}
SHA=re.compile(r"[0-9a-f]{64}")


def now():
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="microseconds")


def sha(b):
    return hashlib.sha256(b).hexdigest()


def put(path,data):
    with path.open("x",encoding="utf-8",newline="\n") as f:
        f.write(json.dumps(data,ensure_ascii=True,sort_keys=True,indent=2)+"\n")


def manifest():
    sealed={}
    for s in (ROOT/"PRE_RUN_SHA256SUMS").read_text().splitlines():
        dig,blank,path=s.partition("  ")
        check(blank and SHA.fullmatch(dig) and path in REQUIRED and path not in sealed,"pre_manifest_fields")
        check(dig==sha((ROOT/path).read_bytes()),"pre_manifest_bytes")
        sealed[path]=dig
    check(set(sealed)==REQUIRED and sealed["ROSTER.csv"]==EXPECTED_ROSTER,"pre_manifest_missing")
    return sealed


def roster():
    rd=csv.DictReader(io.StringIO((ROOT/"ROSTER.csv").read_text(encoding="ascii")))
    check(tuple(rd.fieldnames or ())==INPUT_FIELDS,"roster_output_fields")
    rows=list(rd)
    ix=0
    for g,(_,_,_,_,r) in PACKS.items():
        for j in range(r):
            x=rows[ix];ix+=1
            f=f"{j:04d}"
            check((x["cohort"],x["file"],x["input_member"],x["stdout_member"],x["old_source_sha256"])
                  ==(g,f,f"input/probe/{f}.txt",f"output/probe/{f}.base.out",OLD_SOURCE),"roster_key_binding")
            check(all(SHA.fullmatch(x[k]) for k in ("input_sha256","stdout_sha256","old_motion_sha256")),"roster_hashes")
    check(ix==len(rows)==len({r["seed"] for r in rows})==20,"roster_length")
    return rows


def bounded_old(raw_in,raw_out):
    g=read_grid(raw_in)
    base,ev=replay(g,raw_out)
    x=shortest(g)
    check(x==len(ev) and all(e.p!=e.end for e in ev),"base_not_shortest")
    compacted,events=compact(g,base,ev)
    return (g,base,ev,Parent(g,compacted,events).setup())


def tiny_wall_exhaustive(p,i):
    """Small-plate cross-check: direct edit enumeration and wholly independent replay."""
    g,old,ev=p.g,p.p,p.trace
    old_at=ev[i]
    prev=ev[i-1]
    frozen_keys={e.k for j,e in enumerate(ev) if j not in (i-1,i)}
    repairs=[]
    for entry_key,action in sorted(old.rows.items()):
        if entry_key[0]!=old_at.k[0] or entry_key[1]==old_at.k[1] or action[1]==old_at.k[1]:
            continue
        if action[2]>=4 or g.step(old_at.p,action[2])!=old_at.p or not any(
            e.k==entry_key and e.end!=e.p for j,e in enumerate(ev) if j not in (i-1,i)
        ):
            continue
        if prev.k in frozen_keys or prev.k==entry_key:
            continue
        node_after=action[0],action[1]
        if node_after==entry_key:
            continue
        if node_after in frozen_keys:
            rows=(old.rows[node_after],)
        else:
            rows=((a,q,d) for a in range(old.c) for q in range(old.q) for d in range(5))
        for after_action in rows:
            fixed=old.rows.copy()
            fixed[prev.k]=(prev.row[0],entry_key[1],prev.row[2])
            if node_after==prev.k and fixed[prev.k]!=after_action:
                continue
            fixed[node_after]=after_action
            candidate=Program(old.c,old.q,old.board,fixed)
            try:
                _, yy=replay(g,candidate.text(g.n))
            except Invalid:
                continue
            if len(yy)!=len(ev)+1 or yy[i].k!=entry_key or yy[i].p!=old_at.p or yy[i].end!=old_at.p:
                continue
            if (yy[i].g0,yy[i].g1)!=(old_at.g0,old_at.g0):
                continue
            if any((e.p,e.end,e.row[2],e.g0,e.g1)!=
                   (a.p,a.end,a.row[2],a.g0,a.g1) or (j not in (i-1,i) and e!=a)
                   for j,e in enumerate(ev) for a in [yy[j+(j>=i)]]):
                continue
            after,_=compact(g,candidate,yy)
            repairs.append((entry_key,after.c+after.q))
    return sorted(set(repairs))


def tiny_qa():
    all_rows={}
    for shape in ("positive","next_read_negative"):
        raw=(ROOT/"toy"/f"{shape}.in").read_bytes()
        ans=(ROOT/"toy"/f"{shape}.base.out").read_bytes()
        g,p0,ev,p=bounded_old(raw,ans)
        armstats={role:search(p,role)[0] for role in ROLES}
        i=1
        qold=p.trace[i].k[1]
        check(qold==2 and p.states[qold]==1 and not p.outside(p.trace[i-1].k,i),"toy_missing_necessary_entry")
        dg=(1,1)
        required=p.trace[i].row
        donor=p.p.rows[dg]
        exitkey=donor[:2]
        exitrow=p.p.rows[exitkey]
        check(g.step(p.trace[i].p,donor[2])==p.trace[i].p and p.donor_outside(dg,i)
              and exitkey[1]!=qold and exitrow[1:]==required[1:],"toy_missing_mask_direction_state")
        indexed=[]
        for recipe in recipes_wall(p):
            if recipe.site.i!=i:
                continue
            try:
                change=propose(p,recipe)
                edited,_=evaluate(p,recipe,change)
            except (Reject,Invalid):
                continue
            indexed.append((recipe.params[0],edited.c+edited.q))
        indexed=sorted(set(indexed))
        exhaustive=tiny_wall_exhaustive(p,i)
        check(indexed==exhaustive,"toy_index_does_not_match_exhaustive_witnesses")
        result={"old_raw_score":p0.c+p0.q,"old_compacted_score":p.original_score,
                "old_steps":len(ev),"input_sha256":sha(raw),"parent_sha256":sha(ans),
                "arms":armstats,"index_and_independent_bruteforce":exhaustive}
        none,_=search(p,"WALL",0,0)
        none2,_=search(p,"RPLUS",32,0)
        check(none["best_sha256"]==none2["best_sha256"]==p.hash
              and none["allocated"]==none2["allocated"]==none["readouts"]==none2["readouts"]==0,
              "cap_did_not_preserve_legal_baseline")
        result["cap_fallback_sha256"]=p.hash
        if shape=="positive":
            check(not next(x for x in p.sites if x.i==1).live_paint and exhaustive==[((1,1),6)],
                  "toy_positive_witness")
            check(p.original_score==7 and armstats["WALL"]["best_score"]==6
                  and armstats["WALL"]["best_C"]==4 and armstats["WALL"]["best_Q"]==2
                  and armstats["WALL"]["best_steps"]==7 and armstats["WALL"]["best_kind"]=="W"
                  and all(armstats[role]["best_score"]==7 for role in ("OLD","S","RPLUS")),
                  "toy_positive_not_strict")
            chosen=next(x for x in recipes_wall(p) if x.params[0]==dg and x.site.i==i)
            example,_=evaluate(p,chosen,propose(p,chosen))
            (OUT/"toy_positive_wall.out").write_bytes(example.text(g.n))
        else:
            site=next(x for x in p.sites if x.i==1)
            check(site.live_paint and required[0]!=exitrow[0] and p.outside(exitkey,1) and not exhaustive,
                  "toy_not_a_live_next_read_counterexample")
            prev=p.trace[0]
            changed=patched(p,((prev.k,(prev.row[0],dg[1],prev.row[2])),))
            try:
                replay(g,changed.text(g.n))
            except Invalid as e:
                result["forced_counterexample_independent_rejection"]=str(e)
            else:
                raise Invalid("forced_next_read_counterexample_was_legal")
            check(armstats["WALL"]["best_kind"]=="BASE" and armstats["WALL"]["best_score"]==p.original_score,
                  "toy_negative_was_kept")
            (OUT/"toy_negative_forced.out").write_bytes(changed.text(g.n))
        all_rows[shape]=result
    put(OUT/"artificial_QA.json",all_rows)
    return all_rows


def make_case(row,members,fail):
    v={k:row[k] for k in ("cohort","file","seed","T","X","base_steps","free_T_minus_base")}
    v["status"]="UNKNOWN"
    old,oldout=row["input_member"],row["stdout_member"]
    try:
        check(old in members and oldout in members,"missing_"+fail.get(old,fail.get(oldout,"permitted_member")))
        data,ans=members[old],members[oldout]
        v.update(input_sha256=sha(data),stdout_sha256=sha(ans))
        check(v["input_sha256"]==row["input_sha256"] and v["stdout_sha256"]==row["stdout_sha256"],"paired_sha")
        g, p0, ev, p=bounded_old(data,ans)
        mh=sha(motion(g,ev))
        check(mh==row["old_motion_sha256"],"paired_motion_sha")
        check((g.n,len(g.goals),g.t,len(ev),g.t-len(ev))
              ==tuple(int(row[k]) for k in ("N","K","T","X","free_T_minus_base")),"paired_metadata")
        v.update(old_motion_sha256=mh,raw_score=p0.c+p0.q,compact_score=p.original_score,
                 compact_C=p.p.c,compact_Q=p.p.q,compact_sha256=p.hash,site_counts=dict(p.site_counts))
        v["arms"]={}
        for role in ROLES:
            info, log=search(p,role)
            v["arms"][role]={"summary":info,"candidates":log}
        v["status"]="VERIFIED"
    except (Invalid,ValueError,IndexError,UnicodeError) as e:
        v["reason"]=str(e)
    return v


def result_summary(rows):
    good=tuple(r for r in rows if r["status"]=="VERIFIED")
    sums={"roster": len(rows),"verified":len(good),"unknown":len(rows)-len(good),
          "total_absolute_raw_parent":sum(r["raw_score"] for r in good),
          "total_absolute_common_compacted_parent":sum(r["compact_score"] for r in good),
          "site_counts":dict(sum((Counter(r["site_counts"]) for r in good),Counter()))}
    scores={}
    for arm in ROLES:
        xs=[r["arms"][arm]["summary"] for r in good]
        scores[arm]={"nominal_cases":len(rows),"verified_cases":len(good),
                     "unknown_cases":len(rows)-len(good),
                     **{k:sum(x[k] for x in xs) for k in ("best_score","readouts","allocated","legal","failed",
                                                            "candidate_cap_hit","readout_cap_hit")},
                     "wins_vs_shared_baseline":sum(x["best_score"]<x["base_score"] for x in xs),
                     "retained_baseline":sum(x["best_kind"]=="BASE" for x in xs),
                     "best_kinds":dict(Counter(x["best_kind"] for x in xs)),
                     "legal_kinds":dict(sum((Counter(x["legal_by_kind"]) for x in xs),Counter()))}
    sums["arms"]=scores
    sums["WALL_minus_controls"]={}
    for arm in ("OLD","S","RPLUS"):
        vals=[r["arms"]["WALL"]["summary"]["best_score"]-r["arms"][arm]["summary"]["best_score"] for r in good]
        sums["WALL_minus_controls"][arm]={"difference":sum(vals),
                                         "W":sum(e<0 for e in vals),"T":sum(e==0 for e in vals),
                                         "L":sum(e>0 for e in vals),"unknown":len(rows)-len(good)}
    return sums


def main():
    check(len(sys.argv)==3,"argument_count")
    base,lock=map(Path,sys.argv[1:])
    check(base.is_absolute() and lock.is_absolute() and os.sched_getaffinity(0)=={8},"requires_CPU8")
    sealed=manifest()
    registered=roster()
    fd=nofollow(lock)
    st=os.fstat(fd)
    check((st.st_dev,st.st_ino)==LOCK_ID,"wrong_shared_lock")
    try:
        fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB)
    except BlockingIOError:
        os.close(fd)
        print("BUSY: no interpreter/raw work started",flush=True)
        return 75
    acquired=now()
    started=False
    try:
        print("LOCK_ACQUIRED",acquired,"65040:1222241 CPU8",flush=True)
        OUT.mkdir()
        started=True
        put(OUT/"OPEN.json",{"lock":list(LOCK_ID),"cpu":8,"acquired":acquired,"sealed":sealed})
        try:
            tiny_qa()
        except Exception as e:
            put(OUT/"ARTIFICIAL_FAILURE.json",{"status":"FAIL_NO_REAL_ARCHIVES_READ",
                                               "error_type":type(e).__name__,"reason":str(e)})
            raise
        print("ARTIFICIAL_PASS",flush=True)
        rows=[]
        packs={}
        for k in PACKS:
            cohort=[r for r in registered if r["cohort"]==k]
            source,errors,proof=archive_read(base,k,cohort)
            packs[k]=proof
            rows.extend(make_case(row,source,errors) for row in cohort)
        put(OUT/"archive_proof.json",packs)
        with (OUT/"per_case.jsonl").open("x",encoding="utf-8",newline="\n") as f:
            for row in rows:
                f.write(json.dumps(row,ensure_ascii=True,sort_keys=True)+"\n")
        summary=result_summary(rows)
        put(OUT/"summary.json",summary)
        print("FIXED_DEVELOPMENT_COMPLETE",summary["verified"],"of",summary["roster"],
              "unknown",summary["unknown"],flush=True)
    finally:
        fcntl.flock(fd,fcntl.LOCK_UN)
        released=now()
        os.close(fd)
        print("LOCK_RELEASED",released,flush=True)
        if started:
            put(OUT/"LOCK_EVENTS.json",{"acquired":acquired,"released":released,"lock":list(LOCK_ID),"cpu":8})
    return 0


if __name__=="__main__":
    sys.exit(main())
