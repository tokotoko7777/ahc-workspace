#!/usr/bin/env python3
import argparse,csv
from pathlib import Path
from bench import official, fields, replay, parse_query
p=argparse.ArgumentParser()
for k in ('tools','run','binary','out'):p.add_argument(k,type=Path)
a=p.parse_args()
with a.out.open('w') as f:
    rows=[r for r in csv.DictReader((a.run/'meta.csv').open()) if int(r['Q'])>=10*int(r['N'])]
    print(len(rows),file=f)
    for r in rows:
        data=(a.run/'in'/(r['file']+'.txt')).read_bytes()
        n,d,q,w=fields(data)
        out,err,_=official(a.tools.resolve(),a.binary.resolve(),data)
        rank,_,bs, dummy,*_=map(int,err.splitlines()[0].split()[1:])
        tape=out.splitlines()
        labels=replay(data,out)
        assert bs+rank+dummy==q
        print(n,d,rank,bs,file=f)
        for line in [x for x in tape if not x.startswith(b'#')][:q-dummy]:
            _,s=parse_query(line,n,w)
            print(line.decode(),(s==b'>')-(s==b'<'),file=f)
