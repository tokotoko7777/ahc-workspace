#pragma once
#include "kernel.hpp"
namespace ahc_ordinal_gradient {
// Contiguous rows preserve the input occurrence order even when unsorted.
class Rows {
public:
    struct Row {int hi,first,last;};
private:
    std::vector<Row> row_;
    std::vector<int> small_;
public:
    explicit Rows(const std::vector<E>& source,int n){
        row_.reserve(std::min<int>(source.size(),n));
        small_.reserve(source.size());
        for(auto [large,small]:source){
            assert(0<=large&&large<n&&0<=small&&small<n);
            if(row_.empty()||row_.back().hi!=large)
                row_.push_back({large,int(small_.size()),int(small_.size())});
            small_.push_back(small);++row_.back().last;
        }
    }
    const auto& spans()const{return row_;}
    const auto& rhs()const{return small_;}
};
class Grouped {
    std::vector<float> q_,d_,delta_;
    std::vector<std::uint64_t> ready_;
    std::vector<V> force_;
    bool has(int i)const{return ready_[i>>6]>>(i&63)&1u;}
    float val(int i,Counts& w){
        if(!has(i)){
            d_[i]=__builtin_sqrtf(q_[i]);
            ready_[i>>6]|=std::uint64_t(1)<<(i&63);++w.square_roots;
        }
        return d_[i];
    }
public:
    Grouped(int n,int m):q_(m),d_(m),delta_(m),ready_((m+63)/64),force_(n){}
    const std::vector<V>& force()const noexcept{return force_;}
    const std::vector<float>& delta()const noexcept{return delta_;}
    // Zero margin, finite x and finite squared differences under round-to-nearest.
    Counts calc(const std::vector<V>& x,const std::vector<E>& edges,const Rows& data){
        const int n=edges.size();assert(edges.size()==q_.size()&&x.size()==force_.size());
        Counts c{};c.total_edges=n;
        std::fill(ready_.begin(),ready_.end(),0u);
        std::fill(delta_.begin(),delta_.end(),0.f);
        std::fill(force_.begin(),force_.end(),V{});
        for(int e=0;e<n;++e){
            auto [a,b]=edges[e];const float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
            q_[e]=dx*dx+dy*dy+1e-10f;
        }
        const int* const small=data.rhs().data();
        for(const auto b:data.spans()){
            const int edge=b.hi;
            const float high2=q_[edge];float sum=delta_[edge],d=0.f;
            for(int j=b.first;j<b.last;++j){
                const int s=small[j];if(q_[s]<=high2)continue;
                if(d==0.f)d=val(edge,c);
                const float z=val(s,c)-d;
                if(z>0.f){delta_[s]+=z;sum-=z;}
            }
            delta_[edge]=sum;
        }
        for(int w=0;w<int(ready_.size());++w)for(std::uint64_t ready=ready_[w];ready;ready&=ready-1){
            const int e=w*64+std::countr_zero(ready);const float de=delta_[e];
            if(de==0.f)continue;
            ++c.nonzero;
            const auto [a,b]=edges[e];
            for(int k=0;k<2;++k){
                const float s=(x[a][k]-x[b][k])/d_[e],f=de*s;
                force_[a][k]+=f;force_[b][k]-=f;
            }
        }
        c.needed=c.square_roots;return c;
    }
};
}
