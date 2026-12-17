"""Independent small AHC056 interpreter for frozen outputs; no official or solver calls."""
from collections import deque
from dataclasses import dataclass

D = "UDLRS"
OPP = (1,0,3,2)
DELTA = ((-1,0),(1,0),(0,-1),(0,1))


class Invalid(ValueError):
    pass


def check(ok, why):
    if not ok:
        raise Invalid(why)


@dataclass(frozen=True)
class Grid:
    n: int
    t: int
    h: tuple
    v: tuple
    goals: tuple

    def step(self, i, d):
        if d == 4:
            return i
        y, x = divmod(i,self.n)
        if d == 0:
            return i-self.n if y and self.v[y-1][x] == '0' else i
        if d == 1:
            return i+self.n if y+1 < self.n and self.v[y][x] == '0' else i
        if d == 2:
            return i-1 if x and self.h[y][x-1] == '0' else i
        return i+1 if x+1 < self.n and self.h[y][x] == '0' else i


@dataclass(frozen=True)
class Program:
    c: int
    q: int
    board: tuple
    rows: dict

    def text(self,n):
        parts = [f"{self.c} {self.q} {len(self.rows)}"]
        parts.extend(" ".join(map(str,self.board[y*n:(y+1)*n])) for y in range(n))
        parts.extend(f"{c} {q} {a} {s} {D[d]}" for (c,q),(a,s,d) in sorted(self.rows.items()))
        return ("\n".join(parts)+"\n").encode("ascii")


@dataclass(frozen=True)
class Event:
    p: int
    k: tuple
    row: tuple
    end: int
    g0: int
    g1: int


def read_grid(raw):
    p = raw.decode("ascii").splitlines()
    n,k,t = map(int,p[0].split())
    check(n>=2 and 2<=k<=n*n and t>0 and len(p)==2*n+k,"input_shape")
    h = tuple(p[1:n+1])
    v = tuple(p[n+1:2*n])
    check(len(h)==n and len(v)==n-1 and all(len(s)==n-1 and set(s)<=set("01") for s in h)
          and all(len(s)==n and set(s)<=set("01") for s in v),"wall_shape")
    goals = []
    for line in p[2*n:]:
        y,x=map(int,line.split())
        check(0<=y<n and 0<=x<n,"goal_bounds")
        goals.append(y*n+x)
    return Grid(n,t,h,v,tuple(goals))


def read_output(raw,grid):
    n,t=grid.n,grid.t
    lines=raw.decode("ascii").splitlines()
    c,q,m=map(int,lines[0].split())
    check(1<=c<=n**4 and 1<=q<=n**4 and 0<=m<=t and len(lines)==1+n+m,"declared_values")
    board=[]
    for line in lines[1:n+1]:
        a=tuple(map(int,line.split()))
        check(len(a)==n and all(0<=z<c for z in a),"initial_board")
        board.extend(a)
    rows={}
    for line in lines[n+1:]:
        a,b,r,s,ds=line.split()
        a,b,r,s=map(int,(a,b,r,s))
        key=a,b
        check(0<=a<c and 0<=r<c and 0<=b<q and 0<=s<q and len(ds)==1 and ds in D
              and key not in rows,"rule_domain")
        rows[key]=(r,s,D.index(ds))
    return Program(c,q,tuple(board),rows)


def replay(grid,raw):
    out=read_output(raw,grid)
    pos,state,goal=grid.goals[0],0,1
    board=list(out.board)
    ev=[]
    for _ in range(grid.t):
        key=board[pos],state
        check(key in out.rows,"missing_rule")
        r=out.rows[key]
        end=grid.step(pos,r[2])
        after=goal+(end==grid.goals[goal])
        ev.append(Event(pos,key,r,end,goal,after))
        board[pos]=r[0]
        pos,state,goal=end,r[1],after
        if after==len(grid.goals):
            return out, ev
    raise Invalid("deadline_without_all_goals")


def shortest(grid):
    total=0
    adj=[[grid.step(i,d) for d in range(4) if grid.step(i,d)!=i]
         for i in range(grid.n*grid.n)]
    for start,end in zip(grid.goals,grid.goals[1:]):
        q=deque([start]); dist={start:0}
        while end not in dist and q:
            p=q.popleft()
            for d in adj[p]:
                if d not in dist:
                    dist[d]=dist[p]+1
                    q.append(d)
        check(end in dist,"target_unreachable")
        total+=dist[end]
    return total


def motion(grid,events):
    return "\n".join(f"{e.p//grid.n},{e.p%grid.n},{e.row[2]}" for e in events).encode("ascii")


def semantic(events):
    return tuple((e.p,e.row[2],e.end,e.g0,e.g1) for e in events)


def compact(g,p,events):
    cs=sorted({e.k[0] for e in events})
    qs=sorted({0,*[e.k[1] for e in events]})
    cidx={a:i for i,a in enumerate(cs)}
    qidx={a:i for i,a in enumerate(qs)}
    check(cs and qidx[0]==0,"empty_replay_for_compaction")
    board=tuple(cidx.get(a,0) for a in p.board)
    use={e.k for e in events}
    rules={}
    for a,b in sorted(use):
        u,v,d=p.rows[a,b]
        rules[cidx[a],qidx[b]]=(cidx.get(u,0),qidx.get(v,0),d)
    q=Program(len(cs),len(qs),board,rules)
    out=q.text(g.n)
    _,new_events=replay(g,out)
    check(semantic(events)==semantic(new_events),"dead_value_compaction_changed_motion")
    check(q.c<=p.c and q.q<=p.q,"unexpected_compaction_inflation")
    return q, new_events
