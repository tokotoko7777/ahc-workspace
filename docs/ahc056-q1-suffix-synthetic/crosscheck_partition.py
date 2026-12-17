#!/usr/bin/env python3
"""Exact result from C++ vs non-isomorphic event partitions and a separate board replay."""
import argparse
import importlib.util
import itertools
import json
from pathlib import Path
import subprocess


def main():
    p=argparse.ArgumentParser()
    p.add_argument("binary")
    p.add_argument("oracle_path",type=Path)
    args=p.parse_args()
    spec=importlib.util.spec_from_file_location("small_reference",args.oracle_path)
    ref=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(ref)
    commands=[list(itertools.product(ref.DIRS,repeat=n)) for n in range(5)]
    cases=[]
    for mask in range(16):
        adj=ref.full_grid(2,mask)
        if not ref.connected(adj):
            continue
        for start,ds in itertools.product(range(4),itertools.chain.from_iterable(commands)):
            pos,finish=ref.positions(adj,start,ds)
            words,times=ref.words_and_visits(4,pos,ds)
            cases.append((adj,start,ds,pos,finish,words,times))
    assert len(cases)==15620
    feed=str(len(cases))+"\n"+"\n".join(" ".join(w or "-" for w in t[5]) for t in cases)+"\n"
    out=subprocess.run([args.binary],check=True,text=True,input=feed,capture_output=True).stdout.splitlines()
    assert len(out)==len(cases)
    zero=stay=0
    max_comp=0
    for sample,line in zip(cases,out):
        adj,start,ds,pos,finish,words,times=sample
        row=list(map(int,line.split()))
        C,M,flat,work=row[:4]
        board=row[4:8]
        assert len(row)==8+2*M and M in (0,C)
        assert flat==sum(len(w) for w in words)+sum(bool(w) for w in words)+1
        assert C==ref.independent_unary_event_partition(times,ds)
        assert 0<=work<=2*flat
        max_comp=max(max_comp,work)
        rules=list(zip(row[8::2],row[9::2]))
        assert all(0<=x<C for x in board)
        assert all(0<=a<C and 0<=d<5 for a,d in rules)
        now=start
        for time,cmd in enumerate(ds):
            assert now==pos[time]
            col=board[now]
            assert col<M
            paint,d=rules[col]
            assert ref.DIRS[d]==cmd
            board[now]=paint
            now=adj[now][ref.DIRS[d]]
        assert now==finish
        zero+=not ds
        stay+="S" in ds
    assert (zero,stay)==(20,8800)
    result={"all_artificial_2x2_command_traces":len(cases),"exact_count_matches_event_partition":len(cases),
            "chosen_rule_replay_matches_topology_and_letters":len(cases),"contains_explicit_S":stay,
            "empty_traces":zero,"max_bounded_LCP_comparisons_in_this_small_set":max_comp}
    print(json.dumps(result,indent=2,sort_keys=True))


if __name__=="__main__":
    main()
