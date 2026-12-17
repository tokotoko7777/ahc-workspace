import subprocess,pathlib,gzip,re,csv,sys
from collections import defaultdict
src,tapes,binary,out=map(pathlib.Path,sys.argv[1:])
cases=defaultdict(dict)
for row in csv.DictReader((tapes/'cases.csv').open()):
    cases[row['file']][row['arm']]=row
def transcript(name,arm):
    z=gzip.decompress((tapes/(name+'-'+arm+'-0.log.gz')).read_bytes())
    return [list(map(int,line.split())) for line in re.findall(rb'^Turn (.+)$',z,re.M)]
with out.open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow('file arm M U t old new phase linear reselect realized common_mean crn_var unpaired_var oldlead newlead old_final new_final'.split())
    for k in sorted(cases):
        row=cases[k]
        m=int(row['old44']['M'])
        public=(src/'in'/(k+'.txt')).read_bytes().splitlines()[:11+m]
        ref=transcript(k,'old44')
        for mode,arm in enumerate(('root','eps','both'),1):
            alt=transcript(k,arm)
            t=next(i for i,(a,b) in enumerate(zip(ref,alt)) if a!=b)
            assert ref[t][1:]==alt[t][1:]
            payload=public+[f'{t} {alt[t][0]} {mode}'.encode()]+[' '.join(map(str,v)).encode() for v in ref[:t+1]]
            r=subprocess.run([binary.resolve()],input=b'\n'.join(payload)+b'\n',capture_output=True)
            if r.returncode:raise RuntimeError(k,arm,r.stderr)
            w.writerow([k,arm,*r.stdout.decode().split(),row['old44']['score'],row[arm]['score']])
            f.flush()
