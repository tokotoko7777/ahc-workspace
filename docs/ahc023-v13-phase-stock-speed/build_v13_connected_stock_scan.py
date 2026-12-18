"""Three isolated fixed-work arms, reusing the warm stage's exact SIMD row scan."""
from pathlib import Path
import hashlib
H=lambda b:hashlib.sha256(b).hexdigest()
p=Path('pub/candidate_composed_v3.cpp');raw=p.read_bytes()
assert H(raw)=='61cf09be33440a938683012a0555984365b207d495b73d28886602b197515b12'
root=raw.decode()
def sub(s,a,b):
    assert s.count(a)==1,a
    return s.replace(a,b)
for mode,label in enumerate(('orig32','compact16','simd16')):
    s=root;a=s.index('struct ConnectedPhases{');b=s.index('} // namespace season23',a);x=s[a:b]
    if mode:
        x=sub(x,'    int stock[Q][Q]{},slots[Q][Q]{},value[Q]{},touch[Q]{},count=0,score=0,optimum=0;',
          '''    int stock[Q][Q]{},value[Q]{},touch[Q]{},count=0,score=0,optimum=0;
    uint16_t slots[Q][Q]{};''')
        x=sub(x,'''        slots[d][left]+=x;
        assert(slots[d][left]>=0);''','''        const int next=int(slots[d][left])+x;
        assert(0<=next&&next<=g.n-1);
        slots[d][left]=uint16_t(next);''')
        x=sub(x,'    int row(int d,const int* sl)const{','    template<class Int> int row(int d,const Int* sl)const{')
    if mode==2:
        x=sub(x,'    uint16_t slots[Q][Q]{};', '''    uint16_t slots[Q][Q]{};
    const monotone_stock::Scan<Q>* const sameStock;
    uint64_t scoreChecks=0;''')
        x=sub(x,'explicit ConnectedPhases(const State& source,int mode=0):g(source.g),dates(source.access),best(dates) {',
          '''explicit ConnectedPhases(const State& source,int mode=0):g(source.g),dates(source.access),best(dates),sameStock(source.prefix) {''')
        x=sub(x,'            const int d=touch[i],ans=row(d,slots[d]);','''            const int d=touch[i],ans=sameStock[d].value(d,stock[d],slots[d],g.n-1);
#ifdef AHC023_PHASESCAN_AUDIT
            ++scoreChecks;
            assert(ans==row(d,slots[d]));
#endif''')
        x=sub(x,"<<cacheNodes<<'\\n';",'''<<cacheNodes
#ifdef AHC023_PHASESCAN_AUDIT
            <<" phase_row_checks="<<scoreChecks
#endif
            <<'\\n';''')
    s=s[:a]+x+s[b:]
    if mode==2:
        p=Path('src/v13_candidate_phase_stock_scan.cpp');p.write_text(s)
        print(p,H(p.read_bytes()))
    a=s.index('namespace monotone_stock {');b=s.index('} // namespace season23',a)+len('} // namespace season23')
    slim='''#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#if defined(__SSE2__) && !defined(AHC23_FORCE_SCALAR_STOCK)
#include <emmintrin.h>
#endif
'''+s[a:b]+'''
int main(int argc,char** argv){
    using namespace season23;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;if(!g.read()||g.n<2||g.t<2)return 1;
    const bool audit=argc>1?stoi(argv[1])!=0:false;
    const int warm=argc>2?stoi(argv[2]):-20000;
    const int connected=argc>3?stoi(argv[3]):-50000;
    assert(warm<0&&connected<0);
    Search search(g);search.run(warm,7,audit);
    const auto t=Clock::now();
    ConnectedPhases z(search.s,2);
    auto a=z.optimize(connected,3,audit);
    const auto elapsed=chrono::duration_cast<chrono::microseconds>(Clock::now()-t).count();
    cerr<<" connected_profile_us="<<elapsed<<'\\n';
    cout<<a.size()<<'\\n';for(auto [j,v,p]:a)cout<<j+1<<' '<<v/g.w<<' '<<v%g.w<<' '<<p<<'\\n';
}
'''
    p=Path('src/v13_phase_stock_scan_'+label+'.cpp');p.write_text(slim);print(p,H(p.read_bytes()))
