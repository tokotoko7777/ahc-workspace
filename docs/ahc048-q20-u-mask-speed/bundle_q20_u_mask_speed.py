#!/usr/bin/env python3
"""Freeze a single-TU topology microbenchmark. Does not compile or run it."""
import argparse
from hashlib import sha256
from pathlib import Path

TOPO = "ec8ac755f8806ff3cf62ca791b684183ac07d1ad3d8229043fcfdb264eb1cc33"
WIDE = "085faa5f13f8b36f4fccd93143eeeaab2c23da879883cb670e5082a65e604901"
MAIN = b"\nint main(int argc,char** argv) try {\n"
BEGIN = b"namespace q20pool {\n"
END = b"} // namespace q20pool\n"


def assemble(topo, wide, core, driver):
    assert sha256(topo).hexdigest() == TOPO
    assert sha256(wide).hexdigest() == WIDE
    assert topo.count(MAIN) == wide.count(BEGIN) == wide.count(END) == 1
    old = topo.split(MAIN,1)[0]
    assert old.endswith(b"} // namespace q20mask_lab\n")
    q20 = wide[wide.index(BEGIN):wide.index(END)+len(END)]
    # Both old and experimental proof primitives remain unmodified. Old
    # pool/render is only used to create the second fixture before timing.
    return old+b"\n"+q20+b"\n"+core+b"\n"+driver


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--topology",required=True,type=Path)
    p.add_argument("--renderer-wide",required=True,type=Path)
    p.add_argument("--out",required=True,type=Path)
    a=p.parse_args()
    root=Path(__file__).resolve().parent
    f=assemble(a.topology.read_bytes(),a.renderer_wide.read_bytes(),
               (root/"q20_u_mask_speed_core.inc").read_bytes(),
               (root/"q20_u_mask_speed_driver.inc").read_bytes())
    assert f.count(b"int main(")==1
    with a.out.open("xb") as g:g.write(f)
    print(sha256(f).hexdigest(),a.out)


if __name__=="__main__":
    main()
