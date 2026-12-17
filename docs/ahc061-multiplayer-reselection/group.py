import csv,sys,statistics,math
from collections import defaultdict
data=defaultdict(dict)
for fn in sys.argv[1:]:
    for r in csv.DictReader(open(fn)):
        data[r['arm']][r['seed'],r['rep']]=r
reference=next(iter(data))
print('arm total W T L geomean median maxwall shortfall')
for name,arm in data.items():
    cases=sorted(arm.keys() & data[reference].keys())
    for group,l,h in [('all',2,8),('two',2,2),('small',3,4),('large',5,8),('mp',3,8)]:
        part=[z for z in cases if l<=int(arm[z]['M'])<=h]
        if not part: continue
        a=[int(arm[z]['score']) for z in part];b=[int(data[reference][z]['score']) for z in part]
        w=sum(x>y for x,y in zip(a,b));t=sum(x==y for x,y in zip(a,b))
        ratio=[x/y for x,y in zip(a,b)]
        print(name,group,sum(a),w,t,len(part)-w-t,f'{statistics.geometric_mean(ratio):.4f}',f'{statistics.median(ratio):.4f}',max(float(arm[z]['wall']) for z in part),sum(int(arm[z]['telemetry'].split()[3]) for z in part if arm[z]['telemetry']))
