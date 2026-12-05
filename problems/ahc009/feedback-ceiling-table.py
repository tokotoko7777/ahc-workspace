"""Recompute feedback-relaxed upper bounds for input-verified saved outputs."""
import csv
import hashlib
from pathlib import Path
import subprocess
import sys

exe, inputs, archive = sys.argv[1:4]
with open(archive, newline='') as fp:
    saved = list(csv.DictReader(fp, delimiter='\t'))
print('case\tinput_sha256\tarchive_score\tdistance\tforget\tupper_h1\tupper_h4\tupper_h5\tgap')
for r in saved:
    case = Path(inputs, r['case']+'.txt').read_bytes()
    assert hashlib.sha256(case).hexdigest() == r['input_sha256']
    assert hashlib.sha256(r['actions'].encode()).hexdigest() == r['actions_sha256']
    x=subprocess.run([exe], input=case, capture_output=True,check=True).stdout.decode().split()
    gap=min(map(int,x[-3:]))-int(r['score'])
    assert gap >= 0, r['case']
    print('\t'.join([r['case'],r['input_sha256'],r['score'],*x,str(gap)]))
