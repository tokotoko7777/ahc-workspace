"""After-only decomposition on an unused evaluation set; true positions stay in the judge."""
import argparse,csv,hashlib,math,re,subprocess
from pathlib import Path
from independent import score

def fixed_floor(case,output):
    n,m,q,l,w,*raw=map(int,case.split())
    sizes=raw[:m]
    pos=list(zip(raw[m+4*n::2],raw[m+4*n+1::2],strict=True))
    txt=output.splitlines()
    at=txt.index(b'!')+1
    floor=0
    for k in sizes:
        ids=list(map(int,txt[at].split()));assert len(ids)==k
        at+=k
        if k<2:continue
        xs=[pos[v][0] for v in ids];ys=[pos[v][1] for v in ids]
        key=[10**9]*k;key[0]=0;left=set(range(k))
        while left:
            i=min(left,key=key.__getitem__)
            left.remove(i);floor+=key[i]
            x,y=xs[i],ys[i]
            for j in left:
                d=math.isqrt((xs[j]-x)**2+(ys[j]-y)**2)
                if d<key[j]:key[j]=d
    return floor

def main():
    ap=argparse.ArgumentParser()
    for f in ('tester','base','candidate','input','meta','out'):
        ap.add_argument(f,type=lambda x:Path(x).resolve())
    ap.add_argument('--shard',type=int,default=0)
    a=ap.parse_args()
    with a.out.open('w',newline='') as out:
        wr=csv.writer(out,lineterminator='\n')
        wr.writerow(['file','seed','m','l','w','arm','input_sha','groups_sha','actual','fixed_floor','wiring_gap'])
        rows=list(csv.DictReader(a.meta.open()))
        for i in range(a.shard,len(rows),2):
            r=rows[i]
            case=(a.input/(r['file']+'.txt')).read_bytes()
            for name,solver in [('base',a.base),('candidate',a.candidate)][::(-1 if i%2 else 1)]:
                completed=subprocess.run([a.tester,solver],input=case,capture_output=True,timeout=2.45,check=True)
                detail=score(case,completed.stdout)
                assert re.findall(rb'^Score = (\d+)$',completed.stderr,re.M)==[str(detail['score']).encode()]
                floor=fixed_floor(case,completed.stdout);gap=detail['score']-floor
                assert gap>=0
                wr.writerow([r['file'],r['seed'],r['M'],r['L'],r['W'],name,hashlib.sha256(case).hexdigest(),detail['group_hash'],detail['score'],floor,gap])
                out.flush()

if __name__=='__main__':main()
