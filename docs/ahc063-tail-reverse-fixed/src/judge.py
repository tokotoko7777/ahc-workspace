import argparse,json,hashlib
from pathlib import Path

def unpack(data):
 v=list(map(int,data.split()))
 n,m,c=v[:3]
 assert 8<=n<=16 and (n*n+3)//4<=m<=3*n*n//4 and 3<=c<=7
 d=v[3:3+m]
 food=v[3+m:]
 assert len(food)==n*n and d[:5]==[1]*5
 assert sorted(x for x in food if x)==sorted(d[5:])
 return n,m,c,d,food

def replay(data,output,record=False):
 n,m,c,want,f=unpack(data)
 food=f.copy();snake=[4*n,3*n,2*n,n,0];colors=[1]*5;turn=0;cut=0;eat=0
 D=output.split()
 assert len(D)<=100000
 hist=[]
 for d in D:
  s=snake[0];y,x=divmod(s,n)
  k=b'UDLR'.index(d)
  a,b=[(-1,0),(1,0),(0,-1),(0,1)][k]
  assert 0<=y+a<n and 0<=x+b<n
  h=(y+a)*n+x+b
  assert h!=snake[1]
  color=food[h]
  if color:
   # Independent implementation follows move/grow and the bite positions.
   snake=[h]+snake;food[h]=0;colors.append(color);eat+=1
  else:snake=[h]+snake[:-1]
  j=next((i for i,cell in enumerate(snake[1:-1],1)if cell==h),None)
  if j is not None:
   cut+=1;assert color==0
   for p,v in zip(snake[j+1:],colors[j+1:]):food[p]=v
   snake=snake[:j+1];colors=colors[:j+1]
  assert len(snake)==len(colors)>=4 and len(set(snake[:-1]))==len(snake)-1
  turn+=1
  if record:hist.append((snake.copy(),colors.copy(),food.copy()))
 error=sum(c!=d for c,d in zip(colors,want))
 missing=m-len(colors)
 assert 0<=missing<=m and all(1<=x<=c for x in colors)
 out=dict(cost=turn+10000*(error+2*missing),turn=turn,error=error,missing=missing,cuts=cut,eaten=eat,length=len(colors))
 if record:return out,hist
 return out

if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('input',type=Path);p.add_argument('output',type=Path)
 a=p.parse_args()
 print(json.dumps(replay(a.input.read_bytes(),a.output.read_bytes())))
