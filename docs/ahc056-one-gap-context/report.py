from collections import defaultdict
from pathlib import Path
import argparse,csv,math,re
p=argparse.ArgumentParser()
p.add_argument('csv',nargs='+',type=Path)
p.add_argument('--baselines',nargs='+',default=['base','more','moreTiny','shadow','fixBase','fixShadow','compact'])
a=p.parse_args()
def rx(rows,tag):
    z=[]
    for x in rows:
        m=re.search(tag+r'((?: -?\d+)+)',x['diag'])
        if m:z.append(list(map(int,m[1].split())))
    return [sum(v)for v in zip(*z)]
total=0;maxwall=(0.,)
for f in a.csv:
    print(f.parent.name if f.name=='scores.csv' else f.stem)
    d=defaultdict(dict)
    for x in csv.DictReader(f.open()):
        assert x['seed'] not in d[x['arm']]
        d[x['arm']][x['seed']]=x;total+=1
        maxwall=max(maxwall,(float(x['seconds']),f.parent.name,x['arm'],x['file']))
    for name,rows in d.items():
        x=list(rows.values())
        cv=lambda k:sum(int(z[k])for z in x)
        sc=cv('score')
        print(f'{name:15s} {len(x):3} score {sc:6} C/Q {cv("C")}/{cv("Q")} rules {cv("M")} '
              f'cpu {sum(float(w["cpu"])for w in x):.4f} max {max(float(w["seconds"])for w in x):.6f}',
              'ctx',rx(x,'CTX'),'road',rx(x,'ROAD'),'fixed',rx(x,'FW'),'gap',rx(x,'GAP'),'join',rx(x,'JOIN'),'trail',rx(x,'TRAIL'))
        for base in a.baselines:
            if base==name or base not in d:continue
            for st,keep in [('all',lambda r:True),('Xgt2000',lambda r:int(r['X'])>2000),('Xle2000',lambda r:int(r['X'])<=2000)]:
                ids=[s for s in rows if s in d[base] and keep(rows[s])]
                if not ids:continue
                xx=[rows[r]for r in ids];yy=[d[base][r]for r in ids]
                assert all(r['input_sha256']==s['input_sha256'] for r,s in zip(xx,yy))
                now=sum(int(r['score'])for r in xx);old=sum(int(r['score'])for r in yy)
                delta=[int(r['score'])-int(s['score'])for r,s in zip(xx,yy)]
                cw=math.exp(sum(math.log(int(r['score'])/int(s['score']))for r,s in zip(xx,yy))/len(xx))
                cpu=lambda r:sum(float(v['cpu'])for v in r)
                same=lambda k:sum(r[k]==s[k]for r,s in zip(xx,yy))
                print(f' vs {base:<13s} {st:<7s} {len(ids):2} {old}->{now} {100*(now/old-1):+.2f}% '
                      f'trim={sum(delta)-min(min(delta),0):+d} geo={cw:.4f} '
                      f'{sum(x<0 for x in delta)}W{delta.count(0)}T{sum(x>0 for x in delta)}L'
                      f' worst={max(delta):+d} cpu={cpu(yy):.4f}->{cpu(xx):.4f}'
                      f' moves-same={same("move_sha256")} byte-same={same("output_sha256")}')
print('runs',total,'maxwall',maxwall)
