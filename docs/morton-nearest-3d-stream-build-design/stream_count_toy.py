#!/usr/bin/env python3
"""Artificial model for staging, guard and publish only. No clocks or solver."""
from collections import Counter
from dataclasses import dataclass
from itertools import combinations
import json
import random

U32_MAX=(1<<32)-1
I32=(-(1<<31),(1<<31)-1)
CHECKED=(-(1<<30),(1<<30)-1)
GRID_BITS=5
SHAPE_KEYS={'separate-shadow','fused-shadow'}

def need(ok,label):
    if not ok: raise AssertionError(label)

class Failed(Exception):
    """Expected operation failure; never replaces resident data."""
class Meter:
    def __init__(self,stop_at=None,fail_at=None):
        self.stop_at=stop_at
        self.fail_at=fail_at
        self.trace=[]
    def event(self,what):
        i=len(self.trace)
        self.trace.append(what)
        if i==self.stop_at: raise Failed('stopped')
        if what==self.fail_at: raise MemoryError('artificial allocation failure')

@dataclass(frozen=True)
class Entry:
    p:tuple
    rank:int
    payload:str

@dataclass(frozen=True)
class Index:
    source:tuple
    warm:tuple
    records:tuple
    # (bounds, least rank/ordinal, rows)
    boxes:tuple
    metric:tuple

    def nearest(self,q):
        need(len(q)==3 and all(self.metric[0]<=a<=self.metric[1] for a in q),'query out of toy domain')
        best=None
        def offer(i):
            nonlocal best
            w=self.source[i]
            key=(sum((w.p[a]-q[a])**2 for a in range(3)),w.rank,i)
            if best is None or key<best: best=key
        for i in self.warm: offer(i)
        lower=[]
        for lo,hi,r,k,rows in self.boxes:
            d=sum((x-min(max(x,a),b))**2 for x,a,b in zip(q,lo,hi))
            lower.append((d,r,k,rows))
        for d,r,k,rows in sorted(lower):
            if best is not None and (d,r,k)>=best: break
            for i in rows: offer(i)
        need(best is not None,'empty toy index')
        return (*best,self.source[best[2]].payload)

def bbox_of(points):
    lo,hi=[],[]
    for axis in range(3):
        xs=[x[axis] for x in points]
        lo.append(min(xs));hi.append(max(xs))
    return (tuple(lo),tuple(hi))

def hull_of_pure(palette,Q=16):
    lo,hi=bbox_of(palette)
    return (tuple(x*Q for x in lo),tuple(x*Q for x in hi))

def cell(p,lo,hi):
    result=0
    for axis in range(3):
        span=hi[axis]-lo[axis]
        shift=max(0,span.bit_length()-GRID_BITS)
        t=(p[axis]-lo[axis])>>shift
        need(0<=t<1<<GRID_BITS,'bounds must be validated before indexing')
        for j in range(GRID_BITS):
            result|=((t>>j)&1)<<(3*j+axis)
    return result

class Resident:
    def __init__(self):
        point=Entry((0,0,0),0,'old')
        self.index=Index((point,),(0,),(0,),(((0,0,0),(0,0,0),0,0,(0,)),),I32)
    def rebuild(self,provider,n,cert,warm,policy,meter,metric=CHECKED):
        try:
            return self._build(provider,n,cert,warm,policy,meter,metric)
        except Failed as e:
            return str(e)
        except MemoryError:
            return 'allocation-failure'
        except RuntimeError:
            return 'producer-failure'
    def _build(self,provider,n,cert,warm,policy,m,metric):
        need(policy in SHAPE_KEYS,'wrong artificial policy')
        m.event('start')
        if type(n) is not int or not(0<n<U32_MAX):
            raise Failed('ordinal-layout')
        if n>1024:
            raise Failed('toy-length-only')
        lo,hi=cert
        if not(len(lo)==len(hi)==3 and all(type(a) is int and type(b) is int and
               metric[0]<=a<=b<=metric[1] for a,b in zip(lo,hi))):
            raise Failed('bad-certificate-range')
        if not all(type(i) is int and 0<=i<n for i in warm):
            raise Failed('bad-warm-ordinal')
        m.event('allocate:staging')
        tmp=[None]*n  # The same single staging array in both arms. Not zero scratch.
        m.event('allocate:buckets')
        bins=[None]*n
        counts=Counter()
        def count(ordinal,e):
            m.event('count:bin')
            b=cell(e.p,lo,hi)  # per-entry hook has already authenticated the range
            bins[ordinal]=b
            counts[b]+=1

        seen=0
        for e in provider():
            m.event('emit')
            if seen>=n: raise Failed('too-many-entries')
            if (not isinstance(e,Entry) or len(e.p)!=3 or
                not all(type(x) is int and metric[0]<=x<=metric[1] for x in e.p) or
                type(e.rank) is not int or not(0<=e.rank<=U32_MAX)):
                raise Failed('entry-coordinate-or-rank')
            if not all(a<=x<=b for a,x,b in zip(lo,e.p,hi)):
                raise Failed('entry-outside-certified-box')
            # Slot is an emitter order, never a caller's rank or payload.
            tmp[seen]=e
            if policy=='fused-shadow':
                count(seen,e)
            seen+=1
        if seen!=n: raise Failed('too-few-entries')
        if policy=='separate-shadow':
            for i,e in enumerate(tmp):
                count(i,e)

        m.event('shadow:begin')
        # Retain a full, real independent min/max scan in both modes. The
        # early point guard above is essential even when shadow is present.
        shadow_lo=list(tmp[0].p);shadow_hi=shadow_lo[:]
        for e in tmp:
            m.event('shadow:entry')
            for j in range(3):
                shadow_lo[j]=min(shadow_lo[j],e.p[j])
                shadow_hi[j]=max(shadow_hi[j],e.p[j])
        if (tuple(shadow_lo),tuple(shadow_hi))!=(lo,hi):
            raise Failed('shadow-box-mismatch')
        m.event('prefix')
        order=sorted(counts)
        from_=0
        intervals={}
        for bucket in order:
            intervals[bucket]=[from_,from_]
            from_+=counts[bucket]
        need(from_==n,'prefix extent')
        m.event('allocate:scatter')
        output=[None]*n
        for i,b in enumerate(bins):
            m.event('scatter')
            s=intervals[b]
            need(s[0]<=s[1]<s[0]+counts[b],'scatter past stable interval')
            output[s[1]]=i
            s[1]+=1
        m.event('allocate:boxes')
        boxes=[]
        for lo_,hi_ in intervals.values():
            m.event('merge-box')
            g=tuple(output[lo_:hi_])
            l,h=bbox_of([tmp[i].p for i in g])
            rank,ord_=min((tmp[i].rank,i) for i in g)
            boxes.append((l,h,rank,ord_,g))
        m.event('warm')
        staged=Index(tuple(tmp),tuple(warm),tuple(output),tuple(boxes),metric)
        m.event('publish')
        self.index=staged  # unique publication point; model is not concurrent
        return 'ok'

def oracle(rows,q):
    pairs=[]
    for i,e in enumerate(rows):
        x,y,z=(int(q[j])-int(e.p[j]) for j in range(3))
        pairs.append((x*x+y*y+z*z,e.rank,i,e.payload))
    return min(pairs)  # ordinal unique, hence payload fourth never breaks a tie

def recipes(pal,Q=16):
    # Standalone toy of positive composition, no contest tape or solver.
    for d in range(1,min(3,len(pal))+1):
        for cols in combinations(range(len(pal)),d):
            for cuts in combinations(range(1,Q),d-1):
                spans=(0,)+cuts+(Q,)
                weights=tuple(b-a for a,b in zip(spans,spans[1:]))
                v=tuple(sum(w*pal[j][k] for j,w in zip(cols,weights)) for k in range(3))
                # intentionally nonunique rank, and RMAX is a legitimate rank
                # payload must still follow stable source ordinal, not rank.
                key=U32_MAX if sum(cols)%2==0 else 5+weights[0]%2
                yield Entry(v,key,repr((cols,weights)))

def src(entries):
    return lambda:iter(entries)

def validate(entries,cert,warm,qs,metric=CHECKED):
    built=[]
    for policy in sorted(SHAPE_KEYS):
        r=Resident();m=Meter()
        need(r.rebuild(src(entries),len(entries),cert,warm,policy,m,metric)=='ok','valid rebuild')
        need(m.trace.count('shadow:entry')==len(entries) and
             m.trace.count('count:bin')==len(entries) and
             m.trace.count('emit')==len(entries),'both arms keep full count and shadow')
        expect=tuple(sorted(range(len(entries)),key=lambda i:(cell(entries[i].p,*cert),i)))
        need(r.index.records==expect,'stable scatter order')
        need(all(r.index.nearest(q)==oracle(entries,q) for q in qs),'exact query/tie/payload')
        built.append(r.index)
    need(built[0]==built[1],'same complete scratch and all query semantics')

def main():
    rng=random.Random(0x486c01)
    nominal=[]
    for ka in (1,2,3):
        for j in range(4):
            pal=[(1,3,5) if j==0 else tuple(rng.randrange(0,100001) for _ in range(3)) for _ in range(ka)]
            table=list(recipes(pal))
            q=[tuple(rng.randrange(0,1600001) for _ in range(3)) for _ in range(19)]
            q += [table[0].p,table[-1].p]
            need(hull_of_pure(pal)==bbox_of([e.p for e in table]),'pure endpoint bbox proof')
            nominal.append((table,hull_of_pure(pal),tuple(range(ka)),q,CHECKED))
    # No sentinel trick: all same point, all maximum rank, distinct payloads,
    # warm presents the last ordinal first; final winner is source ordinal 0.
    allsame=[Entry((42,43,44),U32_MAX,str(i)) for i in range(40)]
    nominal.append((allsame,bbox_of([e.p for e in allsame]),(39,38),[(42,43,44),(41,43,44)],CHECKED))
    for metric in (CHECKED,I32):
        low,high=metric
        lo=(low,low,low);hi=(high,high,high)
        v=[Entry(lo,9,'lower corner'),Entry(hi,U32_MAX,'upper corner'),
           Entry((0,0,0),9,'mid'),Entry(lo,9,'other lower payload')]
        nominal.append((v,(lo,hi),(3,1),[lo,hi,(1,3,5),(-1,-3,-5)],metric))
    # Loose/too narrow certificate, invalid input counts, ordinal/payload,
    # simulated producer failure and fake allocation all preserve old index.
    entries=[Entry((0,0,0),7,'a'),Entry((8,16,32),U32_MAX,'b'),
             Entry((7,15,31),7,'c'),Entry((8,16,32),U32_MAX,'other b')]
    cert=bbox_of([e.p for e in entries])
    warm=(3,0)
    def err_src():
        yield entries[0]
        raise RuntimeError('only a fictional producer error')
    bad=[
        ('tight-box',src([entries[1]]),(1,((0,0,0),(7,16,32)),()),'entry-outside-certified-box'),
        ('loose-box',src(entries),(4,((0,0,0),(9,16,32)),warm),'shadow-box-mismatch'),
        ('width',src(entries),(4,((CHECKED[0]-1,0,0),(8,16,32)),warm),'bad-certificate-range'),
        ('warm',src(entries),(4,cert,(4,)),'bad-warm-ordinal'),
        ('short',src(entries[:2]),(4,cert,warm),'too-few-entries'),
        ('long',src(entries),(3,cert,(0,)),'too-many-entries'),
        ('invalid-entry',src([Entry((0,0,0),-1,'bad rank')]),(1,cert,()),'entry-coordinate-or-rank'),
        ('metric-entry',src([Entry((1<<30,0,0),1,'too wide')]),(1,cert,()),'entry-coordinate-or-rank'),
        ('reserved-count',src(entries),(U32_MAX,cert,()),'ordinal-layout'),
        ('producer',err_src,(4,cert,warm),'producer-failure')]
    events,alloc,bad_checks=0,0,0
    for p in sorted(SHAPE_KEYS):
        for label,provider,b_args,status in bad:
            first=Resident();old=first.index;m=Meter()
            need(first.rebuild(provider,*b_args,p,m)==status,'wrong failure '+label)
            need(first.index is old and first.index.nearest((0,0,0))[3]=='old','old index lost on failure '+label)
            if label in ('tight-box','invalid-entry','metric-entry'):
                need('count:bin' not in m.trace,'wrote bins before rejecting outside point')
            if label in ('reserved-count','width','warm'):
                need(not any(tag.startswith('allocate:') for tag in m.trace),'input guard occurred after allocation')
            bad_checks+=1
        first=Resident();x=Meter()
        need(first.rebuild(src(entries),4,cert,warm,p,x)=='ok','failure tape not really valid')
        for i,_ in enumerate(x.trace):
            first=Resident();old=first.index
            need(first.rebuild(src(entries),4,cert,warm,p,Meter(stop_at=i))=='stopped','missed stop')
            need(first.index is old,'partial publish at stop')
            events+=1
        for f in x.trace:
            if f.startswith('allocate:'):
                first=Resident();old=first.index
                need(first.rebuild(src(entries),4,cert,warm,p,Meter(fail_at=f))=='allocation-failure','fault not detected')
                need(first.index is old,'partial publish at allocation failure')
                alloc+=1
    for args in nominal: validate(*args)
    print(json.dumps({'scope':'artificial model only; no C++/clock/solver/timing/data',
                      'valid_artificial_fixtures':len(nominal),'queries_per_arm':sum(len(x[3]) for x in nominal),
                      'failures_checked_both_arms':bad_checks,'stop_events_checked_both_arms':events,
                      'allocation_faults_checked_both_arms':alloc,
                      'work_contract':'each arm generates each point once, counts each once and scans N shadow entries'},
                     sort_keys=True,indent=2))

if __name__=='__main__':main()
