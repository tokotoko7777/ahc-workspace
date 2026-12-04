#!/usr/bin/env python3
"""Re-score a frozen output archive without re-running the timed solver."""
import argparse,csv,hashlib,re,subprocess,tempfile
from pathlib import Path
from benchmark import score
def digest(value):
    return hashlib.sha256(value).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive',type=Path)
    p.add_argument('inputs',type=Path)
    p.add_argument('vis',type=Path)
    a=p.parse_args()
    vis=a.vis.resolve()
    with a.archive.open() as f:
        rows=list(csv.DictReader(f,delimiter='\t'))
    if len(rows)!=len({r['case'] for r in rows}) or {r['case'] for r in rows}!={p.stem for p in a.inputs.glob('*.txt')}:
        raise ValueError('incomplete archive or duplicate case')
    total=0
    with tempfile.TemporaryDirectory(prefix='ahc009-replay-') as tmp:
        out=Path(tmp)/'out.txt'
        for row in rows:
            case=(a.inputs/(row['case']+'.txt')).resolve()
            actions=row['actions']
            assert digest(case.read_bytes())==row['input_sha256']
            assert digest(actions.encode('ascii'))==row['actions_sha256']
            s=score(case,actions)
            out.write_text(actions+'\n')
            raw=subprocess.run([vis,case,out],cwd=tmp,text=True,capture_output=True,check=True,timeout=10).stdout
            official=re.fullmatch(r'Score = (\d+)\s*',raw)
            if not (official and int(official[1])==s==int(row['score'])):
                raise ValueError(f"score mismatch: {case} {s} {raw!r}")
            total+=s
    print(f'{a.archive.name}: {len(rows)} cases, {total:,} points, exact official and independent match')
if __name__=='__main__':
    main()
