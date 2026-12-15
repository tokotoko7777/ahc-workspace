"""Post-freeze offline diagnosis. The solver still only receives the public fields."""
import csv,hashlib,math,re,subprocess,sys
from pathlib import Path
from independent import score
tester,solver,inputs,meta,prior,out=(Path(x).resolve() for x in sys.argv[1:7])
shard=int(sys.argv[7])
table=list(csv.DictReader(meta.open()))
known={r['file']:r for f in prior.glob('cases-*.csv') for r in csv.DictReader(f.open())}
if len(known)!=3000 or len(table)!=3000:raise ValueError('not historical original inputs')
chosen=[]
for lo,hi in ((1,20),(21,100),(101,800)):
    rows=sorted((r for r in table if lo<=int(r['M'])<=hi),
                key=lambda r:hashlib.sha256(('independent-fixed-membership-floor/'+r['seed']).encode()).digest())
    chosen+=rows[:8]
with out.open('w',newline='') as dst:
    w=csv.writer(dst,lineterminator='\n')
    w.writerow(['file','seed','m','l','w','solver_abs','floor_given_groups','nikaj_abs','archive_best','input_sha','group_hash'])
    for r in chosen[shard::2]:
        file=r['file'];data=(inputs/(file+'.txt')).read_bytes()
        n,m,q,l,width,*raw=map(int,data.split())
        sizes=raw[:m];xy=list(zip(raw[m+4*n::2],raw[m+4*n+1::2],strict=True))
        replay=subprocess.run([tester,solver],input=data,capture_output=True,check=True,timeout=2.5)
        det=score(data,replay.stdout)
        assert re.findall(rb'^Score = (\d+)$',replay.stderr,re.M)==[str(det['score']).encode()]
        ans=replay.stdout.splitlines();j=ans.index(b'!')+1
        bound=0
        def mst(v):
            if len(v)<2:return 0
            k=[10**9]*len(v);k[0]=0;remaining=set(range(len(v)));total=0
            while remaining:
                a=min(remaining,key=lambda t:k[t]);remaining.remove(a);total+=k[a]
                for b in remaining:
                    c=math.isqrt((xy[v[a]][0]-xy[v[b]][0])**2+(xy[v[a]][1]-xy[v[b]][1])**2)
                    if c<k[b]:k[b]=c
            return total
        for v in sizes:
            part=list(map(int,ans[j].split()));assert len(part)==v
            bound+=mst(part);j+=v
        assert det['score']>=bound
        expected=known[file];h=hashlib.sha256(data).hexdigest()
        assert h==expected['input_sha'] and expected['seed']==r['seed']
        w.writerow([file,r['seed'],m,l,width,det['score'],bound,expected['nikaj_raw'],expected['archive_best'],h,det['group_hash']])
        dst.flush()
