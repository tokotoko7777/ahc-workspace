"""Small synthetic checks before *any* natural payload file is opened."""
from random import Random
import decide
import dsu
import walk

def require(ok,msg):
    if not ok:
        raise ValueError(msg)

def qa():
    fixtures=[
        ("path",6,[(0,1),(1,2),(2,3),(3,4),(4,5)], [1,2,1,3,3],0,
         dict(m=5,p=2,interior=4,buckets=1,core_edges=1,R=60,H=4,X=2)),
        ("pure_cycle",5,[(0,1),(1,2),(2,3),(3,4),(4,0)],[1,2,2,3,3],0,
         dict(p=1,interior=4,pure_cycle=1,ears=0,buckets=1,core_edges=0,R=50,H=0,X=1)),
        ("returning_ear",5,[(0,1),(1,2),(2,0),(0,3),(0,4)],[1,2,2,3,3],0,
         dict(p=3,interior=2,ears=1,pure_cycle=0,buckets=1,core_edges=2,R=50,H=12,X=3)),
        ("parallel_bucket",4,[(0,2),(2,1),(0,3),(3,1),(0,1)],[1,2,2,3,3],0,
         dict(p=2,interior=2,nonempty_chains=2,buckets=1,core_edges=1,R=40,H=4,X=2)),
        ("two_parallel_cycle",2,[(0,1),(0,1)],[1,2],0,
         dict(p=1,interior=1,pure_cycle=1,ears=0,R=8,H=0)),
        ("two_parallel_cut",2,[(0,1),(0,1)],[1,2],1,
         dict(p=2,interior=0,pure_cycle=0,core_edges=1,R=4,H=4)),
        ("disconnected",6,[(0,1),(1,2),(2,0),(2,3),(3,4),(4,5)], [2,2,2,1,3,3],1,
         dict(p=3,interior=3,components=2,disconnected_pairs=9,R=30,H=4)),
        ("edgeless",4,[(0,1),(2,3)], [2,2],2,
         dict(p=4,interior=0,components=4,isolated=4,disconnected_pairs=6,R=0,H=0,X=0)),
    ]
    subdiv=[]
    for u in range(4):
        for v in range(u+1,4):
            mid=4+len(subdiv)//2
            subdiv.extend(((u,mid),(mid,v)))
    fixtures.append(("distinct_short_buckets",10,subdiv,[1]*12,0,
         dict(p=4,interior=6,buckets=6,core_edges=6,R=240,H=48,X=39,bucket_pairs=15)))
    mixed=Random(0xa017)
    found=0;fixture_rows=[]
    for name,n,e,days,day,wanted in fixtures:
        a,_ = walk.partition(n,e,days,day)
        b,_ = dsu.inspect(n,e,days,day)
        require(a==b and all(a[k]==v for k,v in wanted.items()),"synthetic fixed "+name)
        fixture_rows.append(dict(fixture=name, wanted=wanted, matched=True))
    for index in range(96):
        n=mixed.randrange(2,12); e=[]; day=[]
        for _ in range(mixed.randrange(0,25)):
            u=mixed.randrange(n);v=mixed.choice([i for i in range(n) if i!=u])
            e.append((u,v));day.append(mixed.randrange(1,5))
        for t in (0,1,2,4):
            a,_=walk.partition(n,e,day,t);b,_=dsu.inspect(n,e,day,t)
            require(a==b,"artificial duplicate-safe partition "+str(index))
            found+=1
    header=dict(N=4,M=3,D=3,K=1)
    data=b"4 3 3 1\n1 2 7\n2 3 3\n3 4 10\n0 0\n1 2\n3 4\n4 4\n"
    result=b"1 2 3\n"
    n,links,x=walk.parse_shape(data,result,header)
    q,hs,y=dsu.decode(data,result,header)
    require((n,links,list(x))==(q,hs,y),"parser agreement")
    bad_parse=0
    for r,s in [(data,b"1 1 2\n"),(data,b"1 2 4\n"),(data,b"1 2\n"),(data,b"1 2 3 3\n"),
                (data.replace(b"1 2 7",b"1 2 0"),result),
                (data.replace(b"1 2 7",b"1 5 7"),result),(data[:-5],result)]:
        for parse in (walk.parse_shape,dsu.decode):
            try:
                parse(r,s,header)
            except ValueError:
                bad_parse+=1
            else:
                raise ValueError("invalid synthetic parser input accepted")
    seal={"selected":[dict(file=f,closed_days_1_based=[1,3,5]) for f in ("a","b","c")]}
    def rows(loss_adjust=None, risks=(0,0,0)):
        ans=[]
        for i,f in enumerate(("a","b","c")):
            for k,d in enumerate((1,3,5,0)):
                r=400 if d!=0 else 0
                s=([90,90,0,0] if loss_adjust is None or i else loss_adjust)[k]
                x=risks[i] if k==0 else (10000 if not d else 0)
                ans.append(dict(case=f,day=d,status="OK",topology=dict(R=r,H=r-s,S=s,X=x)))
        return ans
    boundary_tests=0
    for data,expected,n10,risky in [
        (rows(),"PASS_SHAPE_ONLY",6,0),
        (rows([89,90,0,0]),"FAIL_CORE_SHRINK",6,0),
        (rows([15,165,0,0]),"FAIL_CORE_SHRINK",5,0),
        (rows(risks=(135,134,0)),"PASS_SHAPE_ONLY",6,1),
        (rows(risks=(135,135,0)),"HOLD_BOX_PRESSURE",6,2),
        (rows([-1,181,0,0]),"FAIL_BAD_WORK_DENOMINATOR_OR_NEGATIVE",5,0),
    ]:
        v=decide.decide(data,seal)
        require((v["status"],v["ten_pct_days"],v["risky_cases"])==(expected,n10,risky),"integer boundary")
        boundary_tests+=1
    v=decide.decide(rows()[:-1],seal)
    require(v["status"]=="INCOMPLETE_FAILURE" and v["open_controls_denominator"]==3,"row skipped")
    return dict(ok=True,fixture_checks=fixture_rows,random_small_shapes=found,
                parser_negative_checks=bad_parse,gate_boundary_checks=boundary_tests+1)
