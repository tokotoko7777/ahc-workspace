"""Regenerate synthetic answers without invoking a real judge or native solver."""
import base64,csv,hashlib,json,zlib
from pathlib import Path
import numpy as np
with Path('case-replay.csv').open() as f:
    tab={r['case']:r for r in csv.DictReader(f) if r['family']=='large'}
all_q=0
for p in sorted(Path('.').glob('record-*.json')):
    m=json.loads(p.read_text()); name=m['case'];t=tab.pop(name)
    n,d,s,q=m['N'],m['d'],m['S'],m['actual_q']
    assert m['public_sha']==t['public_sha'] and m['layout_sha']==t['temp_grid_sha']
    data=np.frombuffer(zlib.decompress(base64.b64decode(m['record'],validate=True)),dtype='<u2').astype(np.int64)
    assert m['record_format'].startswith('v2:') and len(data)==n*d+q
    T=data[:n*d].reshape(n,d)
    assert T.min()>=0 and T.max()<=1000
    ii,bb=divmod(data[n*d:],d)
    assert ((ii>=0)&(ii<n)).all() and q<=10000
    seed=int.from_bytes(hashlib.sha256(('ahc022-mid-replay-20261217/v1/large/'+name).encode()).digest()[:8],'big')
    assert int(m['seed'])==seed
    rng=np.random.default_rng(seed)
    truth=rng.permutation(n)
    noise=np.rint(rng.normal(0,s,10000))[:q]
    zz=np.clip(T[truth[ii],bb]+noise,0,1000).astype(np.int64)
    trace=np.stack((ii,bb,zz),1)
    h=hashlib.sha256(json.dumps(trace.tolist(),separators=(',',':')).encode()).hexdigest()
    assert h==m['fifo_sha']==t['question_answer_sha']
    assert m['native_prediction']==truth.tolist()
    all_q+=q
assert not tab and all_q==82061
print(f'12 synthetic tapes, {all_q} regenerated answers and all FIFO hashes exact')
