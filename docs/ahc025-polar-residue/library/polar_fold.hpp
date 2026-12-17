// Signed pair disjoint differencing. No numerical weight is needed.
// Material for tokotoko7777/ahc-workspace, AHC025 study.
#pragma once
#include <algorithm>
#include <bit>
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
    int stages=0,kk_from=0,saved=0,leafs=0,updates=0,fronts=0,tied=0,spent_before_branch=0;
};
template<class Set,class Compare> class Search{
    using P=Piece<Set>; using V=std::vector<P>;
    Compare ask;
    int& budget;
    struct Exhausted{};
    int cmp(Set a,Set b){
        if(!a||!b)return int(bool(a))-int(bool(b));
        if(budget<=0)throw Exhausted{};
        auto z=ask(a,b);assert(-1<=z&&z<=1);return z;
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
public:
    Stats st{};
    Search(Compare cmp,int& q):ask(cmp),budget(q){}
    P run(V v,int mode,int branch){
        const int left=budget;
        assert(v.size()>1&&budget>=int(v.size())-1);
        while(v.size()>2&&exact_cost(v.size())>budget){
            if(mode<3){v=stage(std::move(v),mode);continue;}
            // Independent exponential masses remain exponential after abs difference.
            // Fold as few pairs as possible, not a full level of sorted blocks.
            P a=v[0],b=v[1];v.erase(v.begin(),v.begin()+2);
            if(sign(a,b)<0)std::swap(a,b);
            v.push_back(a.subtract_smaller(b));++st.stages;
        }
        st.kk_from=v.size();
        P best=finish(sort(v),0,0,true);
        st.spent_before_branch=left-budget;
        if(!branch)return best;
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
