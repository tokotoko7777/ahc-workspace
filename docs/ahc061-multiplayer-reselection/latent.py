"""Compare actual t+1 requests with a static hazard predicted at t."""
from pathlib import Path
import csv,gzip,re,json,sys,subprocess,statistics
from collections import defaultdict
binary,base=map(Path,sys.argv[1:])
def load(split):
    arms=('old44','eps') if split=='pilot' else ('strong','eps')
    for f in sorted((base/'runs').glob(split+'*/cases.csv')):
        for r in csv.DictReader(f.open()):
            if r['arm'] not in arms:continue
            file=r['file']
            logs=gzip.decompress((f.parent/(file+'-'+r['arm']+'-0.log.gz')).read_bytes())
            mv=re.findall(rb'^Turn (.+)$',logs,re.M)
            pub=(base/'inputs'/split/'in'/(file+'.txt')).read_bytes().splitlines()[:11+int(r['M'])]
            output=subprocess.run([binary.resolve()],input=b'\n'.join(pub+mv)+b'\n',stdout=subprocess.PIPE,check=True)
            lines=output.stdout.splitlines()
            assert len(lines)==99
            for line in lines:
                t,v,left,fort,hurt,n,any_,only,k,back,lost=map(float,line.split())
                assert not (left and fort) and not (hurt and not fort)
                assert bool(lost)==bool(left and k==1 and not back)
                yield dict(file=file,arm=r['arm'],t=t,v=v,left=left,fort=fort,hurt=hurt,n=n,
                           any=any_,only=only,k=k,back=back,lost=lost)
def stats(rows):
    if not rows:return {'n':0}
    d={'n':len(rows),'value':sum(r['v'] for r in rows)}
    for label,fn in [('single',lambda r:r['k']==1),('collision',lambda r:r['k']>1),('loss',lambda r:r['lost']),
                    ('any',lambda r:r['any']),('only',lambda r:r['only']),
                    ('brier_any',lambda r:(r['any']-(r['k']==1))**2),('brier_only',lambda r:(r['only']-(r['k']==1))**2)]:
        d[label]=sum(r['v']*fn(r) for r in rows)/d['value']
    return d
def build(rows):
    vac=[r for r in rows if r['left']]
    return {'full':len(rows),'fort':sum(r['fort'] for r in rows),'hurt':sum(r['hurt'] for r in rows),
        'highrisk_fort':sum(r['fort'] and r['only']>.35 for r in rows),
        'highrisk_hurt':sum(r['hurt'] and r['only']>.35 for r in rows),
        'vacated':stats(vac),'several':stats([r for r in vac if r['n']>=2]),
        'collision_15pct':stats([r for r in vac if r['any']-r['only']>=.15]),
        'single_35pct':stats([r for r in vac if r['only']>.35])}
results={};games=[]
for split in ('pilot','front'):
    rows=list(load(split))
    assert len(rows)==99*2*(36 if split=='pilot' else 32)
    stats_all=build(rows);results[split]=stats_all
    for game in sorted({r['file'] for r in rows}):
        z=build([r for r in rows if r['file']==game])
        games.append(dict(split=split,file=game,fort=z['fort'],hurt=z['hurt'],**z['vacated']))
    print(split,stats_all['fort'],stats_all['hurt'],stats_all['highrisk_fort'])
    for label in ('vacated','several','collision_15pct'):
        print(label,{k:round(v,4) for k,v in stats_all[label].items() if k!='value'})
(base/'runs'/'latent.json').write_text(json.dumps(results,indent=2)+'\n')
with (base/'runs'/'latent_games.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=games[0].keys(),lineterminator='\n')
    w.writeheader();w.writerows(games)
