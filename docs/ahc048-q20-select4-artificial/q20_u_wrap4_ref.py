#!/usr/bin/env python3
"""Artificial Q20/AHC048 true-wrap proof: 27 U lanes, exact dynamic lot replay."""
import argparse
from collections import Counter, deque
from fractions import Fraction as F
import hashlib
import json

N=20
Q=20
q=10
PORT=6
BUSES=(6,13)
SPARE=(19*N,19*N+1)


class Reject(RuntimeError):
    pass


class Cut(RuntimeError):
    pass


def need(v,label):
    if not v: raise Reject(label)


def xy(r,c):
    return r*N+c


def edge(a,b):
    x,y=divmod(a,N);p,q0=divmod(b,N)
    need(abs(x-p)+abs(y-q0)==1,"grid edge")
    return tuple(sorted((a,b)))


class Shape:
    def __init__(self):
        self.path=[]
        self.left=[]
        self.right=[]
        self.initial={edge(xy(r,c),xy(r+1,c)) for c in BUSES for r in range(N-1)}
        self.initial.update(edge(xy(0,c),xy(0,c+1)) for c in range(6,13))
        for r in range(1,19,2):
            for cols,spine in [(tuple(range(5,-1,-1)),6),(tuple(range(7,13)),6),
                               (tuple(range(14,20)),13)]:
                p=[xy(r,c) for c in cols]+[xy(r+1,c) for c in reversed(cols)]
                self.path.append(p)
                l=edge(xy(r,spine),p[0]); h=edge(xy(r+1,spine),p[-1])
                self.left.append(l); self.right.append(h)
                self.initial.add(h)
                self.initial.update(edge(a,b) for i,(a,b) in enumerate(zip(p,p[1:])) if i!=q-1)
        need(len(self.path)==27 and len({x for a in self.path for x in a})==324,"U lane layout")
        need(len(self.initial)==342 and len(set(self.left+self.right))==54,"lane wall layout")

    def e(self,i,j):
        p=self.path[i]
        need(0<=j<len(p)-1,"lane edge index")
        return edge(p[j],p[j+1])

    def stringify(self,seq):
        out=[]
        for r in range(N):
            out.append(" ".join(str(int(edge(xy(r,c),xy(r,c+1)) not in self.initial)) for c in range(N-1)))
        for r in range(N-1):
            out.append(" ".join(str(int(edge(xy(r,c),xy(r+1,c)) not in self.initial)) for c in range(N)))
        out.extend(" ".join(map(str,x)) for x in seq)
        return ("\n".join(out)+"\n").encode("ascii")


class Lane:
    def __init__(self):
        self.a=0
        self.b=-1
        self.h=False
        self.lot=None
        self.color=None

    def full(self):
        return max(0,self.b-self.a+1)

    def ready(self):
        return 2*self.full()+int(self.h)


def normalize(r,K):
    need(1<=len(r)<=4 and sum(r.values())==Q and
         all(0<=k<K and 1<=v<=Q for k,v in r.items()),"recipe domain")
    return dict(sorted(r.items()))


class Plan:
    def __init__(self,K,T=64000,nslots=27,pad=0):
        self.shape=Shape()
        self.open=set(self.shape.initial)
        self.lanes=[Lane() for _ in range(nslots)]
        self.reassign=set()
        self.active={}
        self.next_id=1
        self.T=T
        self.op=[]
        self.K=K
        self.log=[]
        self.stats=Counter()
        self.loads={}  # absolute operation index -> (lot_id, color, lane_id)
        need(0<=pad<=T+1 and 1<=nslots<=27,"fixed artificial caps")
        for _ in range(pad):
            e=edge(*SPARE)
            self.flip(e,e not in self.open,"neutral_padding")

    def append(self,*row):
        if len(self.op)==self.T: raise Cut("operation_cap")
        self.op.append(row)

    def flip(self,e,want,kind):
        need((e in self.open)!=want,("wall requested twice",e,kind))
        self.append(4,*divmod(e[0],N),*divmod(e[1],N))
        if want: self.open.add(e)
        else: self.open.remove(e)
        self.stats[kind]+=1

    def new_lot(self,k):
        i=next((j for j,u in enumerate(self.lanes) if u.lot is None),None)
        need(i is not None,"no free U lane before serving")
        u=self.lanes[i]
        need(u.ready()==0,"empty lane slot contains symbolic paint")
        before=self.stats["reset"]
        le=self.shape.left[i]
        qedge=self.shape.e(i,q-1)
        if le in self.open: self.flip(le,False,"reset")
        if qedge in self.open: self.flip(qedge,False,"reset")
        for j in range(len(self.shape.path[i])-1):
            e=self.shape.e(i,j)
            if e!=qedge and e not in self.open: self.flip(e,True,"reset")
        need(self.stats["reset"]-before<=(3 if i in self.reassign else 0),"reload up to 3 walls")
        if i in self.reassign: self.stats["reloaded_slots"]+=1
        self.reassign.add(i)
        u.a,u.b,u.h=0,q-1,False
        u.lot=self.next_id
        u.color=k
        self.next_id+=1
        self.loads[len(self.op)]=(u.lot,k,i)
        self.append(1,*divmod(self.shape.path[i][0],N),k)
        self.stats["mixed_pours"]+=1
        return i

    def prepare(self,slot,d):
        s=self.lanes[slot]
        need(0<d<=s.ready(),"planned draw crosses one batch")
        part,odd=divmod(d,2)
        later=[]
        if odd:
            if s.h:
                later.append((self.shape.e(slot,s.b+1),"release"))
                self.stats["halves_used"]+=1
                s.h=False
            else:
                b=s.b
                need(s.a<=b and b+2<len(self.shape.path[slot]),"end guard")
                self.flip(self.shape.e(slot,b+1),False,"split")
                if s.a<b: self.flip(self.shape.e(slot,b-1),False,"split")
                self.flip(self.shape.e(slot,b),True,"split")
                self.flip(self.shape.e(slot,b),False,"split")
                later.append((self.shape.e(slot,b+1),"split"))
                self.stats["half_made"]+=1
                s.b-=1;s.h=True
        need(part<=s.full(),"missing whole cells")
        if part:
            end=s.a+part-1
            if end<s.b:self.flip(self.shape.e(slot,end),False,"left")
            later.append((self.shape.e(slot,s.a-1) if s.a else self.shape.left[slot],"left"))
            s.a+=part
        return later

    def one(self,recipe,defect=False):
        recipe=normalize(recipe,self.K)
        begin=len(self.op)
        live_before=sum(s.lot is not None for s in self.lanes)
        if len(recipe)==1:
            self.append(1,*divmod(PORT,N),next(iter(recipe)))
            self.stats["direct"]+=1
            self.stats["direct_with_live"]+=int(live_before>0)
            prepare_i=None
            lot_draws=[]
        else:
            self.stats["mixed"]+=1
            wraps=0
            lot_draws=[]
            for c,d in recipe.items():
                old=self.active.get(c)
                if old is None:
                    new=self.new_lot(c)
                    self.active[c]=new
                    lot_draws.append((self.lanes[new].lot,c,new,d))
                elif self.lanes[old].ready()>=d:
                    lot_draws.append((self.lanes[old].lot,c,old,d))
                else:
                    r=self.lanes[old].ready()
                    need(r>0,"assigned zero-stock lot")
                    lot_draws.append((self.lanes[old].lot,c,old,r))
                    if defect:
                        raise Reject("test requires explicit no-release before serving, not a reuse")
                    new=self.new_lot(c)
                    self.active[c]=new
                    lot_draws.append((self.lanes[new].lot,c,new,d-r))
                    wraps+=1
            self.stats["wraps"]+=wraps
            self.stats["max_wrap_in_one_cup"]=max(self.stats["max_wrap_in_one_cup"],wraps)
            peak=sum(a.lot is not None for a in self.lanes)
            need(peak<=self.K+len(recipe),"stock concurrency theorem")
            self.stats["max_pure_lot_peak_before_serve"]=max(self.stats["max_pure_lot_peak_before_serve"],peak)
            pending=[]
            for _,_,i,d in lot_draws: pending+=self.prepare(i,d)
            need(len(pending)<=14,"proved pending-attachment bound")
            prepare_i=len(self.op)
            for e,kind in pending: self.flip(e,True,kind)
        delivery_i=len(self.op)
        self.append(2,*divmod(PORT,N))
        gone=[]
        for i,s in enumerate(self.lanes):
            if s.lot is not None and s.ready()==0:
                gone.append(s.lot)
                if self.active.get(s.color)==i: del self.active[s.color]
                s.lot=s.color=None
        self.stats["exhausted"]+=len(gone)
        expected={c:(self.lanes[i].lot,i,self.lanes[i].ready()) for c,i in self.active.items()}
        self.log.append({"begin":begin,"attach":prepare_i,"deliver":delivery_i,"recipe":recipe,"draws":lot_draws,
                         "retired":gone,"remaining":expected})
        need(len(expected)==sum(a.lot is not None for a in self.lanes),"too many live lots after delivery")

    def evidence(self):
        a=self.stats; H=len(self.log); M=a["mixed"]; F4=sum(len(z["recipe"])==4 for z in self.log)
        support=sum(len(z["recipe"]) for z in self.log if len(z["recipe"])>1)
        V=a["mixed_pours"]+a["direct"]
        E=a["exhausted"]; B=a["wraps"]
        r=sum(s.ready() for s in self.lanes)
        Fh=sum(s.h for s in self.lanes)
        req_left=sum(len(z["draws"]) for z in self.log)
        need(0<=B<=E<=M and 0<=V-H<self.K and (V-H)*Q==r,"whole-trajectory material/lot bounds")
        need(a["half_made"]-a["halves_used"]==Fh<=self.K and
             a["half_made"]+a["halves_used"]<=2*M+2*F4+2*B,"whole-trajectory parity")
        need(a["left"]<=2*req_left-E and req_left==support+B and support<=3*M+F4,"terminal-left saving")
        need(a["split"]<=5*a["half_made"] and a["release"]==a["halves_used"],"right action accounting")
        need(a["reloaded_slots"]<=M and a["reset"]<=3*a["reloaded_slots"],"reload accounting")
        walls=a["left"]+a["split"]+a["release"]+a["reset"]+a["neutral_padding"]
        bound=2*H+15*M+8*F4+3*self.K+7*B
        need(len(self.op)==H+V+walls and len(self.op)<=bound+a["neutral_padding"],"policy operation bound")
        return {"H":H,"M":M,"V":V,"O":len(self.op),"old_lots_exhausted":E,"terminated_stock_units":r,
                "wrapped_lots":B,"mixed_visit_lots":req_left,"no_padding_bound":bound,
                "details":dict(a)}

    def raw(self):
        return self.shape.stringify(self.op)


def rectangle_owner(cell):
    r,c=divmod(cell,20)
    if not 1<=r<=18: return None
    z=0 if c<=5 else 1 if 7<=c<=12 else 2 if c>=14 else None
    return None if z is None else ((r-1)//2)*3+z


class Exact:
    """Independent full graph each toggle. Molecules are counted by lot ID."""
    def __init__(self,raw,schedule,load_ids,K):
        lines=[tuple(map(int,x.split())) for x in raw.splitlines()]
        need(len(lines)>=39,"wall record truncated")
        self.g=[set() for _ in range(400)]
        for r,line in enumerate(lines[:20]):
            need(len(line)==19,"wall row")
            for c,a in enumerate(line):
                need(a in (0,1),"wall value")
                if not a:self.insert(r*20+c,r*20+c+1)
        for r,line in enumerate(lines[20:39]):
            need(len(line)==20,"wall row")
            for c,a in enumerate(line):
                need(a in (0,1),"wall value")
                if not a:self.insert(r*20+c,(r+1)*20+c)
        self.cells,self.groups=self.flood()
        self.mass=[{} for _ in self.groups]
        self.ops=lines[39:]
        self.schedule=schedule
        self.loads=load_ids
        self.K=K
        self.lot_colors={}
        self.all_lots=set()
        self.in_units=Counter()
        self.out_units=Counter()
        self.active={}
        self.end_record=[]
        self.cross_record=[]
        self.pure_while_live=0
        self.pours=0

    def insert(self,u,v):
        self.g[u].add(v);self.g[v].add(u)

    def flood(self):
        lab=[-1]*400
        blocks=[]
        for a in range(400):
            if lab[a]>=0:continue
            k=len(blocks)
            lab[a]=k
            todo=deque([a]);z=[]
            while todo:
                v=todo.popleft();z.append(v)
                for w in self.g[v]:
                    if lab[w]<0:lab[w]=k;todo.append(w)
            blocks.append(z)
        return lab,blocks

    def reset_components(self):
        old,paint=self.groups,self.mass
        self.cells,self.groups=self.flood()
        self.mass=[{} for _ in self.groups]
        for old_cells,o in zip(old,paint,strict=True):
            if not o:continue
            bins=Counter(self.cells[i] for i in old_cells)
            for target,n in bins.items():
                f=F(n,len(old_cells))
                a=self.mass[target]
                for lot,p in o.items():a[lot]=a.get(lot,0)+p*f

    def component_inventory(self,prepared=False):
        # Only isolated pure/color-lot molecules may remain outside the dry bus.
        out={}
        parts=Counter()
        for c,amounts in zip(self.groups,self.mass,strict=True):
            if not amounts:continue
            need(len(amounts)==1,"blended paint retained at delivery boundary")
            lot,x=next(iter(amounts.items()))
            need(lot>0 and (x==2*len(c) or x==1==len(c)),"bad pure residue density")
            slots={rectangle_owner(i) for i in c}
            need(len(slots)==1 and None not in slots,"retained paint touched shared collector")
            slot=next(iter(slots))
            k=self.lot_colors[lot]
            old=out.get(lot,(k,slot,F(0)))
            need(old[:2]==(k,slot),"lot occupancy changed rectangle")
            out[lot]=(k,slot,old[2]+x)
            if x==1:parts[lot]+=1
        need(all(v<=(2 if prepared else 1) for v in parts.values()),"too many half-pieces in one lot phase")
        return out

    def need_from_previous(self,recipe):
        out={}
        for c,d in recipe.items():
            lot,i,r=self.active.get(c,(None,None,0))
            out[c]=(lot,min(r,d),d-min(r,d))
        return out

    def run(self):
        cursor=0
        for oi,x in enumerate(self.ops):
            op,r,c,*args=x
            j=r*20+c
            need(0<=r<20 and 0<=c<20,"opcode cell")
            ci=self.cells[j]
            t=self.schedule[cursor]
            masked=(t["attach"] is not None and t["attach"]<=oi<t["deliver"])
            if oi==t["attach"]:
                need(not self.mass[self.cells[PORT]],"collector not dry before joint opens")
                before=self.component_inventory(prepared=True)
                expected_peak={k:a for k,a in before.items()}
                for tag,cl,slot,vol in t["draws"]:
                    need(tag in expected_peak and expected_peak[tag][:2]==(cl,slot) and
                         expected_peak[tag][2]>=vol,"lot ID/slot did not exist before transfer")
                need(len(expected_peak)<=self.K+len(t["recipe"]),"independent slot peak")
            if masked: need(op==4,"injection/discard during transfer")
            if op==4:
                need(len(args)==2 and 0<=args[0]<20 and 0<=args[1]<20 and
                     abs(r-args[0])+abs(c-args[1])==1,"opcode edge")
                other=args[0]*20+args[1]
                if other in self.g[j]:
                    need(not masked,"closing after wet joint transfer")
                    self.g[j].remove(other);self.g[other].remove(j)
                else:self.insert(j,other)
                self.reset_components()
            elif op==1:
                k,=args
                need(0<=k<self.K and not self.mass[ci],"empty no-clipping fill")
                self.pours+=1
                if rectangle_owner(j) is None:
                    need(len(t["recipe"])==1 and j==PORT and oi not in self.loads,"unexpected direct fill")
                    lot=-(oi+1)
                else:
                    lot,color,slot=self.loads[oi]
                    need(color==k and rectangle_owner(j)==slot and lot>0 and lot not in self.all_lots and
                         all(rectangle_owner(x)==slot for x in self.groups[ci]),"new lot physical allocation")
                    self.all_lots.add(lot)
                self.lot_colors[lot]=k
                self.mass[ci]={lot:F(Q)}
                self.in_units[k]+=Q
            else:
                need(op==2 and not args and oi==t["deliver"] and j==PORT,"wrong delivery opcode")
                portions=self.mass[ci]
                need(sum(portions.values())==Q,"cup amount")
                by_color=Counter()
                for lot,v in portions.items(): by_color[self.lot_colors[lot]]+=v
                need(t["recipe"]==dict(by_color),"supplied wrong mixture")
                if len(t["recipe"])==1:
                    need(len(portions)==1 and next(iter(portions))<0,"not pure direct")
                    self.pure_while_live+=int(bool(self.active))
                else:
                    expected={lot:F(v) for lot,_,_,v in t["draws"]}
                    need(portions==expected,"served fluid came from a different old/new lot")
                    after_cases=self.need_from_previous(t["recipe"])
                    for c,(prior,old_units,fresh_units) in after_cases.items():
                        pieces=[(tag,amount) for tag,cl,_,amount in t["draws"] if c==cl]
                        old=[v for tag,v in pieces if tag==prior]
                        new=[v for tag,v in pieces if tag!=prior]
                        need(old==([old_units] if old_units else []) and
                             new==([fresh_units] if fresh_units else []),"independent old/new split")
                        if old_units and fresh_units:
                            self.cross_record.append([cursor,c,prior,old_units,new[0],pieces[-1][0]])
                self.mass[ci]={}
                rest=self.component_inventory()
                after={k:(lot,slot,int(x)) for lot,(k,slot,x) in rest.items()}
                need(len(after)==len(rest) and after==t["remaining"],"wrong live IDs after offer")
                if len(t["recipe"])==1: need(after==self.active,"pure touched retained paint")
                gone={lot for lot,_,_ in t["remaining"].values()}
                need(not gone.intersection(t["retired"]),"retired lot still in inventory")
                self.active=after
                self.out_units.update(by_color)
                left=Counter()
                for k,_,r0 in rest.values():left[k]+=r0
                need(all(self.in_units[k]==self.out_units[k]+left[k] for k in range(self.K)),
                     "per-color independent mass balance")
                self.end_record.append(after)
                cursor+=1
        need(cursor==len(self.schedule),"missing cups")
        return self


def pressure():
    tape=[{i:1,i+1:19} for i in range(0,20,2)]
    # Direct serving of a currently live color never changes its partial lot.
    tape.append({1:20})
    tape.append({1:6,3:7,5:7})
    tape.append({1:15,3:5})
    tape.append({3:9,5:11})
    tape.append({5:3,0:17})
    return tape


def candidate(K,t,T=64000,slots=27,pad=0):
    x=Plan(K,T,slots,pad)
    for r in t:x.one(r)
    return x


def h(b):
    return hashlib.sha256(b).hexdigest()


def positive(K,t,cap=64000,slots=27):
    p=candidate(K,t,cap,slots)
    raw=p.raw()
    audit=Exact(raw,p.log,p.loads,K).run()
    need(audit.pours==p.evidence()["V"],"independent injection count")
    return p,audit


def bound_tests(t):
    x=candidate(20,t)
    count=x.evidence()["O"]
    old=candidate(20,[{0:20} for _ in t],24000)
    fixed=x.shape.initial
    need(all(k not in edge0 for edge0 in fixed for k in SPARE),"padding cells not isolated")
    raw_old=old.raw()
    # Prepend legal toggles in two isolated dry cells solely to exercise the
    # exact T boundary. These are not claimed to be produced by the algorithm.
    fit=candidate(20,t,24000,pad=24000-count)
    need(fit.evidence()["O"]==24000,"exact T fit")
    pd=fit.stats["neutral_padding"]
    no_pad=fit.shape.stringify(fit.op[pd:])
    need(no_pad==x.raw(),"padding interacted with the candidate rendering")
    # Independently strip only previously checked dry, separated toggle actions.
    need(all(row==(4,*divmod(SPARE[0],20),*divmod(SPARE[1],20))
             for row in fit.op[:pd]),"non-neutral budget fixture")
    Exact(no_pad,x.log,x.loads,20).run()
    try:
        y=candidate(20,t,24000,pad=24001-count)
    except Cut as e:
        need(str(e)=="operation_cap","wrong guard")
        y=None
    chosen=y.raw() if y else raw_old
    need(y is None and chosen==raw_old,"fallback must retain old complete bytes")
    Exact(raw_old,old.log,old.loads,20).run()
    return {"actual_unpadded_O":count,"synthetic_accepted_O":24000,
            "artificial_padding_ops":pd,"Tplus1_status":"stop_before_overtake",
            "old_complete_sha":h(raw_old),"preserved_exactly":True}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-triple",action="store_true")
    a=parser.parse_args()
    t=pressure()
    if a.emit_triple:
        print(candidate(20,t,slots=23).raw().decode("ascii"),end="")
        return
    q20,e=positive(20,t,slots=23)
    need(q20.stats["max_pure_lot_peak_before_serve"]==23 and q20.stats["max_wrap_in_one_cup"]==3,
         "required physical capacity witness absent")
    need(e.pure_while_live==1,"direct while all stock live wasn't checked")
    triple=[r for r in e.cross_record if r[0]==11]
    need([r[1] for r in triple]==[1,3,5] and all(r[3]==1 for r in triple),
         "wrong triple-wrap source ids")
    small,b=positive(3,[{0:7,1:13},{0:13,1:7},{1:20},{0:11,2:9},{0:9,2:11}],slots=6)
    need(not b.cross_record,"normal dedicated non-wrap control")
    negative=False
    try: candidate(20,t,slots=22)
    except Reject as r:
        negative=str(r)=="no free U lane before serving"
    need(negative,"22 slots did not reject simultaneous triple wrap")
    print(json.dumps({"artificial_only":True,"geometry":27,"required_slots_witness":23,
           "triple_recipe_old_and_new":[{"cup":r[0],"color":r[1],"old_lot":r[2],"old_units":r[3],
            "new_units":r[4],"new_lot":r[5]} for r in triple],
           "triple_physically_completed":q20.evidence(),"triple_raw_sha":h(q20.raw()),
           "retired_after_triple":q20.log[11]["retired"],
           "positive_new_lots_after_triple":q20.log[11]["remaining"],
           "insufficient_slots_negative":22,"normal_nospill_control":small.evidence(),
           "action_cap_with_neutral_padding":bound_tests(t),"clock/test_data/official":False},
           sort_keys=True,indent=2))


if __name__=="__main__":
    main()
