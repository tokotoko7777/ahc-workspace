"""A counting/journal contract model. No input, graph, solver, old roster, or timer."""
from collections import Counter
import json
from pathlib import Path
import tempfile

class LedgerError(Exception):
    pass

class Trace:
    def __init__(self, path):
        self.path = path
        self.seq = 0

    def write(self, **event):
        with self.path.open("a", encoding="utf-8") as f:
            print(json.dumps(event, sort_keys=True, separators=(",",":")), file=f)
            f.flush()  # explicit research-only checkpoint; not benchmarked

    def actual_call(self, key, *, interrupted=False):
        self.seq += 1
        ticket = self.seq
        self.write(tag="scan_start", ticket=ticket, key=list(key))
        # A fake scanner is pure and cannot read any old experiment or input.
        if interrupted:
            return
        self.write(tag="scan_finish", ticket=ticket, key=list(key), failed=0)

def read(path):
    prefix, torn = [], False
    for row in path.open(encoding="utf-8"):
        try:
            prefix.append(json.loads(row))
        except json.JSONDecodeError:
            torn = True
            break
    return prefix,torn

def call_keys(passes, slots):
    # Independent expected *coordinates*; this does not parse loop markers.
    ans = [("raw",-1,-1),("post-repair",-1,-1)]
    ans += [("repair-base",r,-1) for r in range(passes)]
    ans += [("repair-slot",r,s) for r in range(passes) for s in range(slots)]
    ans += [("fill-slot",r,s) for r in range(passes) for s in range(slots)]
    return Counter(ans)

def audit(rows, passes, slots, printed_metric):
    expected = call_keys(passes, slots)
    begun, done, actual = {}, set(), Counter()
    for r in rows:
        if r["tag"] == "scan_start":
            i,k = r["ticket"], tuple(r["key"])
            if i in begun:
                raise LedgerError("duplicate ticket")
            begun[i] = k
        if r["tag"] == "scan_finish":
            i,k = r["ticket"], tuple(r["key"])
            if begun.get(i) != k or i in done:
                raise LedgerError("completion without unique matching begin")
            done.add(i); actual[k] += 1
    if done != set(begun):
        raise LedgerError("a scan was interrupted")
    if actual != expected:
        raise LedgerError("same count is insufficient: exact slot mismatch")
    if sum(actual.values()) != printed_metric:
        raise LedgerError("printed counter does not measure actual calls")
    return sum(actual.values())

def draft(w,stage,body):
    w.write(tag="draft", stage=stage, arm="unit", sweep=0, fixture="no-graph-stub",
            payload=body, score_status="not adopted")

def writer(path, p, c, fault=""):
    w=Trace(path)
    def probe(k):
        if fault=="offsetting" and k==("fill-slot",0,1):
            return
        if fault=="interrupted" and k==("repair-slot",0,0):
            w.actual_call(k, interrupted=True)
            return
        w.actual_call(k)
        if fault=="offsetting" and k==("fill-slot",0,0):
            w.actual_call(k)
    probe(("raw",-1,-1))
    draft(w,"raw",["synthetic","raw",idless_tag])
    for r in range(p):
        probe(("repair-base",r,-1))
        for s in range(c):
            probe(("repair-slot",r,s))
    probe(("post-repair",-1,-1))
    draft(w,"after_repair",["synthetic","repair",idless_tag])
    for r in range(p):
        w.write(tag="fill_pass", row=r)
        for s in range(c):
            probe(("fill-slot",r,s))
    draft(w,"after_fill",["synthetic","filled",idless_tag])
    w.write(tag="independent_verifier_stub", raw=False, repair=True, filled=True)
    printed_metric = 2+p*(1+2*c)+(p if fault=="double" else 0)
    w.write(tag="metric", value=printed_metric)
    rows,_=read(path)
    try:
        audit(rows,p,c,printed_metric)
    except LedgerError:
        # Preserve logs before refusing comparison. No actual candidate to commit.
        w.write(tag="guard_failed")
        return
    w.write(tag="guard_passed")
    w.write(tag="fake_commit")

def state(rows, torn):
    stages = [r["stage"] for r in rows if r["tag"]=="draft"]
    complete = [r["tag"] for r in rows][-2:] == ["guard_passed","fake_commit"] and not torn
    return stages, complete

idless_tag = "nonassignment unit payload"
out={}
with tempfile.TemporaryDirectory(prefix="ahc023-meter-mock-") as d:
    d=Path(d)
    for name,p,c,f,expected in [
        ("one_slot",1,1,"",5),
        ("multiple",2,3,"",16),
        ("empty_tape",2,0,"",4),
        ("double_count_outer_fill",1,2,"double",None),
        ("offsetting_duplicate_missing",1,2,"offsetting",None),
        ("interrupted_scanner",1,1,"interrupted",None),
    ]:
        file=d/f"{name}.jsonl"
        writer(file,p,c,f)
        rows,torn=read(file)
        metric=next(r["value"] for r in rows if r["tag"]=="metric")
        pending,passed=state(rows,torn)
        assert pending == ["raw","after_repair","after_fill"]
        assert any(r["tag"]=="independent_verifier_stub" for r in rows)
        try:
            measured=audit(rows,p,c,metric)
            error=None
        except LedgerError as e:
            measured=None
            error=str(e)
        assert measured==expected and passed==(measured is not None)
        out[name]=dict(calls=measured, printed=metric, committed=passed,
                       saved_drafts=len(pending), error=error)
    # A partial trailing write cannot accidentally authorize a candidate.
    broken=d/"partial.jsonl"
    writer(broken,1,1,"")
    clean,torn=read(broken)
    assert not torn and state(clean,torn)[1]
    with broken.open("a") as f:
        f.write('{"tag":"next_round_draft"')
    rows,torn=read(broken)
    pending,passed=state(rows,torn)
    assert torn and len(pending)==3 and not passed
    out["torn_tail"]=dict(committed=passed,saved_drafts=len(pending),partial=torn)
assert out["double_count_outer_fill"]["error"]=="printed counter does not measure actual calls"
assert out["offsetting_duplicate_missing"]["error"]=="same count is insufficient: exact slot mismatch"
assert out["interrupted_scanner"]["error"]=="a scan was interrupted"
print(json.dumps(out,ensure_ascii=False,indent=2))

