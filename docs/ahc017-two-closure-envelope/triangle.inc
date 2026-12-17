
namespace triangle17 {
using P=ahc::pair_partition<3>;
struct Job{
    std::array<int,3> d{};
    std::array<int,6> e{};
    P::Answer sample;
    I64 priority=0;
};
constexpr std::array<int,3> origin{3,12,48};
static bool price(Distances& sys,std::vector<int>& x,const Job& j,std::span<const int> meta,
                  std::span<const int> weights,TP stop,envelope17::Kernel& k,P::Table& c,int style){
    assert(meta.size()==weights.size());
    std::array<int,6> before;
    for(int h=0;h<6;h++){before[h]=x[j.e[h]];x[j.e[h]]=-1;}
    bool done=true;c={};
    Tree t;
    envelope17::SingleBank s(6);
    for(int a=0;a<3&&done;a++){
        for(std::size_t u=0;u<meta.size();u++){
            if((u&7)==0&&SearchClock::now()>=stop){done=false;break;}
            if(!sys.initialize(t,meta[u],j.d[a])){done=false;break;}
            for(int i=0;i<6;i++){
                if(style)k.single(sys,t,x,j.d[a],j.e[i],s.p[i]);
                else{s.p[i].active=false;s.p[i].ok=true;s.p[i].sum=t.sum;s.p[i].count=0;}
            }
            for(int p=0;p<P::pairs;p++)if(c[a][p]<P::impossible){
                const unsigned mask=P::masks[p];
                const int m=std::countr_zero(mask),n=std::countr_zero(mask&(mask-1));
                auto v=k.evaluate(sys,t,x,j.d[a],j.e[m],j.e[n],s.p[m],s.p[n],style);
                if(v.connected)c[a][p]+=I64(weights[u])*(v.total-t.sum);
                else c[a][p]=P::impossible;
            }
        }
    }
    for(int h=0;h<6;h++)x[j.e[h]]=before[h];
    assert(P::value(c,origin)<P::impossible);
    return done;
}
static void apply(std::vector<int>& x,const Job& j,const std::array<int,3>& masks){
    assert((masks[0]|masks[1]|masks[2])==63&&!(masks[0]&masks[1])&&!(masks[0]&masks[2])&&!(masks[1]&masks[2]));
    for(int f=0;f<3;f++)for(unsigned m=masks[f];m;m&=m-1)x[j.e[std::countr_zero(m)]]=j.d[f];
}
static std::vector<int> improve(const Graph& g,const Roads& r,const std::vector<std::pair<int,int>>& xy,
                                std::vector<int> x,TP stop,int arm){
    auto& p=repair17::perf;
    const auto begin=SearchClock::now();
    auto sites=sparse17::balanced(xy);
    auto starting=repair17::plan(g,r,sites,x,std::min(stop,begin+std::chrono::milliseconds(100)));
    std::vector<Job> all;
    Distances sys(g,x);
    std::array<int,4> s{},w{};
    for(int i=0;i<4;i++){const int u=(i*sites.count)/4;s[i]=sites.source[u];w[i]=sites.weight[u];}
    std::vector<std::array<int,3>> seen;
    envelope17::Kernel kernel;
    const auto last=std::min(stop,begin+std::chrono::milliseconds(170));
    for(const auto& a:starting){
        if(all.size()>=16||SearchClock::now()>=last)break;
        for(const auto& b:starting){
            if(all.size()>=16||SearchClock::now()>=last)break;
            int k=-1,share=0;
            for(int h=0;h<2;h++){
                if(b.day[h]==a.day[0]||b.day[h]==a.day[1])++share;
                else k=h;
            }
            if(share!=1||k<0)continue;
            Job j{{a.day[0],a.day[1],b.day[k]}, {a.edge[0],a.edge[1],a.edge[2],a.edge[3],b.edge[2*k],b.edge[2*k+1]},{}};
            auto key=j.d;std::sort(key.begin(),key.end());
            if(std::find(seen.begin(),seen.end(),key)!=seen.end())continue;
            seen.push_back(key);
            P::Table c;
            if(!price(sys,x,j,s,w,last,kernel,c,1))break;
            j.sample=P::solve(c);
            j.priority=P::value(c,origin)-j.sample.value;
            all.push_back(j);
        }
    }
    std::stable_sort(all.begin(),all.end(),[](const Job& a,const Job& b){return a.priority>b.priority;});
    p.offered=all.size();
    int order[MAXV],weight[MAXV];
    std::iota(order,order+g.n,0);std::fill_n(weight,g.n,1);
    bool used[32]{};
    envelope17::Kernel eval;
    for(auto j:all){
        if(SearchClock::now()+std::chrono::milliseconds(15)>=stop)break;
        if(used[j.d[0]]||used[j.d[1]]||used[j.d[2]])continue;
        used[j.d[0]]=used[j.d[1]]=used[j.d[2]]=true;
        ++p.tried;
        P::Table c;
        if(!price(sys,x,j,{order,std::size_t(g.n)},{weight,std::size_t(g.n)},stop,eval,c,arm!=10)){
            ++p.timed_out;break;
        }
        ++p.done;p.roots+=3*g.n;
        const auto natural=P::value(c,origin);
        auto best=P::solve(c);
        const auto sp=P::value(c,j.sample.masks);
        p.sample_winner+=j.sample.masks==best.masks;
        p.sample_miss+=best.value<natural&&j.sample.masks!=best.masks;
        p.sample_regress+=sp<P::impossible&&sp>natural;
        p.potential_gain+=natural-best.value;
        if(sp<P::impossible)p.sample_gain+=natural-sp;
        if(natural==best.value)++p.no_improve;
        if(arm==8)continue;
        if(arm==9&&sp<P::impossible)best={sp,j.sample.masks};
        else if(arm==9)continue;
        if(best.masks!=origin){
            ++p.adopted;
            apply(x,j,best.masks);
            p.actual_gain+=natural-best.value;
        }
    }
    repair17::detail=eval.stats;p.run_us=repair17::micros(begin);
    return x;
}
}
