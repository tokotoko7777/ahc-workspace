#!/usr/bin/env python3
"""Assemble Q20 artificial topology-only comparison from the frozen proof lab."""
import argparse
from hashlib import sha256
from pathlib import Path

BASE = "899980c6dc296db29e7ba63e2932abf9fd0bf97321aeeca2ce0d09aba20a4ad2"
MAIN = b"\nint main(int argc,char** argv) try {\n"


def assemble(old, core, qa):
    assert sha256(old).hexdigest() == BASE, "different base proof lab"
    assert old.count(MAIN) == 1, "unexpected base entry"
    start = old.split(MAIN,1)[0]
    assert start.endswith(b"} // namespace q20mass_lab\n")
    # Retain all math, generic graph, and old-buffer logic of the lab exactly.
    return start + b"\n" + core + b"\n" + qa


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--base",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    here=Path(__file__).resolve().parent
    b=assemble(a.base.read_bytes(),(here/"q20_u_mask_topology.inc").read_bytes(),
               (here/"q20_u_mask_qa.inc").read_bytes())
    with a.out.open("xb") as out:
        out.write(b)
    print(sha256(b).hexdigest(),a.out)


if __name__=="__main__":
    main()
