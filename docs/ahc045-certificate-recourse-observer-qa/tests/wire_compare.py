#!/usr/bin/env python3
"""One approved assembly-only synthetic regression, with exact wire bytes saved per arm."""
import argparse
from hashlib import sha256
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryFile


def sha(data):
    return sha256(data).hexdigest()


def load_frozen(f):
    sys.dont_write_bytecode=True
    spec=importlib.util.spec_from_file_location("frozen_synthetic",f)
    helper=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(helper)
    return helper


def capture(binary, case, helper, dest, cut=None):
    _, sizes, L, _, _=case
    inp, xy=helper.artificial(case)
    dest.mkdir(parents=True,exist_ok=False)
    (dest/"input.raw").write_bytes(inp)
    raw=bytearray()
    replies=bytearray()
    prompts=bytearray()
    trace=[]
    split=[]
    # Keep partial wires even if an assertion fails.
    with TemporaryFile() as stderrfile:
        p=subprocess.Popen([str(binary.resolve())],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=stderrfile)
        try:
            p.stdin.write(inp);p.stdin.flush()
            count=0
            done=False
            while True:
                line=p.stdout.readline()
                assert line, "EOF before expected query or final forest"
                raw.extend(line)
                if line.strip()==b"!":
                    assert cut is None, "artificial cut position not exercised"
                    done=True
                    break
                prompts.extend(line)
                c, m, *q=line.split()
                q=list(map(int,q))
                assert c==b"?" and 2<=int(m)==len(q)<=L and len(set(q))==len(q)
                assert min(q)>=0 and max(q)<len(xy)
                count+=1
                assert count<=400
                oracle=helper.query_tree(q,xy)
                response="".join(f"{u} {v}\n" for u,v in oracle).encode("ascii")
                if count==cut:
                    # End the wire after a strict prefix, while legacy query is waiting.
                    response=b"".join(response.splitlines(keepends=True)[:-1])
                replies.extend(response)
                trace.append(dict(event=count,q=line.decode("ascii"),reply=response.decode("ascii")))
                split.append(len(response))
                if response:
                    p.stdin.write(response);p.stdin.flush()
                if count==cut:
                    break
            p.stdin.close()
            if done:
                tail=[]
                for _ in range(len(xy)):
                    line=p.stdout.readline()
                    assert line,"truncated synthetic forest"
                    raw.extend(line);tail.append(line)
                helper.check_forest(tail,sizes)
            surplus=p.stdout.read()
            raw.extend(surplus)
            assert not surplus,"unexpected solver stdout tail"
            rc=p.wait()
            assert rc==(0 if done else 1),(count,cut,rc)
            return dict(done=done,count=count,rc=rc,splits=split)
        finally:
            if p.poll() is None:
                p.kill();p.wait()
            stderrfile.seek(0)
            (dest/"stdout.raw").write_bytes(raw)
            (dest/"queries.raw").write_bytes(prompts)
            (dest/"oracle_replies.raw").write_bytes(replies)
            (dest/"stderr.raw").write_bytes(stderrfile.read())
            (dest/"events.json").write_text(json.dumps(trace,indent=2)+"\n")


def compare(case, tag, arms, helper, root, cut=None):
    old_dir=root/tag/"reference"
    obs_dir=root/tag/"observer"
    old=capture(arms[0],case,helper,old_dir,cut)
    new=capture(arms[1],case,helper,obs_dir,cut)
    assert old==new,(tag,old,new)
    matches={}
    for n in ("input.raw","stdout.raw","queries.raw","oracle_replies.raw","events.json"):
        x=(old_dir/n).read_bytes(); y=(obs_dir/n).read_bytes()
        assert x==y,(tag,n)
        matches[n]={"bytes":len(x),"sha256":sha(x)}
    prefix=b"AHC045OBS "
    old_err=(old_dir/"stderr.raw").read_bytes()
    obs_err=(obs_dir/"stderr.raw").read_bytes()
    lines=obs_err.splitlines(keepends=True)
    assert not any(x.startswith(prefix) for x in old_err.splitlines())
    assert b"".join(x for x in lines if not x.startswith(prefix))==old_err
    extra = [x[len(prefix):] for x in lines if x.startswith(prefix)]
    if cut is None:
        assert len(extra)==1,(tag,extra)
        tele=json.loads(extra[0])
        assert tele["version"]==1 and tele["status"] in {"no_fixed_pair","ok_observation_only"},(tag,tele)
        if case[0]=="no_small":
            assert tele["status"]=="no_fixed_pair",(tag,tele)
    else:
        # Legacy exits from the interrupted query before final stdout: no deferred report.
        assert not extra,(tag,extra)
        tele=None
    return dict(tag=tag,ret=old["rc"],questions=old["count"],cut=cut,metrics=tele,
                raw=matches,old_stderr_bytes=len(old_err),observer_stderr_bytes=len(obs_err))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--reference",required=True,type=Path)
    p.add_argument("--observer",required=True,type=Path)
    p.add_argument("--frozen-helper",required=True,type=Path)
    p.add_argument("--report-dir",required=True,type=Path)
    p.add_argument("--approved-synthetic-only",required=True,action="store_true")
    args=p.parse_args()
    helper=load_frozen(args.frozen_helper)
    arms=(args.reference,args.observer)
    root=args.report_dir
    by={}
    results=[]
    for c in helper.CASES:
        record=compare(c,c[0],arms,helper,root)
        results.append(record)
        by[c[0]]=record
        print(c[0],record["questions"],record["metrics"]["status"],"all wire bytes agree",flush=True)
    assert any(z["metrics"]["status"]=="ok_observation_only" for z in results)
    # These positions are determined solely by the frozen test contract:
    # one after the second started question, and one at the last started question
    # of the completed reference fixture, not by any candidate/score difference.
    c=helper.CASES[0]
    tail=by[c[0]]["questions"]
    assert tail>2
    for n,cut in (("cut_second",2),("cut_last_complete_question",tail)):
        result=compare(c,n,arms,helper,root,cut)
        assert result["ret"]==1 and result["metrics"] is None
        print(n,result["questions"],"same legacy exit; no telemetry",flush=True)
        results.append(result)
    (root/"SUMMARY.json").write_text(json.dumps({"regression":"pure_synthetic", "cases":results},indent=2)+"\n")


if __name__=="__main__":
    main()
