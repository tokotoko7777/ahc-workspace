"""Capture static historical query replies through the real official local
tester, preserve its exact canonical endpoint order, assert independent
integer Kruskal agrees. No hidden data enters the solver client."""
from pathlib import Path
import gzip
import hashlib
import json
import re
import subprocess
import sys
from compare_locked import mst,weights
def sha(z):return hashlib.sha256(z).hexdigest()

def client(payload):
    # System test case supplies exactly 2+N public lines. The trusted local
    # CLI performs distance-aware replies; this child sees only those replies.
    i=sys.stdin.buffer
    first=i.readline();N=int(first.split()[0])
    for _ in range(N+1):assert i.readline()
    p=json.loads(Path(payload).read_bytes())
    for j,Q in enumerate(p['questions']):
        print('? '+str(len(Q))+' '+' '.join(map(str,Q)),flush=True)
        lines=[i.readline()for _ in range(len(Q)-1)]
        assert all(l.endswith(b'\n')for l in lines)
        sys.stderr.buffer.write(b'ORDER '+str(j).encode()+b' '+b''.join(lines).hex().encode()+b'\n')
    # The old valid group forest is still valid with this query prefix.
    sys.stdout.buffer.write(bytes.fromhex(p['final']));sys.stdout.buffer.flush()

def capture(D,raw,old_out,qq,prefix):
    root=Path(__file__).resolve().parent/'official_prefixes';root.mkdir(exist_ok=True)
    h=hashlib.sha256(raw+old_out+str(prefix).encode()).hexdigest()
    req=root/(h+'.plan.json');result=root/(h+'.json')
    tester=D/'materials/tools/target/release/tester'
    tests=sha(tester.read_bytes())
    key=sha(Path(__file__).read_bytes()+tests.encode())
    if result.is_file():
        o=json.loads(result.read_bytes())
        if o.get('key')==key:
            return [bytes.fromhex(x)for x in o['hex']],o
    end=b'!\n'+old_out.split(b'!\n',1)[1]
    req.write_text(json.dumps(dict(questions=qq[:prefix],final=end.hex()))+'\n')
    r=subprocess.run([tester,sys.executable,Path(__file__).resolve(),req],input=raw,
        stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=18)
    order=[]
    for z in r.stderr.splitlines():
        if z.startswith(b'ORDER '):
            a,i,b=z.split()
            assert int(i)==len(order)
            order.append(bytes.fromhex(b.decode()))
    assert len(order)==prefix
    assert r.stdout.split(b'!\n',1)[1]==end[2:]
    sz,dist=weights(raw)
    prefix_q=[line for line in r.stdout.splitlines()if line.startswith(b'? ')]
    assert len(prefix_q)==prefix
    old_noncanonical=0
    for q,b,line in zip(qq,order,prefix_q):
        assert tuple(map(int,line.split()[2:]))==tuple(q)
        older=mst(q,dist)
        candidate=''.join(f'{a} {v}\n'for a,v in sorted(older)).encode()
        assert candidate==b, (q,candidate,b)
        old_noncanonical+=''.join(f'{a} {v}\n'for a,v in older).encode()!=b
    a=re.search(rb'^Score = (\d+)$',r.stderr,re.M);assert a
    value=int(a[1])
    row=dict(key=key,official_tester_sha256=tests,input_sha256=sha(raw),
        original_output_sha256=sha(old_out),queries=prefix,
        official_response_sha256=sha(b''.join(order)),
        old_distance_order_differed=old_noncanonical,official_tree_score=value,
        hex=[b.hex()for b in order])
    temp=result.with_suffix('.tmp');temp.write_text(json.dumps(row)+'\n');temp.replace(result)
    return order,row

if __name__=='__main__':
    assert len(sys.argv)==2
    client(sys.argv[1])
