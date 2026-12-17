"""Independent board replay from printed output only, with exact paint units by tube."""
from collections import deque

def replay(output,expected,q=19):
    # Expect exactly q units in a final draw; no contestant state used.
    N=20
    lines=[list(map(int,line.split())) for line in output.splitlines()]
    v,h,ops=lines[:N],lines[N:2*N-1],lines[2*N-1:]
    assert len(v)==N and len(h)==N-1 and all(len(x)==N-1 for x in v) and all(len(x)==N for x in h)
    adj=[set() for _ in range(N*N)]
    def pair(i,j,x,y):
        assert 0<=i<N and 0<=j<N and 0<=x<N and 0<=y<N and abs(i-x)+abs(j-y)==1
        return i*N+j,x*N+y
    def connect(a,b):
        adj[a].add(b);adj[b].add(a)
    def get(a):
        seen={a};todo=deque([a])
        while todo:
            for z in adj[todo.popleft()]:
                if z not in seen:seen.add(z);todo.append(z)
        return seen
    for i,vs in enumerate(v):
        for j,w in enumerate(vs):
            assert w in (0,1)
            if not w:connect(*pair(i,j,i,j+1))
    for i,hs in enumerate(h):
        for j,w in enumerate(hs):
            assert w in (0,1)
            if not w:connect(*pair(i,j,i+1,j))
    paints={};pours=discards=served=units=walls=0
    C=len(expected[0]); material_events={}
    zeros=lambda:[0]*C
    for index,step in enumerate(ops):
        k,i,j,*arg=step
        assert 0<=i<N and 0<=j<N
        # The one entry per wet component is named by its smallest cell.
        a=i*N+j;before=get(a);ra=min(before)
        if k==1:
            c,=arg
            assert 0<=c<C and not any(paints.pop(ra,zeros()))
            p=paints[ra]=zeros();p[c]=q;pours+=1
            material_events[index]=('pour',c,q)
        elif k==2:
            assert not arg and served<len(expected)
            x=paints.pop(ra,zeros())
            assert sum(x)==q and tuple(x)==tuple(expected[served]),(served,x,expected[served])
            served+=1
        elif k==3:
            assert not arg
            x=paints.pop(ra,zeros());m=sum(x)
            assert 0<m<q and sum(v>0 for v in x)==1
            units+=m;discards+=1
            material_events[index]=('discard',next(i for i,w in enumerate(x) if w>0),m)
        else:
            assert k==4
            b=pair(i,j,*arg)[1];walls+=1
            old=paints.pop(ra,zeros())
            if b in adj[a]:
                adj[a].remove(b);adj[b].remove(a)
                left=get(a);right=get(b)
                assert not left&right and left|right==before
                assert all((w*len(left))%len(before)==0 for w in old),'noninteger wet split'
                # Actual official split is volume in proportion to cell counts.
                x=[w*len(left)//len(before) for w in old]
                y=[w-z for w,z in zip(old,x,strict=True)]
                if any(x):paints[min(left)]=x
                if any(y):paints[min(right)]=y
            else:
                bset=get(b);rb=min(bset)
                assert not bset&before
                other=paints.pop(rb,zeros());connect(a,b)
                x=[w+z for w,z in zip(old,other,strict=True)]
                assert sum(x)<=q*(len(bset)+len(before))
                if any(x):paints[min(ra,rb)]=x
    assert served==len(expected) and not paints and q*(pours-served)==units
    # Grid closes back to the same topology with every well dry.
    assert [int(i*N+j+1 not in adj[i*N+j]) for i in range(N) for j in range(N-1)]==[a for b in v for a in b]
    assert [int((i+1)*N+j not in adj[i*N+j]) for i in range(N-1) for j in range(N)]==[a for b in h for a in b]
    return dict(pours=pours,discards=discards,served=served,walls=walls,total_waste_units=units,ops=len(ops),material_events=material_events)
