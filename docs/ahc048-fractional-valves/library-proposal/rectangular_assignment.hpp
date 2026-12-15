#pragma once
#include <cassert>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

// Research proposal; rectangular dense Hungarian with immutable forbidden
// arcs and transactional removal of columns from a complete optimum.
// Costs are signed integral or floating point. Use ordinary finite magnitudes
// so potential differences and their summed cost stay inside Cost. A matrix
// entry >= forbidden is a missing arc. Column indexes are zero-based.
template<class Cost>
class RectangularAssignment {
    static_assert(std::is_signed_v<Cost>||std::is_floating_point_v<Cost>);
public:
    static constexpr Cost forbidden=std::numeric_limits<Cost>::max()/Cost(8);
    struct State {
    private:
        friend class RectangularAssignment;
        const RectangularAssignment* model=nullptr;
        std::vector<Cost> u,v;
        std::vector<int> p;
        std::vector<unsigned char> unavailable;
    };
    RectangularAssignment(int rows,int columns,std::vector<Cost> row_major)
        :n_(rows),m_(columns),cost_(std::move(row_major)){
        assert(rows>=0&&columns>=0&&cost_.size()==std::size_t(rows)*columns);
    }
    std::optional<State> solve()const{
        if(n_>m_)return std::nullopt;
        State s;s.model=this;s.u.resize(n_+1);s.v.resize(m_+1);
        s.p.resize(m_+1);s.unavailable.resize(m_+1);
        for(int i=1;i<=n_;++i)if(!augment(s,i))return std::nullopt;
        return s;
    }
    // The supplied State and the returned State must belong to this model.
    // When no complete reassignment exists, the supplied State is unchanged.
    std::optional<State> without(const State& s,std::span<const int> cols)const{
        assert(s.model==this);
        State t=s;std::vector<int> lost;
        for(int col:cols){
            assert(0<=col&&col<m_);
            int j=col+1;
            if(t.unavailable[j])continue;
            t.unavailable[j]=true;
            if(t.p[j])lost.push_back(t.p[j]),t.p[j]=0;
        }
        for(int i:lost)if(!augment(t,i))return std::nullopt;
        return t;
    }
    std::vector<int> assignment(const State& s)const{
        assert(s.model==this);std::vector<int> rows(n_,-1);
        for(int j=1;j<=m_;++j)if(s.p[j]&&!s.unavailable[j])rows[s.p[j]-1]=j-1;
        return rows;
    }
    Cost total(const State& s)const{
        assert(s.model==this);Cost x=0;
        for(int j=1;j<=m_;++j)if(s.p[j]&&!s.unavailable[j])x+=at(s.p[j],j);
        return x;
    }
private:
    int n_,m_;
    std::vector<Cost> cost_;
    Cost at(int r,int c)const{return cost_[std::size_t(r-1)*m_+c-1];}
    bool augment(State& s,int row)const{
        s.p[0]=row;
        std::vector<Cost> low(m_+1,forbidden);
        std::vector<int> prev(m_+1);
        auto used=s.unavailable;
        int col=0;
        do {
            used[col]=1;
            int i=s.p[col],nxt=0;
            Cost d=forbidden;
            for(int j=1;j<=m_;++j)if(!used[j]){
                const Cost w=at(i,j);
                if(w<forbidden){
                    const Cost gap=w-s.u[i]-s.v[j];
                    if(gap<low[j])low[j]=gap,prev[j]=col;
                }
                if(low[j]<d)d=low[j],nxt=j;
            }
            if(!nxt)return false;
            for(int j=0;j<=m_;++j)if(!s.unavailable[j]){
                if(used[j])s.u[s.p[j]]+=d,s.v[j]-=d;
                else if(low[j]<forbidden)low[j]-=d;
            }
            col=nxt;
        }while(s.p[col]!=0);
        do {int k=prev[col];s.p[col]=s.p[k];col=k;}while(col);
        return true;
    }
};
