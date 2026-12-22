// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/signed-comparison-partition.hpp
// Signed pair disjoint differencing. No numerical weight is needed.
// Material for tokotoko7777/ahc-workspace, AHC025 study.
#ifndef AHC_WORKSPACE_LIBRARY_SIGNED_COMPARISON_PARTITION_HPP
#define AHC_WORKSPACE_LIBRARY_SIGNED_COMPARISON_PARTITION_HPP
#ifndef FJ_PLAN
#define FJ_PLAN 0
#endif
#ifndef D2_BANK
#define D2_BANK 0
#endif
#ifndef D2_LIMIT
#define D2_LIMIT 10
#endif
#include <algorithm>
#include <bit>
#include <cmath>
#include <array>
#include <limits>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>
namespace polar {
template<class Set> struct Piece {
    Set pos,neg;
    Set cover()const{return pos|neg;}
    // For DISJOINT support the sign of p-q is the overlap-free single query
    // (positive terms of p and negative of q) versus the other terms.
    std::pair<Set,Set> compare_disjoint(Piece q)const{
        assert(cover().cut(q.cover())==cover());
        return {pos|q.neg,neg|q.pos};
    }
    Piece subtract_smaller(Piece q)const{
        const auto [p,n]=compare_disjoint(q);return {p,n};
    }
    Piece add(Piece q)const{
        assert(cover().cut(q.cover())==cover());
        return {pos|q.pos,neg|q.neg};
    }
    // Both complete answers have the SAME support and known non-negative
    // imbalance. Their difference is twice the difference below.
    std::pair<Set,Set> compare_complete(Piece q)const{
        assert(cover()==q.cover());return {pos.cut(q.pos),q.pos.cut(pos)};
    }
};
constexpr int depth(int n){return n<2?0:std::bit_width(unsigned(n-1));}
constexpr int sort_cost(int n){int v=0;for(int i=2;i<=n;++i)v+=depth(i);return v;}
constexpr int exact_cost(int n){return sort_cost(n)+sort_cost(n-1);}
struct Stats {
    int scanned=0,deduced=0,signs=0,perfect=0,orient=0,tails=0,steps=0,strict=0,oldSigns=0;
    int stages=0,kk_from=0,saved=0,leafs=0,updates=0,fronts=0,tied=0,spent_before_branch=0;
};
template<class Set,class Compare> class Search{
    using P=Piece<Set>; using V=std::vector<P>;
    Compare ask;
    int& budget;
    struct Exhausted{};
    struct Raw{Set a,b;int sign;};
    std::vector<Raw> pool;
    int cmp(Set a,Set b){
        if(!a||!b)return int(bool(a))-int(bool(b));
        if(budget<=0)throw Exhausted{};
        auto z=ask(a,b);assert(-1<=z&&z<=1);
        pool.push_back({a,b,z});return z;
    }
    int sign(P p,P q){
        auto [a,b]=p.compare_disjoint(q);return cmp(a,b);
    }
    void put(V& v,P p){
        int lo=0,hi=v.size();
        while(lo<hi){
            const int k=(lo+hi)/2;
            if(sign(v[k],p)>0)hi=k;else lo=k+1;
        }
        v.insert(v.begin()+lo,p);
    }
    V sort(const V &v){
        V a;a.reserve(v.size());
        for(auto x:v)put(a,x);
        return a;
    }
    static constexpr int ford_cost(int n){
        int z=0;
        for(int k=1;k<=n;++k)z+=std::bit_width(unsigned((3*k-1)/4));
        return z;
    }
    static constexpr int mandatory(int m) {
        return (FJ_PLAN==2?ford_cost(m):sort_cost(m))+sort_cost(m-1);
    }
    V ford(const V& v){
        int n=v.size();if(n<2)return v;
        int oriq=budget;
        V upper,lower;
        for(int j=1;j<n;j+=2){
            P x=v[j-1],y=v[j];
            if(sign(x,y)>0)std::swap(x,y);
            lower.push_back(x);upper.push_back(y);
        }
        auto order=ford(upper);
        V delay;
        for(auto z:order){
            int i=0;while(upper[i].pos!=z.pos)++i;
            delay.push_back(lower[i]);
        }
        if(n%2)delay.push_back(v.back());
        V chain=order;chain.insert(chain.begin(),delay[0]);
        const int items=delay.size();
        for(int a=1,b=3;a<items;){
            for(int j=std::min(items,b)-1;j>=a;--j){
                const auto item=delay[j];
                int lo=0,hi=chain.size();
                if(j<int(order.size())){
                    hi=0;while(chain[hi].pos!=order[j].pos)++hi;
                }
                while(lo<hi){
                    int k=(lo+hi)/2;
                    if(sign(item,chain[k])<0)hi=k;else lo=k+1;
                }
                chain.insert(chain.begin()+lo,item);
            }
            int c=b+2*a;a=b;b=c;
        }
        assert(oriq-budget<=ford_cost(n));return chain;
    }
    V stage(V v,int mode){
        const int m=v.size();++st.stages;
        const int slack=budget-(m-1);assert(slack>=0);
        int excess=slack*(m/2)/(m-1);
        if(mode==1)excess=slack*2/3;
        if(mode==2)excess=slack/3;
        int at=0;
        V next;
        while(at+1<m){
            int k=2;
            while(at+k+2<=m&&sort_cost(k+2)-(k+2)/2<=excess*(k+2)/(m-at)) k+=2;
            if(k==2&&m-at>=4&&excess>=3)k=4;
            const int old=budget;
            auto block=sort(V(v.begin()+at,v.begin()+at+k));
            for(int j=k;j>0;j-=2)next.push_back(block[j-1].subtract_smaller(block[j-2]));
            excess-=std::max(0,old-budget-k/2);at+=k;
        }
        if(at<m)next.push_back(v[at]);
        assert(budget>=int(next.size())-1);return next;
    }
    P finish(V v,int skip,int choice,bool remember){
        while(v.size()>1){
            if(remember&&v.size()>=3)path.push_back(v);
            const P a=v.back();v.pop_back();
            const int j=int(v.size())-1-std::exchange(skip,0);
            const P b=v[j];v.erase(v.begin()+j);
            if(std::exchange(choice,0))v.push_back(a.add(b));
            else put(v,a.subtract_smaller(b));
        }
        return v[0];
    }
    std::vector<V> path;
    using U=__uint128_t;
    static constexpr U lane=~U(0)/255;
    static constexpr U pivot=64*lane;
    static constexpr U top=128*lane;
    static bool ge(U a,U b){return (((a|top)-b)&top)==top;}
    static bool contains(Set v,Set q){return !q.cut(v);}
    struct Fact {U s;bool strict;};
    struct Request {unsigned mask;bool one;double weight;int refs;};
    // Every node carries a signed residue x_i >= 0.  In this routine only, roots
    // are sorted in non-decreasing ORDER; mass(mask) = C + sum_i mask[i]*x_i.
    // Pack suffix counts into bytes. Suffix dominance in every byte is enough
    // for a non-negative linear form. A strict observed sign stays strict after
    // adding any such form, even for ties/zero items.
    bool tail(const V& roots,P& best,int mode){
        int n=roots.size(),lim=1<<n;assert(2<=n&&n<=14);
        unsigned all=lim-1;
        ++st.tails;
        std::vector<U> cnt(lim);
        unsigned K=0;
        for(int i=0;i<n;++i){
            auto x=roots[i];
            if(contains(best.pos,x.pos)&&contains(best.neg,x.neg))K|=1u<<i;
            else assert(contains(best.neg,x.pos)&&contains(best.pos,x.neg));
            for(int j=0;j<(1<<i);++j)
                cnt[j+(1<<i)]=cnt[j]+(lane & ((U(1)<<(8*(i+1)))-1));
        }
        std::vector<P> cuts(lim);
        for(int i=0;i<n;++i)cuts[0].pos=cuts[0].pos|roots[i].neg,cuts[0].neg=cuts[0].neg|roots[i].pos;
        for(unsigned a=1;a<=all;++a){
            const auto& r=roots[std::countr_zero(a)];
            auto prev=cuts[a&(a-1)];
            cuts[a]={prev.pos.cut(r.neg)|r.pos,prev.neg.cut(r.pos)|r.neg};
        }
        assert(cuts[K].pos==best.pos && cuts[K].neg==best.neg);
        auto pack=[&](unsigned x,unsigned y){return pivot+cnt[x]-cnt[y];};
        std::vector<Fact> known;
        auto remember=[&](unsigned x,unsigned y,int sign){
            if(sign>=0)known.push_back({pack(x,y),sign>0});
            if(sign<=0)known.push_back({pack(y,x),sign<0});
        };
        if(mode>=4){
            // Lift any answered sign expressible in this exact set of oriented
            // roots. Partial overlaps and fractional coefficients are ignored.
            for(auto [a,b,sign]:pool){
                unsigned plus=0,minus=0;
                for(int i=0;i<n&&(a||b);++i){
                    auto r=roots[i];
                    if(contains(a,r.pos)&&contains(b,r.neg)){
                        a=a.cut(r.pos);b=b.cut(r.neg);plus|=1u<<i;
                    }else if(contains(b,r.pos)&&contains(a,r.neg)){
                        b=b.cut(r.pos);a=a.cut(r.neg);minus|=1u<<i;
                    }
                }
                if(!a&&!b)remember(plus,minus,sign),++st.oldSigns;
            }
        }
        // Return 1 strict greater, 0 weak greater, -1 unknown. This is never
        // used to infer a strict relation merely from a sorted tie.
        auto proof=[&](unsigned x,unsigned y){
            U t=pack(x,y);int z=ge(t,pivot)?0:-1;
            for(auto j=known.rbegin();j!=known.rend();++j)
                if(ge(t,j->s)){if(j->strict)return 1;z=0;}
            return z;
        };
        auto askCut=[&](unsigned a,unsigned b){
            auto [u,v]=cuts[a].compare_complete(cuts[b]);
            ++st.signs;
            int sign=cmp(u,v);remember(a,b,sign);return sign;
        };
        std::vector<unsigned> left;
        // Drop all-empty/all-full: weights are nonnegative and residues alone
        // cannot benefit from putting every one on the same side.
        for(unsigned a=lim/2;a<all;++a)left.push_back(a);
        std::vector<double> proxy(lim,0.);
        for(int i=0;i<n;++i){
            double step=1./(n-i);
            for(int j=0;j<(1<<i);++j)
                proxy[j+(1<<i)]=proxy[j]+step+(i?proxy[1<<(i-1)]:0.);
        }
        for(int stage=0;stage<2*lim&&budget>0;++stage){
            ++st.steps;
            std::vector<unsigned> survive;
            std::vector<Request> need;
            unsigned next=0;double near=1e300;
            auto closeness=[&](unsigned a){return std::abs(2*proxy[a]-proxy[all]);};
            for(unsigned a:left){
                ++st.scanned;
                unsigned b=all^a;
                if(proof(a,K)>=0||proof(b,K)>=0){++st.deduced;continue;}
                survive.push_back(a);
                const bool x=proof(K,a)>0,y=proof(K,b)>0;
                if(x&&y){
                    if(closeness(a)<near)next=a,near=closeness(a);
                }else {
                    if(!x)need.push_back({a,y,closeness(a),0});
                    if(!y)need.push_back({b,x,closeness(a),0});
                }
            }
            left.swap(survive);
            if(next){
                // We have strictly improved even if no query remains for more
                // work. Enforce a known orientation before writing the result.
                unsigned alt=all^next;int sign;
                if(proof(next,alt)>=0)sign=1;
                else if(proof(alt,next)>=0)sign=-1;
                else ++st.orient,sign=askCut(next,alt);
                K=sign<0?alt:next;
                best=cuts[K];++st.strict;++st.updates;
                if(!sign){++st.perfect;return true;}
                continue;
            }
            if(need.empty())break;
            unsigned probe=need[0].mask;
            double score=-1e99;
            const int stride=std::max(1,int(need.size())/64);
            for(auto &r:need){
                int pos=0,neg=0;
                if(mode>=5){
                    for(int j=0;j<int(need.size());j+=stride){
                        auto t=need[j];
                        pos+=ge(cnt[r.mask],cnt[t.mask])*(t.one?3:1);
                        neg+=ge(cnt[t.mask],cnt[r.mask]);
                    }
                }
                double strength=mode>=5?std::min(pos,neg)+.05*(pos+neg):0.;
                const double val=strength+1.2*r.one-r.weight/(1.+proxy[all])+.001*proxy[r.mask];
                if(val>score)score=val,probe=r.mask;
            }
            askCut(K,probe);++st.leafs;
        }
        return false;
    }

public:
    Stats st{};
    Search(Compare cmp,int& q):ask(cmp),budget(q){}
    P run(V v,int mode,int branch){
        const int left=budget;
        assert(v.size()>1&&budget>=int(v.size())-1);
        while(v.size()>2&&mandatory(v.size())+(D2_BANK&&v.size()>=12?D2_BANK:0)>budget){
            if(mode<3){v=stage(std::move(v),mode);continue;}
            // Independent exponential masses remain exponential after abs difference.
            // Fold as few pairs as possible, not a full level of sorted blocks.
            P a=v[0],b=v[1];v.erase(v.begin(),v.begin()+2);
            if(sign(a,b)<0)std::swap(a,b);
            v.push_back(a.subtract_smaller(b));++st.stages;
        }
        st.kk_from=v.size();
        P best=finish(FJ_PLAN?ford(v):sort(v),0,0,true);
        st.spent_before_branch=left-budget;
        if(!branch)return best;
        if(branch>=3){
            try{
                if(!budget||cmp(best.pos,best.neg)==0)return best;
                std::reverse(path.begin(),path.end());
                for(const V& roots:path){
                    if(int(roots.size())<5)continue;
                    if(int(roots.size())>D2_LIMIT||!budget)break;
                    if(tail(roots,best,branch>=6?branch-2:branch))return best;
                }
            }catch(const Exhausted&){}
            if(branch<6||!budget)return best;
            std::reverse(path.begin(),path.end());
        }
        try{
            if(budget&&cmp(best.pos,best.neg)==0)return best;
            // Enumerate nearby certified completions; no branch can destroy best.
            std::reverse(path.begin(),path.end());
            int loops=0;
            for(int variant=0;variant<10&&budget>0;++variant){
                for(const V& x:path){
                    if(++loops>1000)return best;
                    int offset=variant+(variant==0);
                    int add=(variant==1);
                    if(add)offset=0;
                    if(offset>=int(x.size())-1)continue;
                    if(branch==2&&variant==0&&x.size()<=5)continue;
                    if(branch>=6&&x.size()<=D2_LIMIT)continue;
                    ++st.fronts;
                    P trial=finish(x,offset,add,false);++st.leafs;
                    auto [a,b]=best.compare_complete(trial);
                    int c=cmp(a,b);st.tied+=c==0;
                    if(c>0){
                        best=trial;++st.updates;
                        if(cmp(best.pos,best.neg)==0)return best;
                    }
                }
            }
        }catch(const Exhausted&){}
        return best;
    }
};
}

#ifndef AHC_NO_SHORT_NAMES
// Search や Stats は他の探索でもよく使うので、用途が分かる名前だけ公開する。
template<class Set> using SignedPiece = ::polar::Piece<Set>;
template<class Set, class Compare> using SignedPartition = ::polar::Search<Set, Compare>;
using SignedPartitionStats = ::polar::Stats;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_SIGNED_COMPARISON_PARTITION_HPP
