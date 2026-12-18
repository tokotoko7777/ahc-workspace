#!/usr/bin/env python3
import argparse,gzip,json,subprocess,sys
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here/'triangle_value'))
from official_response_tape import capture,sha
from compare_locked import mst,weights
from matching_tape import tape

def enc(y):return (' '.join(map(str,y))+'\n').encode()
def evaluate(D,c,root,trial,arm):
    ident=c['split']+'-'+c['file'];record=json.loads((D/trial/(ident+'.json')).read_bytes())['arms'][arm]
    raw=(D/root/c['split']/'in'/(c['file']+'.txt')).read_bytes()
    out=gzip.decompress((D/trial/(ident+'-'+arm+'.out.gz')).read_bytes())
    assert sha(raw)==c['sha256'] and sha(out)==record['out_sha256']
    n,m,Q,L,W=map(int,raw.splitlines()[0].split())
    sizes,truth=weights(raw);qs,g,trees=tape(sizes,out)
    replies,provenance=capture(D,raw,out,qs,len(qs))
    bases=[enc((n,m,L,W)),*(z+b'\n'for z in raw.splitlines()[1:n+2]),enc((len(qs),))]
    versions=[bases[:],bases[:]]
    before=[0,0]
    for q,official in zip(qs,replies,strict=True):
        old=mst(q,truth);lead=enc((len(q),*q))
        versions[0].append(lead);versions[1].append(lead)
        versions[0].extend(enc(e)for e in old)
        versions[1].append(official)
        for j,A in enumerate((old,[tuple(map(int,line.split()))for line in official.splitlines()])):
            if A and list(A)!=sorted(A):before[j]+=1
    for v in versions:v.extend(enc(a)for a in g)
    engine=D/'active_large_leaf_cert/fit32'
    outputs=[]
    for s in versions:
        run=subprocess.run([engine,'0','500'],input=b''.join(s),check=True,capture_output=True,timeout=35)
        e,*z=run.stdout.splitlines()
        k,arcs,elapsed=map(int,e.split());assert k==32
        outputs.append((k,arcs,b'\n'.join(z)+b'\n',elapsed))
    assert outputs[0][:3]==outputs[1][:3]
    assert before[0]==provenance['old_distance_order_differed'] and before[1]==0
    return dict(case=ident,input_sha=c['sha256'],Q=len(qs),reordered=before[0],
      bytes_ordinal_weight_and_forests_sha=sha(outputs[1][2]),arcs=outputs[1][1],
      particle_count=outputs[1][0],official_reply_sha=provenance['official_response_sha256'],
      old_fixture_sha=sha(b''.join(versions[0])),official_fixture_sha=sha(b''.join(versions[1])))

def main():
    p=argparse.ArgumentParser();p.add_argument('root',type=Path);u=p.parse_args()
    D=u.root;ref={z['sha']for z in json.loads((D/'local_mst_exclusion/COHORT12.json').read_text())}
    rs=[];stage=here/'terminal_regression';stage.mkdir(exist_ok=True)
    binary=sha((D/'active_large_leaf_cert/fit32').read_bytes())
    key=sha(Path(__file__).read_bytes()+binary.encode())
    for root,trial,arm in [('repeat2_inputs','trial_joint_repeat2','strong'),('factor_inputs','trial_factor','strong'),('dev','trial1','base')]:
        for c in json.loads((D/root/'original.json').read_bytes()):
            h=c['sha256']
            if h not in ref:continue
            ref.remove(h)
            q=stage/(h+'.json')
            j=json.loads(q.read_bytes())if q.is_file()else{}
            if j.get('key')!=key:
                j=evaluate(D,c,root,trial,arm);j['key']=key
                t=q.with_suffix('.tmp');t.write_text(json.dumps(j)+'\n');t.replace(q)
            rs.append(j);print(j['case'],j['Q'],j['reordered'],j['arcs'],flush=True)
    assert len(rs)==12 and not ref
    data=dict(cases=rs,full_confirmed=len(rs),actual_queries=sum(z['Q']for z in rs),
      reply_order_differs=sum(z['reordered']for z in rs),observed_arc_total=sum(z['arcs']for z in rs),
      terminal_output_forests_and_32_coordinate_panels_byte_equal=True)
    (here/'TERMINAL_CANONICAL_ORDER.json').write_text(json.dumps(data,indent=2)+'\n')
    print({k:v for k,v in data.items()if k!='cases'})
if __name__=='__main__':main()
