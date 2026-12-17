#!/usr/bin/env python3
"""Assemble a separate real-input fixed diagnostic from a pinned artificial TU."""
import argparse
import hashlib
from pathlib import Path

SOURCE="edf6ae13a1bba88b1984ea67d7e4882e941974c18370bf639c903416f4cc14ae"
ENTRY="5a4c4a65fce459c744c9e24a6b93d4b093f2540fc1bb8bdb745ecab9158117cc"
GENERATED="29cb6c010a9ae8d8aca7a0b8ae51705efb8565e128571e34990979c3819c0e97"
PATCHES=[["    std::array<U64,3> ticks={};","    std::array<U64,3> ticks={};\n    struct CapEvidence {\n        int opcode=-1,wall=-1,cell=-1,ops=-1;\n        int served=0,poured=0,left=0,split=0,release=0,reset=0,pad=0;\n        int reserved_wraps=0,reserved_visits=0;\n    } cap;"],["    void append(Action a) {\n        count.work(Draw);\n        if(int(ops.size())>=T)throw Unavailable{\"operation_cap\"};\n        ops.push_back(a);\n    }","    void append(Action a,int wall=-1) {\n        count.work(Draw);\n        if(int(ops.size())>=T){\n            count.cap={a.op,wall,a.a,int(ops.size()),int(trace.size()),V,\n                       m.left,m.split,m.release,m.reset,m.pad,m.w,m.visits};\n            throw Unavailable{\"operation_cap\"};\n        }\n        ops.push_back(a);\n    }"],["        append({4,e.u,e.v});open.set(edge_index(e),to);","        append({4,e.u,e.v},int(why));open.set(edge_index(e),to);"]]


def sha(b): return hashlib.sha256(b).hexdigest()


def pin(path,d):
    b=path.read_bytes()
    if sha(b)!=d:
        raise SystemExit(f"source SHA mismatch: {path.name}")
    return b.decode("ascii")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--base",type=Path,required=True)
    p.add_argument("--entry",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    base=pin(args.base,SOURCE)
    entry=pin(args.entry,ENTRY)
    for before,after in PATCHES:
        if base.count(before)!=1:
            raise SystemExit("cap-evidence instrumentation boundary changed")
        base=base.replace(before,after)
    mark="int main() try {"
    if base.count(mark)!=1:
        raise SystemExit("artificial main boundary changed")
    data=(base.partition(mark)[0]+entry).encode("ascii")
    if sha(data)!=GENERATED:
        raise SystemExit("standalone TU SHA changed")
    with args.output.open("xb") as f:f.write(data)
    print(GENERATED,args.output.name)


if __name__=="__main__":
    main()
