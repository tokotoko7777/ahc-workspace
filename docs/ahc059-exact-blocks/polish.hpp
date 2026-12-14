// Optional AHC059 experiment. Inject after the frozen Problem declaration.
#include <array>
#include <numeric>

struct AHC059Blocks {
    using Order=std::array<int,8>; // 2*block+orientation
    int k;
    std::array<int,16> enter{}, exit{};
    std::array<std::array<int,16>,16> bridge{};
    int cost(const Order& a) const {
        int score=enter[a[0]]+exit[a[k-1]];
        for(int i=1;i<k;++i) score+=bridge[a[i-1]][a[i]];
        return score;
    }
    Order exact() const {
        constexpr int inf=1000000;
        std::array<std::array<int,16>,256> dp;
        std::array<std::array<int8_t,16>,256> prev;
        const int full=(1<<k)-1;
        for(int mask=0;mask<=full;++mask) dp[mask].fill(inf);
        for(int a=0;a<2*k;++a) dp[1<<(a/2)][a]=enter[a];
        for(int mask=1;mask<full;++mask) for(int a=0;a<2*k;++a)
            if(dp[mask][a]!=inf) for(int b=0;b<2*k;++b) if(!(mask>>(b/2)&1)) {
                int next=mask|1<<(b/2), v=dp[mask][a]+bridge[a][b];
                if(v<dp[next][b]) dp[next][b]=v,prev[next][b]=a;
            }
        int end=0;
        for(int a=1;a<2*k;++a) if(dp[full][a]+exit[a]<dp[full][end]+exit[end]) end=a;
        Order o{};
        int mask=full;
        for(int i=k-1;i>=0;--i) {
            o[i]=end;
            if(i) {
                const int last=prev[mask][end];
                mask^=1<<(end/2);end=last;
            }
        }
        return o;
    }
    Order pair() const {
        Order best{};
        for(int i=0;i<k;++i) best[i]=2*i;
        int cur=cost(best);
        while(true) {
            Order next=best;
            int val=cur;
            auto check=[&](Order a) {const int s=cost(a);if(s<val) val=s,next=a;};
            for(int i=0;i<k;++i) {
                auto a=best; a[i]^=1; check(a);
                for(int j=i+1;j<k;++j) {
                    std::swap(a[i],a[j]);
                    for(int u=0;u<2;++u) for(int v=0;v<2;++v) {
                        a[i]^=u;a[j]^=v;check(a);a[i]^=u;a[j]^=v;
                    }
                    a=best;a[i]^=1;
                }
            }
            if(val==cur) return best;
            cur=val;best=next;
        }
    }
};

template<class Distance>
AHC059Blocks make_blocks(int k,const std::array<int,9>& bounds,const std::vector<int>& route,Distance d) {
    AHC059Blocks b{k};
    std::array<int,16> begin{}, end{};
    for(int i=0;i<k;++i) {
        begin[2*i]=end[2*i+1]=route[bounds[i]];
        begin[2*i+1]=end[2*i]=route[bounds[i+1]-1];
    }
    for(int a=0;a<2*k;++a) {
        b.enter[a]=d(route[bounds[0]-1],begin[a]);
        b.exit[a]=d(end[a],route[bounds[k]]);
        for(int z=0;z<2*k;++z) b.bridge[a][z]=d(end[a],begin[z]);
    }
    return b;
}

struct AHC059Window { int k; std::array<int,9> bounds; };
std::vector<AHC059Window> sibling_windows(const Problem& p,const std::vector<int>& v) {
    std::vector<int> where(p.c);
    for(int i=1;i<=p.c;++i) where[v[i]]=i;
    std::vector<AHC059Window> all;
    auto rec=[&](auto&& self,int l,int r)->void {
        std::vector<int> b{l};
        for(int i=l;i<r;) {
            int j=where[p.match[v[i]]];
            assert(i<j && j<r);
            self(self,i+1,j);
            i=j+1;
            b.push_back(i);
        }
        for(int i=0;i+4<int(b.size());++i)
            for(int k=4;k<=6 && i+k<int(b.size());++k) {
                AHC059Window w{k,{}};
                std::copy_n(b.begin()+i,k+1,w.bounds.begin());
                all.push_back(w);
            }
    };
    rec(rec,1,p.c+1);
    return all;
}

void polish(Problem& p,std::vector<int>& v,Clock::time_point deadline,bool exact) {
    const auto end=std::min(deadline,Clock::now()+std::chrono::milliseconds(18));
    RNG rng; rng.x=0x20261214;
    auto windows=sibling_windows(p,v);
    std::vector<int> tmp;
    int tried=0, accepted=0;
    while(!windows.empty() && Clock::now()<end) {
        const int j=rng.get()%windows.size();
        const auto [k,w]=windows[j]; ++tried;
        const auto b=make_blocks(k,w,v,[&](int x,int y) {return p.dist[x][y];});
        AHC059Blocks::Order unchanged{};
        for(int i=0;i<k;++i) unchanged[i]=2*i;
        const auto order=exact?b.exact():b.pair();
        if(b.cost(order)>=b.cost(unchanged)) {
            windows[j]=windows.back();windows.pop_back();
            continue;
        }
        ++accepted;tmp.clear();
        for(int i=0;i<k;++i) {
            const int b=order[i]/2;
            auto l=v.begin()+w[b],r=v.begin()+w[b+1];
            if(order[i]&1) tmp.insert(tmp.end(),std::make_reverse_iterator(r),std::make_reverse_iterator(l));
            else tmp.insert(tmp.end(),l,r);
        }
        std::copy(tmp.begin(),tmp.end(),v.begin()+w[0]);
        windows=sibling_windows(p,v);
    }
    std::cerr<<"polish "<<tried<<' '<<accepted<<'\n';
}
