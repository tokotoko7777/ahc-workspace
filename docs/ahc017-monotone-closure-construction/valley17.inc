#ifndef AHC017_VALLEY
#define AHC017_VALLEY 0
#endif
namespace valley17 {
struct Stats{int uphill=0,lowered=0,transition=0,nonzero=0,restored=0,allowed=0;I64 losses=0,gains=0,min_window=0;} stats;
struct Window {
    static constexpr int history_size=384;
    std::array<I64,history_size> history{};
    int filled=0,next=0,phase=0;
    I64 scale=0,limit=0;
    unsigned area=0;
    std::vector<int> taboo;
    SearchRng rng{0x2353415be969b7dbull};
    explicit Window(int m):taboo(AHC017_VALLEY>=2?m:0) {}
    void record(I64 z) {
        if(z<=0||phase!=0)return;
        history[next++]=z;
        if(next>=history_size)next=0;
        filled=std::min(history_size,filled+1);
    }
    void open(int pivot,int next_day,const Graph& g,const std::vector<int>& dates) {
        phase=1;stats.transition++;
        if(filled<8)return;
        const int median=filled/2;
        std::nth_element(history.begin(),history.begin()+median,history.begin()+filled);
        scale=std::max<I64>(1,history[median]);
        limit=scale*4;
        if constexpr(AHC017_VALLEY>=2) {
            I64 counts[32]{};
            const auto q=g.e[pivot];
            for(int u:{q.a,q.b})for(int j=g.off[u];j<g.off[u+1];++j){
                auto e=g.adj[j].id;
                counts[dates[e]]+=4;
                int v=g.adj[j].to;
                for(int k=g.off[v];k<g.off[v+1];++k)++counts[dates[g.adj[k].id]];
            }
            int pair[32];std::iota(pair,pair+g.d,0);
            std::sort(pair,pair+g.d,[&](int a,int b){return std::pair(counts[a],a)>std::pair(counts[b],b);});
            area=(1u<<dates[pivot])|(1u<<next_day);
            for(int i=0;i<std::min(g.d,4)&&__builtin_popcount(area)<3;++i)area|=1u<<pair[i];
        }
    }
    I64 edge_limit(const Proposal& p,int rounds,I64 excess)const{
        if(phase!=1||excess>=limit||!scale)return 0;
        if constexpr(AHC017_VALLEY>=2)
            if(((area>>p.da&1u)==0)||((area>>p.db&1u)==0)||
               taboo[p.a]>rounds||(p.swap&&taboo[p.b]>rounds))return 0;
        return std::min(scale*2,limit-excess);
    }
    bool admit(I64 d,I64 bound) {
        if(d<=0||d>bound||bound==0)return false;
        // Rational, deterministic acceptance to avoid exp/float in the loop.
        return (rng.next()%(std::uint64_t(scale+d)))<std::uint64_t(scale);
    }
    void accepted(const Proposal& p,int rounds) {
        if constexpr(AHC017_VALLEY>=2){
            taboo[p.a]=rounds+94;
            if(p.swap)taboo[p.b]=rounds+94;
        }
    }
};
}
