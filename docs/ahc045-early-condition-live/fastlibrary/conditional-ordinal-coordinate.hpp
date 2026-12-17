#pragma once
#include "integer-distance-axis-domain.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

namespace ahc045_axis {

using Point=std::array<int,2>;
struct BoundingBox{Point low,high;};
// Edges are IDs a*N+b with a<b; each relation is (larger,smaller).
struct AxisStats {
    std::uint64_t tries=0,candidate=0,accepted=0,rejected_active=0,scanned_ineq=0,local_lengths=0,
                  singleton=0,before_bad=0,after_bad=0,before_loss=0,after_loss=0;
};
class AxisModel {
public:
    struct End{int a,b;};
    struct Ord{int large,small,delta;};
private:
    int n_;
    const std::vector<BoundingBox>& boxes_;
    std::vector<int> id_table_;
    std::vector<End> edges_;
    std::vector<Ord> comparisons_;
    // Each incidence stores ordinal index and a two-bit mask of endpoints within v.
    std::vector<std::vector<int>> incidence_,incident_edges_;
    int intern(int id){
        auto& k=id_table_[id];
        if(k>=0)return k;
        const int a=id/n_,b=id%n_;
        assert(0<=a&&a<b&&b<n_);
        k=edges_.size();edges_.push_back({a,b});
        incident_edges_[a].push_back(k);incident_edges_[b].push_back(k);
        return k;
    }
public:
    AxisModel(const std::vector<BoundingBox>& boxes,const std::vector<std::pair<int,int>>& orders)
     :n_(boxes.size()),boxes_(boxes),id_table_(n_*n_,-1),incidence_(n_),incident_edges_(n_){
        auto q=orders;std::sort(q.begin(),q.end());q.erase(std::unique(q.begin(),q.end()),q.end());
        comparisons_.reserve(q.size());
        for(auto [l,s]:q){
            if(l==s)continue;
            const int large=intern(l),small=intern(s),g=comparisons_.size();
            comparisons_.push_back({large,small,s>l});
            auto a=edges_[large],b=edges_[small];
            incidence_[a.a].push_back((g<<2)|1|(int(b.a==a.a||b.b==a.a)<<1));
            incidence_[a.b].push_back((g<<2)|1|(int(b.a==a.b||b.b==a.b)<<1));
            if(b.a!=a.a && b.a!=a.b)incidence_[b.a].push_back((g<<2)|2);
            if(b.b!=a.a && b.b!=a.b)incidence_[b.b].push_back((g<<2)|2);
        }
    }
    std::size_t edge_count()const{return edges_.size();}
    std::size_t comparison_count()const{return comparisons_.size();}
    std::pair<std::uint64_t,std::uint64_t> loss(const std::vector<Point>& x)const{
        std::vector<int> d(edges_.size());
        for(int i=0;i<int(edges_.size());++i){
            auto [u,v]=edges_[i];
            d[i]=isqrt(sq(x[u][0]-x[v][0])+sq(x[u][1]-x[v][1]));
        }
        std::uint64_t num=0,sum=0;
        for(auto [a,b,t]:comparisons_){
            const int z=d[b]+t-d[a];
            if(z>0){++num;sum+=z;}
        }
        return {num,sum};
    }
    AxisStats repair(std::vector<Point>& x,int moves,int attempts,std::uint64_t seed,bool prune)const{
        assert(int(x.size())==n_ && attempts>0);
        AxisStats result;
        for(int v=0;v<n_;++v)for(int q=0;q<2;++q)
            assert(boxes_[v].low[q]<=x[v][q] && x[v][q]<=boxes_[v].high[q]);
        std::vector<int> d(edges_.size()),proposed(edges_.size()),lower(edges_.size()),upper(edges_.size());
        auto intdist=[&](int u,int v){return isqrt(sq(x[u][0]-x[v][0])+sq(x[u][1]-x[v][1]));};
        for(int i=0;i<int(edges_.size());++i){
            auto [a,b]=edges_[i];d[i]=intdist(a,b);
        }
        for(auto [a,b,t]:comparisons_){
            const int z=d[b]+t-d[a];if(z>0){++result.before_bad;result.before_loss+=z;}
        }
        std::mt19937_64 rng(seed);
        std::vector<int> agenda(n_);std::iota(agenda.begin(),agenda.end(),0);
        std::shuffle(agenda.begin(),agenda.end(),rng);
        Domain superset(0,-1);
        std::vector<std::pair<int,int>> ranges;
        for(int k=0;k<moves;++k){
            if(k&&k%(2*n_)==0)std::shuffle(agenda.begin(),agenda.end(),rng);
            const int v=agenda[(k/2)%n_],axis=(k+(k/(2*n_)))&1,other=axis^1;
            ++result.tries;
            const auto bounds=boxes_[v];
            const int L=bounds.low[axis],R=bounds.high[axis],initial=x[v][axis];
            if(L>=R || incidence_[v].empty())continue;
            superset.reset(L,R);
            if(prune)for(int e:incident_edges_[v]){lower[e]=0;upper[e]=20001;}
            auto opposite=[&](int e){const auto a=edges_[e];return a.a^a.b^v;};
            int before=0,before_sum=0;
            for(int k2:incidence_[v]){
                const auto [a,b,t]=comparisons_[k2>>2];
                int r=d[b]+t-d[a];
                if(r>0){++before;before_sum+=r;continue;}
                if(!prune)continue;
                const bool a_v=k2&1,b_v=k2&2;
                if(a_v&&b_v){
                    const int alpha=opposite(a),beta=opposite(b);
                    superset.require_order(x[beta][axis],x[beta][other]-x[v][other],
                                           x[alpha][axis],x[alpha][other]-x[v][other],t);
                }else if(a_v)lower[a]=std::max(lower[a],d[b]+t);
                else {assert(b_v);upper[b]=std::min(upper[b],d[a]-t);}
            }
            if(prune)for(int e:incident_edges_[v]){
                const int u=opposite(e);
                assert(lower[e]<=d[e]&&d[e]<=upper[e]);
                superset.require_at_most(x[u][axis],x[u][other]-x[v][other],upper[e]);
                superset.require_at_least(x[u][axis],x[u][other]-x[v][other],lower[e]);
            }
            superset.ranges_into(ranges);
            int total=0;bool original=false;
            for(auto [l,r]:ranges){
                total+=r-l+1;
                original|=l<=initial&&initial<=r;
            }
            assert(original && total>0);
            if(total==1){++result.singleton;continue;}
            std::uniform_int_distribution<int> draw(0,total-1);
            int best=initial;
            std::pair best_key{before,before_sum};
            for(int j=0;j<attempts;++j){
                int rank=draw(rng),xv=initial;
                for(auto [l,r]:ranges){
                    const int num=r-l+1;
                    if(rank<num){xv=l+rank;break;}
                    rank-=num;
                }
                if(xv==initial)continue;
                ++result.candidate;
                for(int e:incident_edges_[v]){
                    int u=opposite(e);
                    proposed[e]=isqrt(sq(xv-x[u][axis])+sq(x[v][other]-x[u][other]));
                    ++result.local_lengths;
                }
                bool valid=true;int bad=0,cs=0;
                for(int j2:incidence_[v]){
                    ++result.scanned_ineq;
                    auto [a,b,t]=comparisons_[j2>>2];
                    const int h=((j2&2)?proposed[b]:d[b])+t-((j2&1)?proposed[a]:d[a]);
                    if(h<=0)continue;
                    if(d[b]+t<=d[a]){valid=false;++result.rejected_active;break;}
                    ++bad;cs+=h;
                }
                // Tie moves explore the allowable plateau without considering hidden values.
                if(valid&&std::pair{bad,cs}<=best_key){best=xv;best_key={bad,cs};}
            }
            if(best!=initial){
                x[v][axis]=best;++result.accepted;
                for(int e:incident_edges_[v]){
                    const int u=opposite(e);
                    d[e]=intdist(u,v);++result.local_lengths;
                }
            }
        }
        for(auto [a,b,t]:comparisons_){
            const int z=d[b]+t-d[a];if(z>0){++result.after_bad;result.after_loss+=z;}
        }
        assert(result.after_bad<=result.before_bad);
        return result;
    }
};
}
