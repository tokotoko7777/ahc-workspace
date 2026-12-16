#!/usr/bin/env python3
"""Shadow all-day receiver assignment using feasible weighted replacement paths."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-neutral-receiver-shadow.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
reserve=(p/'warm_route_reserve.inc').read_text()
put('#ifndef AHC017_NEUTRAL_SHADOW',reserve+'''
#ifndef AHC017_RECEIVER_UPPER
#define AHC017_RECEIVER_UPPER 1
#endif
namespace recvupper17 {
constexpr I64 bad=I64(1ll)<<56;
struct Counters{int estimated=0,global=0,local=0,outside=0,less_local=0,finite_all=0,finite_local=0;} stat;
I64 min_assign(const I64 cost[][8],int nd,int full){
    I64 next[8],dp[8];
    std::fill_n(dp,8,bad);dp[0]=0;
    for(int j=0;j<nd;++j){
        std::copy_n(dp,8,next);
        for(int m=0;m<=full;++m)if(dp[m]<bad)
            for(int h=full^m;h;h=(h-1)&(full^m))
                if(cost[j][h]<bad)next[m|h]=std::min(next[m|h],dp[m]+cost[j][h]);
        std::copy_n(next,8,dp);
    }
    return dp[full];
}
}
#ifndef AHC017_NEUTRAL_SHADOW''')
put('    std::vector<Tree> unrestricted;\n    explicit PathGuide', '''    std::vector<Tree> unrestricted;
    std::vector<warmreserve17::Pair> detour;
    explicit PathGuide''')
put('''            assert(good);sampled[i]=s.source[i];
        }
        return true;''','''            assert(good);sampled[i]=s.source[i];
        }
        if constexpr(AHC017_RECEIVER_UPPER)if(detour.empty()){
            const auto& g=sys.g;
            std::vector<int> order(g.m);std::iota(order.begin(),order.end(),0);
            const auto end=AHC017_FIXED_PROPOSALS?SearchClock::now()+std::chrono::seconds(10):
              std::min(stop,SearchClock::now()+std::chrono::milliseconds(100));
            detour=warmreserve17::make(g,unrestricted,s.count,order,end);
        }
        return true;''')
put('''        if(w.q<2){w.q=0;return w;}
        // Include a potential victim''','''        if constexpr(AHC017_RECEIVER_UPPER){
            using namespace recvupper17;
            I64 full[32][8]{}, chosen[2][8]{};
            std::fill_n(chosen[0],8,bad);std::fill_n(chosen[1],8,bad);
            int num=0;
            for(int d=0;d<r.d;++d)if(d!=src&&load[d]<r.k){
                I64 weight[3]{};
                for(int i=0;i<s.count;++i){
                    const auto& tree=current[d*s.count+i];
                    for(int k=0;k<selected;++k){
                        const int e=w.edge[k];const auto z=g.e[e];
                        const int child=tree.parent[z.a]==e?z.a:tree.parent[z.b]==e?z.b:-1;
                        if(child>=0)weight[k]+=I64(s.weight[i])*(tree.tout[child]-tree.tin[child]);
                    }
                }
                for(int mask=1;mask<(1<<selected);++mask){
                    if(__builtin_popcount(unsigned(mask))>r.k-load[d]){full[num][mask]=bad;continue;}
                    I64 sum=0;
                    for(unsigned z=mask;z;z&=z-1){
                        int k=__builtin_ctz(z),e=w.edge[k];
                        if(!weight[k])continue;
                        int len=INF_D;
                        for(const auto& path:detour[e])if(path.length<INF_D){
                            bool ok=true;
                            for(int ed:path.ids){
                                if(x[ed]==d){ok=false;break;}
                                for(unsigned h=mask;h;h&=h-1)if(ed==w.edge[__builtin_ctz(h)]){ok=false;break;}
                                if(!ok)break;
                            }
                            if(ok)len=std::min(len,path.length);
                        }
                        if(len>=INF_D){sum=bad;break;}
                        sum+=I64(std::max(0,len-g.e[e].w))*weight[k];
                    }
                    full[num][mask]=sum;
                }
                if(d==day[0])std::copy_n(full[num],8,chosen[0]);
                if(d==day[1])std::copy_n(full[num],8,chosen[1]);
                ++num;
            }
            const int menu=(1<<selected)-1;
            const I64 gsum=min_assign(full,num,menu),lsum=min_assign(chosen,2,menu);
            const I64 guaranteed=best/(selected==2?3:2);
            assert(gsum<=lsum);
            ++stat.estimated;stat.finite_all+=gsum<bad;stat.finite_local+=lsum<bad;
            stat.global+=gsum<guaranteed;stat.local+=lsum<guaranteed;
            stat.outside+=gsum<guaranteed&&lsum>=guaranteed;
            stat.less_local+=gsum<lsum;
        }
        if(w.q<2){w.q=0;return w;}
        // Include a potential victim''')
put('''    const auto& nr=neutral17::stat;''','''    const auto& ru=recvupper17::stat;
    std::cerr<<"receiver_upper_checked="<<ru.estimated<<" receiver_upper_global="<<ru.global
             <<" receiver_upper_local="<<ru.local<<" receiver_upper_outside="<<ru.outside
             <<" receiver_upper_finite_all="<<ru.finite_all<<" receiver_upper_finite_local="<<ru.finite_local
             <<" receiver_upper_less="<<ru.less_local<<" receiver_upper_paths="<<warmreserve17::stats.first
             <<" receiver_upper_alts="<<warmreserve17::stats.second<<' ';
    const auto& nr=neutral17::stat;''')
(p/'engine-receiver-upper-shadow.cpp').write_text(s)
