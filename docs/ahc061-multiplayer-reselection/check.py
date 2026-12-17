#!/usr/bin/env python3
import sys,subprocess,re,gzip,csv
from pathlib import Path
src=Path(sys.argv[1]); tapes=Path(sys.argv[2]); arm=sys.argv[3]; binary=Path(sys.argv[4]); out=Path(sys.argv[5])
with out.open('w') as fp:
    for line in csv.DictReader((tapes/'cases.csv').open()):
        if line['arm']!=arm: continue
        name=line['file']
        rows=(src/'in'/(name+'.txt')).read_bytes().splitlines()[:11+int(line['M'])]
        log=gzip.decompress((tapes/(name+'-'+arm+'-'+line['rep']+'.log.gz')).read_bytes())
        moves=re.findall(rb'^Turn (.+)$',log,re.M)
        assert len(moves)==100
        data=b'\n'.join(rows+moves)+b'\n'
        r=subprocess.run([binary.resolve()],input=data,check=True,stdout=subprocess.PIPE)
        fp.write(name+' '+r.stdout.decode());fp.flush()
