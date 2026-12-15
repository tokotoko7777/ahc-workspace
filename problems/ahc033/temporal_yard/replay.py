"""Independent dictionary/tuple replay adapted from the MIT repository baseline.
It models supply before each turn and checks actual outbound order."""


def score(case,output):
    data=list(map(int,case.split()))
    n=data[0]
    if n!=5 or sorted(data[1:])!=list(range(n*n)):
        raise ValueError("bad input permutation")
    orders=[data[1+i*n:1+(i+1)*n] for i in range(n)]
    m=[0]*n
    lines=output.decode("ascii").splitlines()
    if len(lines)!=n or not all(1<=len(x)<=10000 for x in lines):
        raise ValueError("bad action line count or length")
    tmax=max(map(len,lines))
    crates={}
    cranes=[(i,0) for i in range(n)]
    held=[None]*n
    outbound=[[] for _ in range(n)]
    dirs=dict(U=(-1,0),D=(1,0),L=(0,-1),R=(0,1))
    for t in range(tmax):
        previous=cranes[:]
        for r in range(n):
            inlet=(r,0)
            if (inlet not in crates and m[r]<n and all(
                    pos!=inlet or cargo is None for pos,cargo in zip(cranes,held,strict=True))):
                crates[inlet]=orders[r][m[r]]
                m[r]+=1
        for k,line in enumerate(lines):
            c=line[t] if t<len(line) else "."
            pos=previous[k]
            if c==".":
                continue
            if pos is None:
                raise ValueError("moving a destroyed crane")
            if c=="P" and held[k] is None and pos in crates:
                held[k]=crates.pop(pos)
            elif c=="Q" and held[k] is not None and pos not in crates:
                crates[pos]=held[k]
                held[k]=None
            elif c=="B" and held[k] is None:
                cranes[k]=None
            elif c in dirs:
                x,y=dirs[c]
                r,j=pos[0]+x,pos[1]+y
                if not (0<=r<n and 0<=j<n) or (k and held[k] is not None and (r,j) in crates):
                    raise ValueError("blocked or out of bounds")
                cranes[k]=(r,j)
            else:
                raise ValueError("invalid action or container state")
        occupied=[c for c in cranes if c is not None]
        if len(occupied)!=len(set(occupied)):
            raise ValueError("same-cell collision")
        for k,v in enumerate(cranes):
            if v is None:
                continue
            for j in range(k):
                if cranes[j] is not None and previous[j]==v and previous[k]==cranes[j]:
                    raise ValueError("edge swap collision")
        for r in range(n):
            end=(r,n-1)
            if end in crates:
                outbound[r].append(crates.pop(end))
    wrong=inversions=shipped=0
    for r,group in enumerate(outbound):
        shipped+=len(group)
        proper=[a for a in group if a//n==r]
        wrong+=len(group)-len(proper)
        inversions+=sum(a>b for i,a in enumerate(proper) for b in proper[i+1:])
    missing=n*n-shipped
    return {"score":tmax+100*inversions+10000*wrong+1000000*missing,
            "turns":tmax,"inversions":inversions,"wrong":wrong,"missing":missing}