#!/usr/bin/env python3
"""Join exact replay records for diagnostics. A hindsight maximum is NOT a solver."""
from pathlib import Path
import argparse,csv,hashlib,re

def load(path):
    out={}
    with path.open(newline="") as f:
        for row in csv.DictReader(f,delimiter="\t"):
            tag=row['case']; a=row['actions']
            if tag in out or re.fullmatch(r'[UDLR]{1,200}',a) is None:
                raise ValueError(f'{path}: invalid or duplicate {tag}')
            if hashlib.sha256(a.encode('ascii')).hexdigest()!=row['actions_sha256']:
                raise ValueError(f'{path}: corrupt output {tag}')
            out[tag]=(row['input_sha256'],int(row['score']))
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive',type=Path,nargs='+',help='first archive is the reference')
    p.add_argument('--n',type=int,default=100)
    args=p.parse_args()
    all=[load(x) for x in args.archive]
    if any(len(r)!=args.n or set(r)!=set(all[0]) for r in all):
        raise ValueError('archives do not contain the same complete case set')
    print('case\tinput_sha256\treference\thindsight\tdelta\tfirst_winning_archive')
    for k in sorted(all[0]):
        h,base=all[0][k]
        if any(r[k][0]!=h for r in all):
            raise ValueError('input hash mismatch at '+k)
        j=max(range(len(all)),key=lambda j:all[j][k][1])
        score=all[j][k][1]
        print(k,h,base,score,score-base,args.archive[j].name,sep='\t')

if __name__=='__main__':main()
