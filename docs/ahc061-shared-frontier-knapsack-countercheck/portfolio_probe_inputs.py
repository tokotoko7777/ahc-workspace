from pathlib import Path
import csv,gzip,hashlib,re,tarfile,sys,subprocess
p=Path('.')
sets=['pilot','guard']
meta={}
for h in sets:
    m=Path('historical')/h/'meta.csv'
    meta[h]={r['file']:r for r in csv.DictReader(m.open())}
pilot={}
for group in Path('runs').glob('pilot-*/cases.csv'):
    for r in csv.DictReader(group.open()):
        if r['arm']=='strong':
            pilot[r['file']]=(r,group.parent/(r['file']+'-strong-0.log.gz'))
guard={}
with tarfile.open('archives/ahc061-rival-guard-20261217.tar.gz') as tar:
    for k in tar.getmembers():
        if k.isfile() and re.fullmatch(r'replays/batch-\d{1,2}/\d{4}-strong-0.log.gz',k.name):
            i=k.name.rsplit('/',1)[1][:4];assert i not in guard
            guard[i]=tar.extractfile(k).read()
assert len(pilot)==36 and len(guard)==30
cols='source,file,M,U,t,mode,bank,world,old,extra,tree,rank,safe,plan_value,old_plan_value,spent,paid,shared,opportunities,overlap,old_near,old_far,old_follow,old_abort,extra_near,extra_far,extra_follow,extra_abort,first_near,first_far,first_follow,first_abort,plan_near,plan_far,plan_follow,plan_abort,tape_sha,input_sha,runner_sha'.split(',')
w=csv.writer(sys.stdout,lineterminator='\n')
w.writerow(cols)

for h in sets:
    for at,(f,r) in enumerate(sorted(meta[h].items())[4:12]):
        if sys.argv[1:] and (sys.argv[1]!=h or int(sys.argv[2])!=at):
            continue
        input_body=(p/'historical'/h/'in'/(f+'.txt')).read_bytes()
        if h=='pilot':a=pilot[f][1].read_bytes()
        else:a=guard[f]
        log=gzip.decompress(a)
        moves=re.findall(rb'^Turn ([0-9 ]+)$',log,re.M)
        raw=re.findall(rb'^Raw score = (\d+)$',log,re.M)
        assert len(raw)==1 and len(moves)==100 and all(len(x.split())==int(r['M']) for x in moves)
        assert r['sha256']==hashlib.sha256(input_body).hexdigest()
        # Contest player's initial information: excludes all real opponent coefficients and RNG.
        public=input_body.splitlines()[:11+int(r['M'])]
        tape=b'\n'.join(public+moves)+b'\n'
        result=subprocess.run([p/'build'/'portfolio-probe'],input=tape,capture_output=True,check=True)
        assert re.findall(rb'^Raw score = (\d+)$',result.stderr,re.M)==raw
        codehash=hashlib.sha256((p/'build'/'portfolio-probe').read_bytes()).hexdigest()
        for line in result.stdout.decode().splitlines():
            v=line.split(',')
            assert len(v)==32
            w.writerow([h,f,r['M'],r['U']]+v+[hashlib.sha256(tape).hexdigest(),r['sha256'],codehash])
