#!/usr/bin/env python3
"""Assemble Q20 support-4 fixed real-format study; source and all inputs byte-pinned."""
import argparse
import hashlib
from pathlib import Path

BASE="29cb6c010a9ae8d8aca7a0b8ae51705efb8565e128571e34990979c3819c0e97"
FOUR="897a51f8df8f011d512abf129ad892f7e2d07106fbeec40f13301039eb8b2c46"


def sha(b):
    return hashlib.sha256(b).hexdigest()


def pin(path,want):
    b=path.read_bytes()
    if sha(b)!=want:
        raise ValueError(("input source SHA",path,sha(b),want))
    return b.decode("utf-8")


def change(s,old,new,n=1):
    if s.count(old)!=n:
        raise ValueError(("nonunique source fragment",old,s.count(old),n))
    return s.replace(old,new)


def build(base,fragment,entry):
    if sha(base.encode("utf-8"))!=BASE or sha(fragment.encode("utf-8"))!=FOUR:
        raise ValueError("wrong source pins")
    marker="// Fixed-study entry: exact rendering on a single official-format input."
    pool,sep,adhoc=base.partition(marker)
    if not sep:
        raise ValueError("missing real entry delimiter")
    pre,sep,_=adhoc.partition("int entry(int argc,char** argv){")
    if not sep:
        raise ValueError("missing previous real entry")
    keep=pre+"} // namespace q20fixed\n\n"
    keep4=fragment.split("void write4pick(const Pick& z){")
    if len(keep4)!=2:
        raise ValueError("missing artificial output delimiter")
    for e in [
        ("// AHC048 Q20 pool: a separate artificial TU, no real-input or clock entry.",
         "// Separate real-format Q20 selective-four fixed-work research. Not for submission."),
        ("std::array<int,3> k={-1,-1,-1}, w={-1,-1,-1};",
         "std::array<int,4> k={-1,-1,-1,-1}, w={-1,-1,-1,-1};"),
        ("return {n,k,w};","return {n,{k[0],k[1],k[2],-1},{w[0],w[1],w[2],-1}};"),
        ("need(1<=r.n&&r.n<=3,","need(1<=r.n&&r.n<=4,"),
        ("int mixed=0,direct=0,w=0,retired=0,first=0,reload=0,peak=0,max_wrap=0;",
         "int mixed=0,direct=0,w=0,retired=0,first=0,reload=0,peak=0,max_wrap=0,four=0,support=0;"),
        ("            ++m.mixed;\n            int nwrap=0;",
         "            ++m.mixed;m.four+=(r.n==4);m.support+=r.n;\n            int nwrap=0;"),
        ("need(peak<=K+3&&peak<=S","need(peak<=K+r.n&&peak<=S"),
        ("std::array<Attach,12>","std::array<Attach,16>",2),
        ("            cup.attach=int(ops.size());",
         "            need(n<=14,\"proved pending-attachment bound\");\n            cup.attach=int(ops.size());"),
        ("bits<=K&&m.half_made+m.half_used<=2*m.mixed+2*m.w",
         "bits<=K&&m.half_made+m.half_used<=2*m.mixed+2*m.four+2*m.w"),
        ("need(m.visits<=3*m.mixed+m.w&&m.left<=2*m.visits-m.retired",
         "need(m.support<=3*m.mixed+m.four&&m.visits==m.support+m.w&&m.left<=2*m.visits-m.retired"),
        ("const int bound=2*H+15*m.mixed+3*K+7*m.w;",
         "const int bound=2*H+15*m.mixed+8*m.four+3*K+7*m.w;"),
        ("} // namespace q20pool",keep4[0]+"\n} // namespace q20pool")
    ]:
        pool=change(pool,*e)
    return pool+keep+entry


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--base",type=Path,required=True)
    p.add_argument("--fragment",type=Path,required=True)
    p.add_argument("--entry",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    raw=build(pin(a.base,BASE),pin(a.fragment,FOUR),a.entry.read_text(encoding="utf-8")).encode()
    with a.output.open("xb") as f:
        f.write(raw)
    print(sha(raw),a.output.name)


if __name__=="__main__":
    main()
