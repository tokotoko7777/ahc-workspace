#!/usr/bin/env python3
"""Verify saved AHC023 outputs against original inputs and historical raw scores."""
from pathlib import Path
import argparse,csv,hashlib,io,json,subprocess,tempfile
from replay import replay

HERE=Path(__file__).resolve().parent
P=json.loads((HERE/'PINS.json').read_text())
def sha(b):return hashlib.sha256(b).hexdigest()

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--seeds',type=Path,required=True)
    parser.add_argument('--inputs',type=Path,required=True)
    parser.add_argument('--cases',type=Path,required=True)
    parser.add_argument('--score-csv',type=Path,required=True)
    parser.add_argument('--vis',type=Path,required=True)
    a=parser.parse_args();optimizer=a.vis.resolve()
    seedbytes=a.seeds.read_bytes();assert sha(seedbytes)==P['official_seed_file'][1]
    seeds=list(map(int,seedbytes.split()));assert len(seeds)==len(set(seeds))==2000
    raw=[]
    for k in range(2000):
        p=a.inputs/f'{k:04d}.txt';raw.append(sha(p.read_bytes()))
    assert sha(('\n'.join(raw)+'\n').encode())==P['ordered_raw_sha256_lines']
    vals=[]
    with tempfile.TemporaryDirectory(prefix='ahc023-native-rescore-') as work:
        for k in range(2000):
            p=(a.inputs/f'{k:04d}.txt').resolve();q=(a.cases/f'{k:04d}'/'out.txt').resolve()
            s,area,_,_=replay(p.read_bytes(),q.read_bytes());assert s==25*area
            vis=subprocess.run([optimizer,p,q],cwd=work,capture_output=True,check=True,timeout=12)
            assert vis.stdout==f'Score = {s}\n'.encode() and not vis.stderr,k
            vals.append(s)
    data=a.score_csv.read_bytes();assert sha(data)==P['official_score_csv'][1]
    rows=csv.reader(io.StringIO(data.decode(),newline=''));assert next(rows)[0]=='raw'
    users={}
    for r in rows:
        assert len(r)==2001 and r[0] not in users
        users[r[0]]=sum(max(0,int(v)) for v in r[1:])
    assert len(users)==P['historical_table_rows']
    total=sum(vals);winner=max(users,key=users.get)
    print(json.dumps(dict(cases=len(vals),legal_native_independent=len(vals),score=total,
        historic_score_place_equivalent=1+sum(v>total for v in users.values()),other_tied_rows=sum(v==total for v in users.values()),
        historical_winner=winner,first_score=users[winner],first_gap=users[winner]-total,submitted=False),indent=2))

if __name__=='__main__':main()
