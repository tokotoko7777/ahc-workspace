#!/usr/bin/env python3
"""Compare detailed position/direction tapes, not just their digest."""
from pathlib import Path
from sys import argv
from bench import replay
root=Path(argv[1])
for split,base,others in (
    ("dev","prior",("strict","closure")),
    ("dev2","prior",("lookahead",)),
    ("primary","fast",("closure","lookahead")),
    ("bare","fast",("fixed",)),
):
    d=root/split
    for label in others:
        count=0;steps=0
        for case in sorted((d/"inputs").glob("*.txt")):
            source=case.read_bytes()
            base_seq=replay(source,(d/f"{case.stem}.{base}.out").read_bytes(),True)
            cand_seq=replay(source,(d/f"{case.stem}.{label}.out").read_bytes(),True)
            assert base_seq==cand_seq,(split,case.stem,label)
            count+=1;steps+=len(base_seq)
        print(split,base,label,count,"exact paths,",steps,"chronological position/direction pairs")
