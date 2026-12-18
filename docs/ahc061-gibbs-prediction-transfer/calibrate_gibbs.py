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
cols='source,file,arm,M,U,n,nll,brier,map,gibbs_moves,cuts,aliases,adapt_rounds,score,tape_sha,input_sha'.split(',')
w=csv.writer(sys.stdout,lineterminator='\n')
w.writerow(cols)
for h in sets:
    for f,r in sorted(meta[h].items()):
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
        for arm in (0,1,3):
            result=subprocess.run([p/'build'/f'gibbs-calib-{arm}'],input=tape,capture_output=True,check=True)
            v=result.stdout.decode().strip().split(',')
            assert len(v)==11 and v[:2]==[r['M'],r['U']] and v[10]==raw[0].decode()
            assert int(v[2])==(int(r['M'])-1)*100
            w.writerow([h,f,arm]+v+[hashlib.sha256(tape).hexdigest(),r['sha256']])
