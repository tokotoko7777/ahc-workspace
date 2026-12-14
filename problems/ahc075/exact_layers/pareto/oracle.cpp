// AHC075 offline structural incidence probe. Building witnesses is shared
// across inputs for speed; timings are NOT for an online contest solver.
// Use the public exact_layers.cpp unmodified.
#define AHC075_ALL_CANDIDATES
#define main exact_layers_reference_main
#include "exact_layers.cpp"
#undef main
#include <iomanip>
#include <string>
#include <limits>
#include <stdexcept>
#include <cmath>
constexpr int WMAX=74;
struct Witness {
    uint8_t sum=255;
    std::array<uint8_t,20> a{};
};
struct Profile {
    std::array<Witness,WMAX+2> t; // indexed by threshold+1
    uint64_t hits=0;
    std::vector<Layer> frontier;
    int minW=255;
    void finalize(int n) {
        int best_e=255;
        for(int u=0;u<int(t.size());++u) {
            if(t[u].sum==255) continue;
            int e=int(t[u].sum)-u+1;
            if(e>=best_e) continue;
            best_e=e;
            minW=std::min(minW,int(t[u].sum));
            frontier.push_back({std::vector<int>(t[u].a.begin(),t[u].a.begin()+n),u-1});
        }
        if(frontier.empty())throw std::runtime_error("coverage");
    }
};
struct Target { int n,s; bool inv; };
Target reduce(int n,uint32_t s) {
    int f=1<<n;
    return {n,std::min(int(s),f-int(s)),2*s>uint32_t(f)};
}
struct Probe {
    int n, cap;
    std::array<uint8_t,20> a{};
    std::array<std::array<uint32_t,WMAX+1>,21> ways{};
    std::vector<int> index;
    std::vector<Profile> p;
    uint64_t leaves=0, visits=0, changes=0;
    Probe(int n):n(n),cap(n==19?70:74),index((1<<(n-1))+1,-1) {}
    void add(int s) {
        if(index[s]>=0)return;
        index[s]=int(p.size());
        p.emplace_back();
    }
    void record(int u,int w,int s) {
        const int id=index[s];
        if(id<0)return;
        Profile& v=p[id];
        ++v.hits;
        auto& dst=v.t[u];
        if(w>=dst.sum)return;
        ++changes;
        dst.sum=w;
        dst.a=a;
    }
    void dfs(int d,int sum,int least) {
        ++visits;
        if(d==n) {
            ++leaves;
            if(index[0]>=0)record(0,sum,0);
            const auto& f=ways[n];
            uint32_t cdf=0, half=1u<<(n-1);
            for(int t=0;t<=sum;++t) {
                cdf+=f[t];
                if(cdf>half)break;
                record(t+1,sum,cdf);
            }
            return;
        }
        const auto& from=ways[d];
        auto& to=ways[d+1];
        for(int w=least;sum+(n-d)*w<=cap;++w) {
            a[d]=w;
            std::fill_n(to.begin(),sum+w+1,0u);
            for(int i=0;i<=sum;++i) {
                to[i]+=from[i];
                to[i+w]+=from[i];
            }
            dfs(d+1,sum+w,w);
        }
    }
    void run() {
        auto t=Clock::now();
        ways[0][0]=1;
        dfs(0,0,1);
        for(auto& b:p)b.finalize(n);
        uint64_t matches=0,single=0,narrow=0,totalf=0, largest=0,multi=0;
        for(const auto& b:p) {
            uint64_t k=b.frontier.size();
            uint64_t w=std::count_if(b.frontier.begin(),b.frontier.end(),[&](const auto& l){return l.sum()==b.minW;});
            matches+=b.hits;
            single+=(k==1);
            multi+=(w>1);
            totalf+=k;
            largest=std::max(largest,k);
            narrow+=(w==k);
        }
        std::cerr<<"n="<<n<<" targets="<<p.size()<<" leaves="<<leaves<<" visits="<<visits<<" matches="<<matches
                 <<" point_updates="<<changes<<" front_size_1="<<single<<" only_minW="<<narrow<<" multiple_minW="<<multi
                 <<" total_front="<<totalf<<" max_front="<<largest<<" elapsed_ms="
                 <<std::chrono::duration<double,std::milli>(Clock::now()-t).count()<<'\n';
    }
    const Profile& get(int s) const {
        if(index[s]<0) throw std::runtime_error("unknown target");
        return p[index[s]];
    }
};
constexpr std::array layouts{std::array{19,19,20},std::array{19,20,19},std::array{20,19,19}};
struct Request {
    std::string group;
    int id;
    Count s;
};
struct CutRequest {
    bool up,down;
    std::array<Target,3> t;
};
CutRequest split(Count s,const std::array<int,3>& a) {
    constexpr Count full=Count{1}<<60;
    bool up=s>full/2;
    const Count r=std::min(s,full-s);
    int lbits=a[1]+a[2]+1;
    Count L=Count{1}<<lbits;
    Count z=r&(L-1);
    bool down=z>L/2;
    if(down)z=L-z;
    return {up,down,{reduce(a[0],r>>lbits),reduce(a[1],z>>a[2]),reduce(a[2],z&((1u<<a[2])-1))}};
}
struct JoinResults {
    Layer minW,pareto;
    uint64_t calls;
    uint8_t diffMask;
};
JoinResults optimize(Count s,const std::array<Probe,2>& a) {
    JoinResults j{{{},std::numeric_limits<int>::max()},{},0,0};
    j.pareto.cut=j.minW.cut;
    if(s<=61) {
        j.minW=j.pareto=Search{}.solve(s,Clock::now());
        return j;
    }
    uint8_t lastMask=0;
    auto is_legal=[](const Layer& l){
        return l.cards.size()==60&&1<=l.cut&&l.cut<=(1<<20)&&
           std::all_of(l.cards.begin(),l.cards.end(),[](int x){return 1<=x&&x<=(1<<20);});
    };
    for(const auto& shape:layouts) {
        auto d=split(s,shape);
        std::array<const Profile*,3> q;
        for(int i=0;i<3;++i)q[i]=&a[d.t[i].n-19].get(d.t[i].s);
        const auto apply=[&](const Layer& t,int i){
            return d.t[i].inv?t.complement():t;
        };
        for(const auto& b:q[2]->frontier)for(const auto& l:q[1]->frontier) {
            auto lo=compose(apply(l,1),apply(b,2));
            if(d.down)lo=lo.complement();
            for(const auto& h:q[0]->frontier) {
                ++j.calls;
                auto p=compose(apply(h,0),lo);
                if(d.up)p=p.complement();
                if(!is_legal(p))throw std::runtime_error("compose failed the proven bound");
                uint8_t mask=(h.sum()>q[0]->minW)+2*(l.sum()>q[1]->minW)+4*(b.sum()>q[2]->minW);
                if(p.cut<j.pareto.cut) {
                    lastMask=mask;
                    j.pareto=p;
                }
                if(mask==0&&p.cut<j.minW.cut)j.minW=p;
            }
        }
    }
    j.diffMask=lastMask;
    return j;
}
void show(const Layer& l) {
    std::cout<<l.cut;
    for(int w:l.cards)std::cout<<' '<<w;
}
uint64_t count(const Layer& a) {
    int lim=a.cut;
    std::vector<uint64_t> ways(lim+1);
    ways[0]=1;
    for(int w:a.cards)for(int i=lim;i>=w;--i)ways[i]+=ways[i-w];
    return std::accumulate(ways.begin(),ways.end(),uint64_t(0));
}
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    // Fixture where a minimum sum alone misses an improved complement.
    Layer ha{{1,2},1},b0{{1,1,1,5},1},b1{{1,1,3,3},2};
    const auto f0=compose(ha,b0),f1=compose(ha,b1);
    if(f0.cut!=17||f1.cut!=17||count(f0)!=36||count(f1)!=36
       ||f0.complement().cut!=33||f1.complement().cut!=32
       ||count(f0.complement())!=92||count(f1.complement())!=92)
        throw std::runtime_error("complement fixture disagreement");
    int M;
    std::cin>>M;
    std::vector<Request> rows(M);
    for(auto& r:rows)std::cin>>r.group>>r.id>>r.s;
    std::array probes{Probe(19),Probe(20)};
    for(const auto& r:rows) {
        for(const auto& n:layouts)
            for(const auto& t:split(r.s,n).t)probes[t.n-19].add(t.s);
    }
    for(auto& q:probes)q.run();
    std::cout<<"group,id,S,base_ms,compose_calls,pareto_mask,base_sol,minW_sol,pareto_sol\n";
    for(const auto& r:rows) {
        auto start=Clock::now();
        auto base=Search{}.solve(r.s,start);
        double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        auto j=optimize(r.s,probes);
        if(j.pareto.cut>std::min(j.minW.cut,base.cut))throw std::runtime_error("bad frontier");
        std::cout<<r.group<<','<<r.id<<','<<r.s<<','<<std::fixed<<std::setprecision(3)<<elapsed<<','
                 <<j.calls<<','<<int(j.diffMask)<<',';
        show(base);std::cout<<',';show(j.minW);std::cout<<',';show(j.pareto);std::cout<<'\n';
    }
}

