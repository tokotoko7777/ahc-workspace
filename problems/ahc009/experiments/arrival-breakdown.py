import csv, hashlib, json, math, sys
from pathlib import Path
def summarize(inp,actions):
    first,*wall=inp.decode().splitlines()
    sy,sx,gy,gx,p=first.split()
    start,goal=int(sy)*20+int(sx),int(gy)*20+int(gx)
    p=float(p); q=1-p
    nxt={}
    for a, (dy,dx) in zip("UDLR",[(-1,0),(1,0),(0,-1),(0,1)]):
        row=[]
        for i in range(400):
            y,x=divmod(i,20); j,k=y+dy,x+dx
            block=not (0<=j<20 and 0<=k<20) or (wall[y][min(x,k)] if dx else wall[20+min(y,j)][x])=="1"
            row.append(i if block else j*20+k)
        nxt[a]=row
    live=[0.]*400;live[start]=1.
    arrivals=[]
    for a in actions:
        moved=[0.]*400
        for i,mi in enumerate(live):
            j=nxt[a][i]
            if i==j:moved[i]+=mi
            else:
                moved[i]+=p*mi
                moved[j]+=q*mi
        arrivals.append(moved[goal]);moved[goal]=0.;live=moved
    reached=math.fsum(arrivals); delay=math.fsum((i+1)*h for i,h in enumerate(arrivals))
    return {'survival':math.fsum(live),'conditional_turn':delay/reached if reached else None,
            'prior100':math.fsum(arrivals[:100]),'after100':math.fsum(arrivals[100:]),
            'score':math.floor(250000*(401*reached-delay)+.5)}
arch=Path(sys.argv[1]); inputs=Path(sys.argv[2])
with arch.open() as f:
    for a in csv.DictReader(f,delimiter='\t'):
        inp=(inputs/(a['case']+'.txt')).read_bytes()
        assert hashlib.sha256(inp).hexdigest()==a['input_sha256']
        r=summarize(inp,a['actions'])
        assert r['score']==int(a['score'])
        print(json.dumps({'case':a['case'],**r}))
