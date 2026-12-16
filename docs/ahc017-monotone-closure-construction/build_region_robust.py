#!/usr/bin/env python3
"""Screen moves that only improve through cancellation between counted spatial regions."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
key='namespace floor17 {\nstruct Floor'
assert s.count(key)==1
s=s.replace(key,'''#ifndef AHC017_RISK
#define AHC017_RISK 0
#endif
namespace risk17 {
struct Log{int considered=0,opposing=0,region_flip=0,veto=0,gain=0;I64 waived=0;} log;
}
namespace floor17 {
struct Floor''')
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra){''','''TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra,
    const std::vector<std::pair<int,int>>& xy){''')
put('''    const unsigned full=(1u<<n)-1;''','''    const unsigned full=(1u<<n)-1;
    std::array<unsigned char,20> region{};
    if constexpr(AHC017_RISK)for(int j=0;j<n;++j){
        const auto [x,y]=xy[sites.source[j]];
        region[j]=2*(x>=500)+(y>=500);
    }''')
put('''        bool ok=true,abort=false;
        auto term''','''        bool ok=true,abort=false;
        I64 by_reg[4]{},by_day[2]{};
        auto term''')
put('''            delta+=v;
            current_lower+=v-lower[j]->term[i];''','''            delta+=v;
            if constexpr(AHC017_RISK){by_reg[region[i]]+=v;by_day[j]+=v;}
            current_lower+=v-lower[j]->term[i];''')
put('''        if(abort)++proof.exact_prefix;
        else ++proof.complete;
        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){''','''        if(abort)++proof.exact_prefix;
        else ++proof.complete;
        bool veto=false;
        if constexpr(AHC017_RISK)if(ok&&!abort&&delta<0){
            ++risk17::log.considered;
            const bool opposing=(by_day[0]>0&&by_day[1]<0)||(by_day[0]<0&&by_day[1]>0);
            const bool masked=opposing&&2*(-delta)<std::min(std::llabs(by_day[0]),std::llabs(by_day[1]));
            risk17::log.opposing+=masked;
            int flip=0;
            for(int q=0;q<4;++q)flip+=delta-by_reg[q]>=0;
            risk17::log.region_flip+=flip>0;
            if(AHC017_RISK==1)veto=flip>0;
            if(AHC017_RISK==2)veto=masked&&flip>0;
            if(AHC017_RISK==3)veto=flip>=2||(masked&&std::count_if(by_reg,by_reg+4,[](I64 s){return s<0;})<2);
            if(AHC017_RISK==4){
                const bool east=by_reg[2]+by_reg[3]>=0||by_reg[0]+by_reg[1]>=0;
                const bool north=by_reg[0]+by_reg[2]>=0||by_reg[1]+by_reg[3]>=0;
                veto=masked&&east&&north;
            }
            if(veto){++risk17::log.veto;risk17::log.waived-=delta;}
        }
        if(!ok||abort||veto||delta>0||(delta==0&&(rng.next()&3)!=0)){''')
s=s[:lo]+t+s[hi:]
a='floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)'
assert s.count(a)==1
s=s.replace(a,a[:-1]+',xy)')
a='''    std::uint64_t hash=1469598103934665603ULL;'''
assert s.count(a)==1
s=s.replace(a,'''    const auto& rr=risk17::log;
    std::cerr<<"risk_checked="<<rr.considered<<" risk_cancel="<<rr.opposing<<" risk_flip="<<rr.region_flip
             <<" risk_veto="<<rr.veto<<" risk_waived="<<rr.waived<<' ';
'''+a)
(p/'engine-region-robust.cpp').write_text(s)
