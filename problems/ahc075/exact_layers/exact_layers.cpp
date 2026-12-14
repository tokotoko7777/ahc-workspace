#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <bitset>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <utility>
#include <tuple>
#include <vector>

using Count=std::uint64_t;
using Clock=std::chrono::steady_clock;
struct Layer {
    std::vector<int> cards;
    int cut;
    int sum() const { return std::accumulate(cards.begin(),cards.end(),0); }
    Layer complement() const { return {cards,sum()-cut-1}; }
};

// Construct small exact counts by bounded, sorted prefix enumeration.
class PrefixSearch {
    int n, cap;
    uint32_t need;
    std::array<int,20> cards{};
    std::array<std::array<uint32_t,75>,20> ways{};
    int threshold=0;

    bool finish(int sum) {
        std::array<uint32_t,75> cdf;
        std::partial_sum(ways[n-1].begin(),ways[n-1].begin()+sum+1,cdf.begin());
        // u=k-w, where w is the last card. Try k ascending. As k grows,
        // the missing count never increases, so u is nonincreasing.
        int u=sum;
        for(int k=0;k<=sum&&cdf[k]<=need;++k) {
            auto want=need-cdf[k];
            while(u>=0&&cdf[u]>want) --u;
            const int v=std::min(u,k-1);
            if((v<0?0u:cdf[v])==want&&k-v<=cap-sum) {
                threshold=k;cards[n-1]=k-v;return true;
            }
        }
        return false;
    }
    bool search(int depth,int sum,int lower) {
        if(depth==n-1) return finish(sum);
        const auto& from=ways[depth];
        auto& to=ways[depth+1];
        for(int w=lower;sum+(n-depth)*w<=cap;++w) {
            cards[depth]=w;
            std::fill_n(to.begin(),sum+w+1,0u);
            for(int i=0;i<=sum;++i) {
                to[i]+=from[i]; to[i+w]+=from[i];
            }
            if(search(depth+1,sum+w,w)) return true;
        }
        return false;
    }
public:
    PrefixSearch(int count,uint32_t target):n(count),cap(count==19?70:74),need(target) {
        ways[0][0]=1;
    }
    Layer operator()(bool prefer_short_sum) {
        if(need<=1) return {std::vector<int>(n,1),int(need)-1};
        if(need<=uint32_t(n+1)) {
            Layer v{std::vector<int>(n,2),1};
            std::fill_n(v.cards.begin(),need-1,1);
            return v;
        }
        if(need==(1u<<(n-1))) {
            Layer v{std::vector<int>(n,1),n/2};
            if(n%2==0) v.cards.back()=2;
            return v;
        }
        const int limit=cap;
        if(prefer_short_sum) for(int shorter:{48,57}) {
            cap=shorter;
            if(search(0,0,1)) return {{cards.begin(),cards.begin()+n},threshold};
        }
        cap=limit;
        if(!search(0,0,1)) std::abort(); // verify_small_blocks proves coverage.
        return {{cards.begin(),cards.begin()+n},threshold};
    }
};

// With switch out, H full lower blocks. With switch in, one partial block.
Layer compose(const Layer& hi, const Layer& lo) {
    Layer result=lo;
    if(hi.cut<0) {
        result.cards.insert(result.cards.end(),hi.cards.size()+1,std::max(1,lo.cut+1));
        return result;
    }
    const int total=lo.sum();
    int stride=total+1, last=hi.cut;
#ifdef AHC075_TIGHT_STRIDE
    // For adjacent attainable high sums a<=h<b, no partial lower block is
    // admitted when (b-a)*stride>sum(lo). Also isolate the switch-on branch
    // by making every upper weight strictly greater than lo.cut.
    std::bitset<76> supported{1};
    for(int v:hi.cards) supported|=supported<<v;
    while(!supported[last]) --last;
    int first=hi.cut+1;
    const int total_hi=hi.sum();
    while(first<=total_hi&&!supported[first])++first;
    const int min_hi=*std::min_element(hi.cards.begin(),hi.cards.end());
    stride=std::max(1,lo.cut/min_hi+1);
    if(first<=total_hi) stride=std::max(stride,total/(first-last)+1);
#endif
    result.cut=last*stride+total;
    for(int x:hi.cards) result.cards.push_back(x*stride);
    result.cards.push_back(result.cut-lo.cut);
    return result;
}

class Search {
    std::map<std::tuple<int,uint32_t,bool>,Layer> cache;
    Layer small(int n,uint32_t target,bool short_sum) {
        bool inv=target>(1u<<(n-1));
        uint32_t key=inv?(1u<<n)-target:target;
        auto [p,added]=cache.try_emplace({n,key,short_sum});
        if(added) p->second=PrefixSearch(n,key)(short_sum);
        return inv?p->second.complement():p->second;
    }

    Layer build(Count wanted,const std::array<int,3>& sizes,int cutoff_mask) {
        const Count full=Count{1}<<60;
        const bool up=wanted>full/2;
        const Count target=up?full-wanted:wanted;
        const int m=sizes[1]+sizes[2]+1;
        const Count full_lo=Count{1}<<m;
        Count tail=target&(full_lo-1);
        const bool down=tail>full_lo/2;
        if(down) tail=full_lo-tail;
        const auto h=small(sizes[0],target>>m,!(cutoff_mask&1));
        const auto a=small(sizes[1],tail>>sizes[2],!(cutoff_mask&2));
        const auto b=small(sizes[2],tail&((Count{1}<<sizes[2])-1),!(cutoff_mask&4));
        auto lo=compose(a,b);
        if(down) lo=lo.complement();
        auto out=compose(h,lo);
        return up?out.complement():out;
    }
    static bool legal(const Layer& a) {
        return a.cards.size()==60&&1<=a.cut&&a.cut<=1<<20&&
            std::all_of(a.cards.begin(),a.cards.end(),[](int x){return 1<=x&&x<=1<<20;});
    }
public:
    Layer solve(Count wanted,[[maybe_unused]] Clock::time_point start) {
        if(wanted<=61) {
            Layer ans{std::vector<int>(60,2),1};
            std::fill_n(ans.cards.begin(),wanted-1,1);
            return ans;
        }
        auto best=build(wanted,{19,19,20},0);
        if(!legal(best))std::abort();
#ifndef AHC075_ONE_LAYOUT
#ifndef AHC075_ALL_CANDIDATES
        const auto deadline=start+std::chrono::milliseconds(250);
#endif
        for(const auto sizes:{std::array{19,19,20},std::array{19,20,19},std::array{20,19,19}})
            for(int mask=0;mask<8;++mask) {
#ifndef AHC075_ALL_CANDIDATES
                if(Clock::now()>=deadline) return best;
#endif
                auto p=build(wanted,sizes,mask);
                if(legal(p)&&p.cut<best.cut) best=std::move(p);
            }
#endif
        return best;
    }
};

int main() {
    const auto start=Clock::now();
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int n;Count s;
    if(!(std::cin>>n>>s)||n!=60||s==0||s>=(Count{1}<<n)) return 1;
    auto answer=Search{}.solve(s,start);
    std::cout<<answer.cut<<'\n';
    for(int i=0;i<n;++i) std::cout<<answer.cards[i]<<(i+1==n?'\n':' ');
    return 0;
}
