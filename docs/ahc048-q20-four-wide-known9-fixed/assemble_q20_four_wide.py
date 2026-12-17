#!/usr/bin/env python3
"""Byte-checked Q20 512/1000 extension: CLI limits only."""
import argparse
import hashlib
from pathlib import Path

BASE="ae6e271b91541395446cfd75e1e4681b0d3b0ab200e7b7af0fc7f09d4e423937"
EDITS=(
    ("usage: q20_four_fixed --max-cups 0|64|256",
     "usage: q20_four_fixed --max-cups 0|64|256|512|1000"),
    ('need(m=="0"||m=="64"||m=="256","only frozen arm caps");',
     'need(m=="0"||m=="64"||m=="256"||m=="512"||m=="1000","only frozen arm caps");'),
    ('const int max_cups=m=="0"?0:m=="64"?64:256;',
     'const int max_cups=m=="0"?0:m=="64"?64:m=="256"?256:m=="512"?512:1000;'),
)


def sha(x):
    return hashlib.sha256(x).hexdigest()


def apply(s,edits):
    for before,after in edits:
        if s.count(before)!=1:
            raise ValueError(("only one CLI site may change",before))
        s=s.replace(before,after)
    return s


def build(data):
    if sha(data)!=BASE:
        raise ValueError("frozen 256 TU SHA")
    old=data.decode("utf-8")
    new=apply(old,EDITS)
    if apply(new,tuple((b,a) for a,b in reversed(EDITS))).encode()!=data:
        raise ValueError("nonreversible CLI-only change")
    return new.encode()


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--base",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    x=p.parse_args()
    data=build(x.base.read_bytes())
    with x.out.open("xb") as f:
        f.write(data)
    print(sha(data),x.out.name)


if __name__=="__main__":
    main()
