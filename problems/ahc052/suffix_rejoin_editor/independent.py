"""Independent wall-matrix replay from own AHC052 branch.
https://github.com/tokotoko7777/ahc-workspace/blob/227a790ee8ddad8e2cd9f7af15cdea5fe6fc0612/problems/ahc052/benchmark.py
"""
def score(case,output):
    page=case.split()
    n,m,k=map(int,page[:3])
    p=list(map(int,page[3:3+2*m]))
    robots=list(zip(p[::2],p[1::2],strict=True))
    vertical=page[3+2*m:3+2*m+n]
    horizontal=page[3+2*m+n:]
    rows=output.splitlines()
    matrix=[tuple(x.decode("ascii") for x in s.split()) for s in rows[:k]]
    if (len(matrix)!=k or any(len(r)!=m for r in matrix)
            or any(x not in ("U","D","L","R","S") for row in matrix for x in row)):
        raise ValueError("invalid controller")
    presses=[int(row) for row in rows[k:]]
    if len(presses)>2*n*n or any(not 0<=a<k for a in presses):
        raise ValueError("invalid button or too many operations")
    visited=set(robots)
    for index in presses:
        nxt=[]
        for (r,c),direction in zip(robots,matrix[index],strict=True):
            if direction=="U" and r>0 and horizontal[r-1][c]==48:
                r-=1
            elif direction=="D" and r+1<n and horizontal[r][c]==48:
                r+=1
            elif direction=="L" and c>0 and vertical[r][c-1]==48:
                c-=1
            elif direction=="R" and c+1<n and vertical[r][c]==48:
                c+=1
            nxt.append((r,c))
        visited.update(nxt)
        robots=nxt
    covered=len(visited)
    return {"score":3*n*n-len(presses) if covered==n*n else covered,
            "turns":len(presses),"covered":covered,"complete":covered==n*n}
