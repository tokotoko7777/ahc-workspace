#!/usr/bin/env python3
"""Freeze own legacy kernel and one reproducible precomputed-tape adapter."""
import argparse
from hashlib import sha256
from pathlib import Path

EXPECTED_TU='5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4'
EXPECTED_KERNEL='9b85b31dfb108eb810ccf65c944aad5e60ed1fbbded9633c3d2ae32123e344c7'

def one(s, old, new):
    if s.count(old)!=1:
        raise ValueError('expected exactly one old fragment: '+old)
    return s.replace(old,new)

def adapt(s):
    # Change input/warm ingestion, not Morton cell assignment, matching keys,
    # tile construction or query branching. No ordinal lookup in hot loops.
    s=s[s.index('struct CountedGrid{'):]
    s=one(s,'struct CountedGrid{','struct CountedTapeGrid{')
    s=one(s,'    const std::vector<P>& raw;',
          '    const std::vector<BenchEntry>& raw;\n    const std::vector<Rank>& warm;')
    start=s.index('    CountedGrid(')
    end=s.index('        // Trivial arrays',start)
    s=s[:start]+'''    CountedTapeGrid(const std::vector<BenchEntry>& c,const std::vector<Rank>& hot,
                    Watch& w,GridStats& stats):raw(c),warm(hot),watch(w),s(stats){
        watch.poll("deadline-grid-init");
        need(!c.empty()&&c.size()<=200000,"tape-size");
        mesh=c.size();
        P hi=c[0].p;base=c[0].p;
        for(const auto& a:c)for(int j=0;j<3;++j){
            need(0<=a.p[j]&&a.p[j]<=1600000,"tape-range");
            base[j]=std::min(base[j],a.p[j]);hi[j]=std::max(hi[j],a.p[j]);
        }
        for(int j=0;j<3;++j)
            shift[j]=std::max(0,static_cast<int>(std::bit_width(unsigned(hi[j]-base[j])))-GRID_BITS);
'''+s[end:]
    start=s.index('        auto add=[&]')
    end=s.index('        need(n==mesh',start)
    s=s[:start]+'''        for(const auto& r:c){
            const Rank key=r.rank;const int q=cell(r.p);
            need(n<mesh&&key!=RMAX,"tape-grid-add");
            tmp[n]={r.p,key};ids[n++]=q;++leaf[q].count;
            gbox_add(at(GRID_BITS,q).b,r.p,r.p,key);
            ++s.recipes;step("deadline-grid-count");
        }
'''+s[end:]
    start=s.index('    Recipe closest(P q)')
    return s[:start]+'''    Best closest_scaled(P q){
        Best b;
        for(Rank i:warm){
            const auto& x=raw[i];
            offer(x.p,x.rank,q,b);
        }
        visit(0,0,bound(at(0,0).b,q),q,b);
        need(b.rank!=RMAX,"tape-grid-query-empty");
        return b;
    }
};
'''

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tu',type=Path)
    p.add_argument('kernel',type=Path)
    p.add_argument('directory',type=Path)
    args=p.parse_args()
    tu=args.tu.read_bytes()
    kernel=args.kernel.read_bytes()
    assert sha256(tu).hexdigest()==EXPECTED_TU
    assert sha256(kernel).hexdigest()==EXPECTED_KERNEL
    offset=tu.index(kernel)
    assert tu.count(kernel)==1
    region=tu.index(b'namespace q16medium48 {\n')
    assert region<offset
    prefix=tu[region:offset]
    expected={ 'q16-legacy-prefix.inc':prefix,
               'q16-legacy-original.inc':kernel,
               'q16-legacy-precomputed.inc':adapt(kernel.decode('ascii')).encode('ascii') }
    for key,val in expected.items():
        path=args.directory/key
        # Safe independent comparison with frozen copy. No overwrite.
        if path.exists():
            assert path.read_bytes()==val
        else:
            with path.open('xb') as o:
                o.write(val)

if __name__=='__main__':
    main()
