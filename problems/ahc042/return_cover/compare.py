#!/usr/bin/env python3
import collections,csv,itertools,pathlib,statistics,sys
root=pathlib.Path(sys.argv[1])
for group in ('dev','dev2','holdout','bare'):
    path=root/group/'results.csv'
    if not path.exists():path=root/(group+'.csv')
    if not path.exists():continue
    print(group)
    arms=collections.defaultdict(dict)
    for r in csv.DictReader(path.open()):
        assert int(r['turns'])+int(r['score'])==3200 and int(r['lost'])==int(r['left'])==0
        arms[r['arm']][r['seed']]=r
    for a,d in arms.items():
        rows=d.values()
        agg=lambda k:sum(int(r[k] or '0') for r in rows)
        print(a,len(rows),agg('turns'),agg('score'),f"max {max(float(r['wall_s']) for r in rows):.6f}s",
              'finished',agg('complete'),'visited',agg('checks'),
              'cover memo states',agg('cover_states'),'tail improvements',agg('cover_improved'),
              'offers',agg('offers'),'cached',agg('cached'))
    for control,test in [('dev_extended','dev_full'),('dev_extended','dev_last'),('dev_extended','dev_parallel'),
                         ('extended','full'),('extended','parallel'),('full','parallel'),
                         ('bare_extended','bare_parallel')]:
        if control not in arms or test not in arms:continue
        x=arms[control];y=arms[test]
        z=[(k,int(x[k]['turns']),int(y[k]['turns'])) for k in x]
        for k in x:
            assert x[k]['input_hash']==y[k]['input_hash']
            if x[k]['common'] and y[k]['common']:assert x[k]['common']==y[k]['common']
        a=sum(m for k,m,n in z);b=sum(n for k,m,n in z)
        w=sum(n<m for k,m,n in z);t=sum(m==n for k,m,n in z)
        print(f'{control} -> {test} {a}->{b} ({b-a:+}, {(b/a-1)*100:+.4f}%), {w}/{t}/{len(z)-w-t}, largest loss',
              max((n-m,k,m,n) for k,m,n in z))
    snapshot=root/group/'snapshots.csv'
    if not snapshot.exists():snapshot=root/f'{group}-snapshots.csv'
    if snapshot.exists():
        zz=list(csv.DictReader(snapshot.open()))
        if not zz:continue
        print('real snapshots',len(zz))
        types=['greedy','full','last']+(['parallel'] if 'parallel' in zz[0] else [])
        baseline=arms['dev_extended']
        for t in types:
            xs=[int(r['spent'])+int(r[t])-int(baseline[r['seed']]['turns']) for r in zz]
            gains=[int(r[t])-int(r['greedy']) for r in zz]
            print(t,'tail sum',sum(int(r[t]) for r in zz),'vs greedy',sum(gains),sum(x<0 for x in gains),
                'against finished extension: worst/best',max(xs),min(xs),'strict/tie',
                sum(x<0 for x in xs),sum(x==0 for x in xs),'mean gap',statistics.mean(xs))
        cells=collections.defaultdict(list)
        for z in zz:cells[(z['seed'],z['remain'])].append(z)
        def flips(key):
            count=0;tie=0
            for q in cells.values():
                for a,b in itertools.combinations(q,2):
                    g=int(a['spent'])+int(a['greedy'])-int(b['spent'])-int(b['greedy'])
                    e=int(a['spent'])+int(a[key])-int(b['spent'])-int(b[key])
                    count+=g*e<0;tie+=g==0 and e!=0
            return count,tie
        print('strict late pair ranking inversions and old ties broken',[(t,flips(t)) for t in types[1:]])
