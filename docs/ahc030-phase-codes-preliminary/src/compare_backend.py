import json,sys
from pathlib import Path
import numpy as np
one,two=map(Path,sys.argv[1:])
def read(p):return {(v['case'],v['arm']):v for v in (json.loads(q) for q in p.read_text().splitlines())}
a,b=map(read,(one,two));keys=set(a)&set(b)
assert len(keys)==30 and len(a)==30 and len(b)==72
max_p=0.;max_nll=0.;max_brier=0.;max_response=0.
cases=set()
for k in keys:
    p,q=a[k],b[k];cases.add(k[0])
    for field in ('cost','score','action_sha256','actual_replies','joint_info_ub','marginal_info_lb','conv_shape','conv_adds','ops','drills','surveys','individual_y_info','evidence'):
        assert p[field]==q[field],(k,field)
    a2=np.array(p['metrics']);b2=np.array(q['metrics'])
    d=np.abs(a2-b2).max(axis=0)
    max_nll=max(max_nll,d[0]);max_brier=max(max_brier,d[1]);max_p=max(max_p,d[2])
    assert d[0]<5e-10 and d[1]<5e-11 and d[2]<5e-11,(k,d)
print(f'{len(keys)} completed direct rows / {len(cases)} inputs also FFT-evaluated; 24x rows with identical evidence, replies, actions, score, prior MI; max delta NLL={max_nll:g}, Brier={max_brier:g}, true P={max_p:g}')
