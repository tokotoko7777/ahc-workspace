// Isolated short-engine test, no archived solver required.
#define AHC075_ALL_CANDIDATES
#define main exact_layers_reference_main
#include "exact_layers.cpp"
#undef main
#include <iomanip>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <stdexcept>

struct Target { int n,s; bool inv; };
Target reduce(int n,uint32_t s) {
    int f=1<<n;
    return {n,std::min(int(s),f-int(s)),2*s>uint32_t(f)};
}
constexpr std::array layouts{std::array{19,19,20},std::array{19,20,19},std::array{20,19,19}};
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
bool admissible(const Layer& a) {
    return a.cards.size()==60&&1<=a.cut&&a.cut<=(1<<20)&&
           std::all_of(a.cards.begin(),a.cards.end(),[](int x){return 1<=x&&x<=(1<<20);});
}
struct Cand {
    Layer l;
    int sum, other;
};
using Prefix=std::array<uint8_t,20>;
struct Pool {
    int n,s,cap;
    std::array<Layer,2> original;
    std::vector<Cand> kept;
    bool minsum;
    int leastW=1000;
    uint64_t checked=0, exact=0, installed=0, phash=0;
    Pool(Target t,bool minsum):n(t.n),s(t.s),cap(n==19?70:74),minsum(minsum) {
        original[0]=PrefixSearch(n,s)(true);
        original[1]=PrefixSearch(n,s)(false);
        for(const auto& c:original)insert(c.cut,c.sum(),[&]{return c;});
    }
    template<class Maker> void insert(int t,int w,Maker&& make) {
        if(minsum&&w>leastW)return;
        if(minsum&&w<leastW)kept.clear();
        leastW=std::min(w,leastW);
        int q=w-t-1;
        for(const auto& a:kept)if(a.l.cut<=t&&a.other<=q)return;
        kept.erase(std::remove_if(kept.begin(),kept.end(),[&](const auto& a){return t<=a.l.cut&&q<=a.other;}),kept.end());
        kept.push_back({make(),w,q});
        ++installed;
    }

    void complete(const Prefix& a,int sum,int rem) {
        constexpr int Z=75;
        std::array<uint32_t,2*Z+1> pad{};
        uint32_t* f=pad.data()+Z;
        f[0]=1;
        int len=0;
        for(int i=0;i<n-2;++i) {
            int z=a[i];
            for(int j=len;j>=0;--j)f[j+z]+=f[j];
            len+=z;
        }
        if(len!=sum)throw std::runtime_error("prefix length");
        std::partial_sum(f,f+sum+1,f);
        std::fill(f+sum+1,f+cap+1,f[sum]);
        const uint32_t target=s;
        int start=0;
        for(int x=1;x*2<=rem;++x) {
            while(f[start]+2*f[start-x]+f[start-2*x]<target)++start;
            const auto G=[&](int u){return f[u]+f[u-x];};
            const int Y=rem-x;
            int u=sum+x;
            for(int t=start;t<=sum+x;++t) {
                uint32_t used=G(t);
                if(used>target||G(t-Y)>target-used)break;
                uint32_t want=target-used;
                if(want==0)u=-1;
                else if(G(u)>want) {
                    int hi=u,lo=-1;
                    while(hi>lo+1) {
                        int mid=(hi+lo)/2;
                        if(G(mid)<=want)lo=mid;
                        else hi=mid;
                    }
                    u=lo;
                }
                const int v=std::min(u,t-x);
                if(G(v)!=want)continue;
                const int y=t-v;
                if(x>y||x+y>rem)throw std::runtime_error("invalid exact tail");
                ++exact;
                insert(t,sum+x+y,[&]{
                   Layer b{std::vector<int>(a.begin(),a.begin()+n-2),t};
                   b.cards.push_back(x);b.cards.push_back(y);
                   return b;
                });
            }
        }
    }

    void explore(int limit,Clock::time_point deadline) {
        if(s<=n+1||s==1<<(n-1))return;
        std::set<Prefix> seen;
        std::mt19937 rng(uint32_t(n)*0x9e3779b9u+uint32_t(s)+0x5bd1e995u);
        auto can=[&] {return checked<uint64_t(limit)&&Clock::now()<deadline;};
        auto base=[&](const Layer& w,int x,int y) {
            Prefix out{};
            int p=0;
            for(int i=0;i<n;++i)if(i!=x&&i!=y)out[p++]=uint8_t(w.cards[i]);
            return out;
        };
        auto process=[&](Prefix a) {
            int W=std::accumulate(a.begin(),a.begin()+n-2,0);
            if(W+2>cap)return;
            std::sort(a.begin(),a.begin()+n-2);
            if(!seen.insert(a).second)return;
            ++checked;
            for(int i=0;i<n-2;++i)phash=(phash^a[i])*1099511628211ULL;
            complete(a,W,cap-W);
        };
        for(const auto& w:original)
            for(int i=0;i<n&&can();++i)for(int j=i+1;j<n&&can();++j)process(base(w,i,j));
        for(int i=0;i<16*limit&&can();++i) {
            if(i%5==0) {
                Prefix a{};
                int width=2+rng()%6;
                for(int j=0;j<n-2;++j)a[j]=1+rng()%width;
                process(a);
            } else {
                const auto& b=original[rng()%2];
                int x=rng()%n,y=rng()%(n-1);
                if(y>=x)++y;
                auto a=base(b,x,y);
                int moves=1+(rng()%3==0);
                for(int j=0;j<moves;++j) {
                    int p=rng()%(n-2), q=rng()%(n-2), d=1+rng()%3;
                    if(rng()%3==0) {
                        a[p]=uint8_t(std::max(1,int(a[p])+(rng()%2?d:-d)));
                    } else if(p!=q&&a[p]>d) {a[p]-=d;a[q]+=d;}
                }
                process(a);
            }
        }
    }
};

Layer combine(const CutRequest& d,const Layer& h,const Layer& a,const Layer& b) {
    const auto apply=[&](const Layer& t,int i){return d.t[i].inv?t.complement():t;};
    auto low=compose(apply(a,1),apply(b,2));
    if(d.down)low=low.complement();
    auto out=compose(apply(h,0),low);
    return d.up?out.complement():out;
}
int main(int argc,char**argv) {
    auto start=Clock::now();
    bool minimum=argc>1&&std::string(argv[1])=="minsum";
    int limit=argc>2?std::stoi(argv[2]):384;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int n;
    Count s;
    if(!(std::cin>>n>>s)||n!=60||s==0||s>=(Count{1}<<n))return 1;
    uint64_t checked=0,hits=0,hash=0,kept=0,inst=0,join_count=0;
    int base_k;
    double sear_ms=0;
    Layer out{{},std::numeric_limits<int>::max()};
    if(s<=61) {
        out=Search{}.solve(s,start);
        base_k=out.cut;
    } else {
        std::map<std::pair<int,int>,Pool> pools;
        std::array<CutRequest,3> cuts;
        std::array<std::array<Pool*,3>,3> refs{};
        for(size_t i=0;i<layouts.size();++i) {
            cuts[i]=split(s,layouts[i]);
            for(int j=0;j<3;++j) {
                const auto& t=cuts[i].t[j];
                auto p=pools.try_emplace({t.n,t.s},t,minimum).first;
                refs[i][j]=&p->second;
            }
            for(int mask=0;mask<8;++mask) {
                auto v=combine(cuts[i],refs[i][0]->original[mask&1],refs[i][1]->original[(mask>>1)&1],refs[i][2]->original[(mask>>2)&1]);
                if(v.cut<out.cut&&admissible(v))out=std::move(v);
            }
        }
        base_k=out.cut;
        const auto deadline=start+std::chrono::milliseconds(235);
        auto exp_start=Clock::now();
        for(auto& [k,p]:pools) {
            p.explore(limit,deadline);
            checked+=p.checked;hits+=p.exact;hash=(hash^p.phash)*1099511628211ULL;
            kept+=p.kept.size();inst+=p.installed;
        }
        sear_ms=std::chrono::duration<double,std::milli>(Clock::now()-exp_start).count();
        for(size_t i=0;i<layouts.size();++i) {
            for(const auto& b:refs[i][2]->kept)for(const auto& a:refs[i][1]->kept)for(const auto& h:refs[i][0]->kept) {
                ++join_count;
                auto v=combine(cuts[i],h.l,a.l,b.l);
                if(v.cut<out.cut&&admissible(v))out=std::move(v);
            }
        }
    }
    if(!admissible(out))throw std::runtime_error("bad final");
    auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::cout<<base_k<<','<<checked<<','<<hits<<','<<hash<<','<<kept<<','<<inst<<','<<join_count<<','
             <<std::fixed<<std::setprecision(3)<<elapsed<<','<<sear_ms<<',';
    std::cout<<out.cut;
    for(int x:out.cards)std::cout<<' '<<x;
    std::cout<<'\n';
}

