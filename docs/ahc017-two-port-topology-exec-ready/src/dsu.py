"""Independent check: whole-graph DSU, then DSU only on interior vertices.
No corridor walking, routing, distance, or score computation."""
from collections import defaultdict
from hashlib import sha256
import json
import re

def insist(test, error):
    if not test:
        raise ValueError(error)

class Union:
    def __init__(self,n):
        self.parent=list(range(n)); self.size=[1]*n
        self.calls=0
    def find(self,v):
        self.calls+=1
        while self.parent[v]!=v:
            self.parent[v]=self.parent[self.parent[v]]
            v=self.parent[v]
        return v
    def join(self,a,b):
        i=self.find(a);j=self.find(b)
        if i==j:
            return
        if self.size[i]<self.size[j]:
            i,j=j,i
        self.parent[j]=i; self.size[i]+=self.size[j]

def decode(raw, sol, head):
    number=re.compile(rb"[-+]?[0-9]+")
    tokens=raw.split()
    marks=sol.split()
    insist(all(number.fullmatch(t) for t in tokens+marks),"non-integer raw token")
    vals=list(map(int,tokens))
    insist(len(vals)>=4,"short header")
    n,m,d,cap=vals[:4]
    insist((n,m,d,cap)==(head["N"],head["M"],head["D"],head["K"]), "metadata differs")
    insist(n>=1 and m>=0 and d>=3 and cap>0 and len(vals)==4+3*m+2*n, "token counts")
    endpoint=[]
    for off in range(4,4+3*m,3):
        a,b,w=vals[off:off+3]
        insist(0<a<=n and 0<b<=n and a!=b and 0<w<2**31, "edge bounds")
        endpoint.append((a-1,b-1))
    insist(all(-2**31<=v<2**31 for v in vals[4+3*m:]),"coordinate bounds")
    assignment=list(map(int,marks))
    days=[0]*d
    insist(len(assignment)==m,"construction length")
    for day in assignment:
        insist(1<=day<=d,"construction label")
        days[day-1]+=1
    insist(max(days,default=0)<=cap,"construction capacity")
    return n,endpoint,assignment

def digest(t):
    return sha256(json.dumps(t,ensure_ascii=True,separators=(",",":")).encode("ascii")).hexdigest()

def inspect(n, endpoints, assigned, day):
    edges=[(i,a,b) for i,(a,b) in enumerate(endpoints) if day==0 or assigned[i]!=day]
    whole=Union(n)
    degree=[0]*n
    for _,a,b in edges:
        degree[a]+=1;degree[b]+=1
        whole.join(a,b)
    whole_of=[whole.find(v) for v in range(n)]
    groups=defaultdict(list)
    for v,r in enumerate(whole_of):
        groups[r].append(v)
    components=sorted(groups.values(), key=min)
    pset=set(v for v in range(n) if degree[v]!=2)
    anchors=set()
    for vs in components:
        if not any(v in pset for v in vs):
            pset.add(vs[0]);anchors.add(vs[0])
    inner=Union(n)
    for _,a,b in edges:
        if a not in pset and b not in pset:
            inner.join(a,b)
    interior_of={v:inner.find(v) for v in range(n) if v not in pset}
    members=defaultdict(list)
    boundary=defaultdict(list)
    incidents=defaultdict(list)
    chain_set=defaultdict(list)
    for u,key in interior_of.items():
        members[key].append(u)
    def install(a,b,mid,es):
        r=whole_of[a]
        insist(whole_of[b]==r and all(whole_of[v]==r for v in mid),"different component boundary")
        insist((a not in anchors and b not in anchors) or a==b,"invalid cycle anchor")
        kind="cycle" if a in anchors else "ear" if a==b else "ordinary"
        chain_set[r].append((min(a,b),max(a,b),kind,tuple(sorted(mid)),tuple(sorted(es))))
    for i,a,b in edges:
        aa=interior_of.get(a);bb=interior_of.get(b)
        if aa is None and bb is None:
            install(a,b,[],[i])
        elif aa is not None and bb is not None:
            insist(aa==bb,"unjoined interior")
            incidents[aa].append(i)
        else:
            part,port=(bb,a) if aa is None else (aa,b)
            boundary[part].append(port)
            incidents[part].append(i)
    for key,vs in members.items():
        bound=boundary[key];es=incidents[key]
        insist(len(bound)==2 and len(es)-2==len(vs)-1,"interior must be path")
        install(bound[0],bound[1],vs,es)
    active_ids=sorted(i for i,_,_ in edges)
    insist(active_ids==sorted(i for chains in chain_set.values() for _,_,_,_,ee in chains for i in ee),
           "independent edge ownership")
    out=[]
    for vs in components:
        cs=sorted(chain_set[whole_of[vs[0]]])
        ps=sorted(v for v in vs if v in pset)
        out.append(describe(vs,cs,ps,degree,anchors))
    return reduce_day(n,len(endpoints),day,degree,out), {
        "active_edge_checks":len(endpoints),"all_dsu_union_calls":len(edges),
        "all_dsu_find_calls":whole.calls,
        "interior_dsu_union_calls":sum(a not in pset and b not in pset for _,a,b in edges),
        "interior_dsu_find_calls":inner.calls}

def describe(vs, chains, ps, deg, anchors):
    # pset and chain_set came from unions, not from a walk/ownership array.
    lens=[len(t[3]) for t in chains]
    n,p=len(vs),len(ps)
    m2=sum(deg[v] for v in vs)
    insist(m2%2==0,"odd degree sum")
    m=m2//2
    k=n-p
    insist(sum(lens)==k and sum(len(c[4]) for c in chains)==m,"coverage from aggregate")
    insist(len(set(v for c in chains for v in c[3]))==k,"repeated interior")
    insist(all(len(c[4])==len(c[3])+1 for c in chains),"DSU chain edge length")
    pure=vs[0] in anchors
    insist(not pure or len(chains)==1 and chains[0][2]=="cycle","cycle count")
    C=sum(v!=0 for v in lens)
    hist=[0]*4
    totals={}
    links=set()
    for item in chains:
        x,y,typ,mid,_=item
        if x!=y:
            links.add((x,y))
        q=len(mid);hist[min(q,3)]+=1
        if q:
            totals[x,y]=totals.get((x,y),0)+q
    B=len(totals);h=len(links)
    insist(h<=m-k and sum(totals.values())==k and 0<=B<=C<=k,"independent topology identities")
    sizes=sorted(totals.values(),reverse=True)
    pair_sum=sum(range(B))
    fan=defaultdict(int)
    for x,y in totals:
        fan[x]+=1
        if x!=y:
            fan[y]+=1
    return {
        "component_min":vs[0],"n":n,"m":m,"p":p,"interior":k,
        "nonempty_chains":C,"buckets":B,"core_edges":h,"pure_cycle":int(pure),
        "ears":sum(c[2]=="ear" for c in chains),"ordinary":sum(c[2]=="ordinary" for c in chains),
        "chains":len(chains),"chain_interiors_0_1_2_3plus":hist,
        "k_max":max(lens,default=0),"bucket_sizes_desc":sizes,
        "max_port_bucket_incidence":max(fan.values(),default=0),
        "ports_sha256":digest(ps),"chain_partition_sha256":digest(chains),
        "p_squared":p**2,"R":m*(2*n),"H":h*(2*p),"X":sum(p+i for i in range(B)),
        "port_bucket_visits":p*B,"bucket_pairs":pair_sum,
        "buckets_cross_sweep_upper":k*(B-1) if B else 0,
        "chains_cross_sweep_upper":k*(C-1) if C else 0,
        "bucket_mergesort_compare_upper":sum(q*(q-1).bit_length() for q in sizes),
        "port_bucket_bisect_steps_upper":sum(p*q.bit_length() for q in sizes),
        "port_chain_bisect_steps_upper":sum(p*q.bit_length() for q in lens)}

def reduce_day(n,total,day,degree,parts):
    keys=("n m p interior nonempty_chains buckets core_edges pure_cycle ears ordinary chains "
          "p_squared R H X port_bucket_visits bucket_pairs buckets_cross_sweep_upper "
          "chains_cross_sweep_upper bucket_mergesort_compare_upper port_bucket_bisect_steps_upper "
          "port_chain_bisect_steps_upper").split()
    data=dict.fromkeys(keys,0)
    deg_hist=[0,0,0,0,0]
    for val in degree:
        deg_hist[min(4,val)]+=1
    chain_hist=[0,0,0,0]
    bucket=[]
    disconnected=0; prev=0
    longest=0
    for v in parts:
        for key in keys:
            data[key]+=v[key]
        disconnected+=prev*v["n"]; prev+=v["n"]
        for i,c in enumerate(v["chain_interiors_0_1_2_3plus"]):
            chain_hist[i]+=c
        bucket.extend(v["bucket_sizes_desc"])
        if v["chains"]:
            longest=max(longest,v["k_max"]+1)
    insist(data["n"]==prev==n and data["m"]==sum(degree)//2 and data["m"]<=total,"independent day totals")
    top=sorted(bucket,reverse=True)[:5]
    data.update(day=day, S=data["R"]-data["H"], closed_edges=total-data["m"],
                components=len(parts),isolated=deg_hist[0],disconnected_pairs=disconnected,
                degree_0_1_2_3_4plus=deg_hist,chain_interiors_0_1_2_3plus=chain_hist,
                two_edges_chain_num=chain_hist[1],two_edges_chain_den=data["chains"],
                longest_chain_edges=longest,largest_buckets_top5=top,
                bucket_top5_interior_num=sum(top),bucket_top5_interior_den=data["interior"],
                per_component=parts)
    return data
