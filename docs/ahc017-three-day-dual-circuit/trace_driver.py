import csv,json,subprocess,sys
from pathlib import Path
w=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]);core=sys.argv[3]
r=json.loads((w/'dev'/'manifest.json').read_text())
selected=[next(x for x in r if x['bucket']==j) for j in range(6)]
with out.open('w') as f:
    f.write('case,arm,N,M,D,K,days_changed,edges_changed,train_delta,extra12_delta,full_delta\n')
    for x in selected:
        for arm in 'AB':
            src=w/'dev'/'in'/(x['file']+'.txt')
            z=subprocess.run(['taskset','-c',core,w/('trace-'+arm)],input=src.read_bytes(),capture_output=True,check=True,timeout=80)
            for line in z.stderr.decode().splitlines():
                assert line.startswith('TRACE,'),line
                f.write(f'{x["file"]},{arm},'+line[6:]+'\n')
