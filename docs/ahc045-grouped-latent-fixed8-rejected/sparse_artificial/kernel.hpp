#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <bit>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>
namespace ahc_ordinal_gradient {
using V=std::array<float,2>;
using E=std::pair<int,int>;
enum class Mode{Eager,Lazy,Sparse,Hybrid};
struct Counts{int square_roots=0,needed=0,nonzero=0,total_edges=0;};
class Scratch{
    std::vector<float> q_,d_,delta_;
    std::vector<V> mov_;
    std::vector<std::uint64_t> ready_;
    std::vector<V> force_;
    bool tested_=false;
    int previous_=0;
    bool has(int e)const{return ready_[e>>6]>>(e&63)&1u;}
    float get(int e,Counts& w){
        if(!has(e)){
            d_[e]=__builtin_sqrtf(q_[e]);
            ready_[e>>6]|=std::uint64_t(1)<<(e&63);++w.square_roots;
        }
        return d_[e];
    }
public:
    Scratch(int n,int m):q_(m),d_(m),delta_(m),mov_(m),ready_((m+63)/64),force_(n){}
    const std::vector<V>& force()const noexcept{return force_;}
    const std::vector<float>& delta()const noexcept{return delta_;}
    Counts calc(const std::vector<V>& x,const std::vector<E>& edges,
                const std::vector<E>& compare,Mode mode){
        assert(x.size()==force_.size()&&edges.size()==q_.size());
        const int n=edges.size();
        const bool eager=mode==Mode::Eager||(mode==Mode::Hybrid&&tested_&&5*previous_>3*n);
        const bool sparse=!eager&&(mode==Mode::Sparse||mode==Mode::Hybrid);
        Counts out{};out.total_edges=n;
        std::fill(delta_.begin(),delta_.end(),0.0f);
        std::fill(force_.begin(),force_.end(),V{});
        if(eager){
            for(int e=0;e<n;++e){
                const auto [a,b]=edges[e];
                const float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                const float d=__builtin_sqrtf(dx*dx+dy*dy+1e-10f);
                d_[e]=d;mov_[e]={dx/d,dy/d};
            }
            out.square_roots=n;
            for(auto [large,small]:compare){
                const float z=d_[small]-d_[large];
                if(z>0){delta_[small]+=z;delta_[large]-=z;}
            }
            for(int e=0;e<n;++e){
                const auto [a,b]=edges[e];
                out.nonzero+=delta_[e]!=0.0f;
                for(int k=0;k<2;++k){
                    const float f=delta_[e]*mov_[e][k];force_[a][k]+=f;force_[b][k]-=f;
                }
            }
            out.needed=out.nonzero;
        }else{
            std::fill(ready_.begin(),ready_.end(),0);
            for(int e=0;e<n;++e){
                const auto [a,b]=edges[e];
                const float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                q_[e]=dx*dx+dy*dy+1e-10f;mov_[e]={dx,dy};
            }
            for(auto [large,small]:compare){
                if(q_[small]<=q_[large])continue;
                const float zl=get(small,out),zr=get(large,out),v=zl-zr;
                if(v>0){delta_[small]+=v;delta_[large]-=v;}
            }
            auto use=[&](int e){
                if(delta_[e]==0.)return;
                assert(has(e));++out.nonzero;
                const auto [a,b]=edges[e];
                for(int k=0;k<2;++k){
                    const float slope=mov_[e][k]/d_[e],f=delta_[e]*slope;
                    force_[a][k]+=f;force_[b][k]-=f;
                }
            };
            if(sparse){
                for(unsigned j=0;j<ready_.size();++j)for(std::uint64_t v=ready_[j];v;v&=v-1)
                    use(j*64+std::countr_zero(v));
            }else{
                for(int i=0;i<n;++i)use(i);
            }
            out.needed=out.square_roots;
        }
        previous_=out.needed;tested_=true;
        return out;
    }
};
}
