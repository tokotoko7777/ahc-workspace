#ifndef AHC_ANCHORED_TERNARY_HPP
#define AHC_ANCHORED_TERNARY_HPP
#include "ternary-belief.hpp"

// Each block has two common anchors and one or more distinct leaves.
// For a leaf c, potential floor + sparse additions depends on (anchor A, anchor B, c).
// The bipartite factor graph is over whole blocks; sum-product is exact at convergence
// on a block factor forest. General loops and incomplete convergence are approximate.
namespace ahc_ternary_belief {
template <int K> class Anchored {
public:
    using Base=Belief<K>;
    using Dist=typename Base::Dist;
    using Joint=typename Base::Joint;
    using Mass=typename Base::Mass;
    using Result=typename Base::Result;
    using Log=typename Base::Logs;
    struct Leaf{int var;double floor;std::vector<Mass> adds;};
    struct Entry{int block,dim;};
    struct Block{int a,b;std::vector<Leaf> C;};
    struct BlockPairs {
        Joint anchor{};
        // Row major: [first anchor][child], also [second anchor][child].
        std::vector<std::array<Joint,2>> leaf;
        bool possible=true;
    };
private:
    std::vector<Dist> priors_;
    std::vector<Block> blocks_;
    std::vector<std::vector<Entry>> adjacent_;
    std::vector<std::vector<Dist>> messages_;
    static constexpr int P=K*K;
    static constexpr double MIN_LOG=-300.;
    using Wset=std::vector<Joint>;
    using Messages=std::vector<Dist>;

    static bool unit(Joint& x){
        const double m=*std::max_element(x.begin(),x.end());
        if(!(m>0.)||!std::isfinite(m))return false;
        for(auto& y:x)y/=m;
        return true;
    }
    static bool norm(Joint& x){
        const double m=std::accumulate(x.begin(),x.end(),0.);
        if(!(m>0.)||!std::isfinite(m))return false;
        for(auto& y:x)y/=m;
        return true;
    }
    // At most one reduction per queried leaf table. Input messages are normalized.
    static Joint table(const Leaf& f,const Dist& d){
        Joint v;v.fill(f.floor);
        for(auto [id,w]:f.adds){unsigned t=id/K;v[t]+=w*d[id%K];}
        // A shared factor scale can always be removed from message ratios.
        unit(v);return v;
    }
    struct Product {
        Joint value{};
        std::array<double,P> logvalue{};
        std::array<int,P> zeros{};
        bool stable_fast;
        explicit Product(const Wset& m,const Dist& a,const Dist& b){
            // Include incoming messages to both anchors as compact row/column factors.
            double bound=0.;
            auto include_bound=[&](const auto& row){
                // fast path assumes elements entered as [0,1]; it must not
                // divide and then multiply subnormals.
                double smallest=1.;
                for(double v:row)if(v>0.)smallest=std::min(smallest,v);
                if(smallest<0.99999999)bound+=std::log(smallest);
            };
            for(auto& z:m)include_bound(z);
            include_bound(a);include_bound(b);
            stable_fast=bound>=MIN_LOG;
            for(int x=0;x<P;++x){
                auto add=[&](double v){
                    if(v==0.){++zeros[x];return;}
                    if(stable_fast)value[x]*=v;else logvalue[x]+=std::log(v);
                };
                value[x]=1.;
                add(a[x/K]);add(b[x%K]);
                for(const auto& row:m)add(row[x]);
            }
        }
        // Exclude one passed leaf table and or anchor incoming message; never both
        // in callers. q may be a temporary row/column expansion constructed once.
        Joint without(const Joint* q=nullptr)const{
            Joint z{};
            if(stable_fast){
                for(int x=0;x<P;++x){
                    double t=q?(*q)[x]:1.;
                    if(zeros[x]-(t==0.)==0)z[x]=t>0.?value[x]/t:value[x];
                }
                // Scaling only; divisions underflow-safe under the construction bound.
                unit(z);return z;
            }
            double max=-std::numeric_limits<double>::infinity();
            for(int x=0;x<P;++x){
                double t=q?(*q)[x]:1.;
                if(zeros[x]-(t==0.)==0){
                    z[x]=logvalue[x]-(t>0.?std::log(t):0.);max=std::max(max,z[x]);
                }else z[x]=-std::numeric_limits<double>::infinity();
            }
            for(double& v:z)v=std::isfinite(v)&&std::isfinite(max)?std::exp(v-max):0.;
            return z;
        }
    };
    Log logs(int u)const{
        Log w{};Base::factor_logs(w,priors_[u]);
        for(auto [b,d]:adjacent_[u])Base::factor_logs(w,messages_[b][d]);
        return w;
    }
    static int id(const Block& b,int dim){
        if(dim<2)return dim?b.b:b.a;
        return b.C[dim-2].var;
    }
    static int contradiction_if_input(const Log& w,const Dist& excluded,
                                      Dist& output,const Dist& fallback){
        Log copy=w;Base::exclude(copy,excluded);
        return !Base::distribution(copy,output,fallback);
    }
    static Wset items(const Block& b,const Messages& in){
        Wset w;w.reserve(b.C.size());
        for(std::size_t i=0;i<b.C.size();++i)w.push_back(table(b.C[i],in[2+i]));
        return w;
    }
    static std::pair<Joint,Joint> anchor_tables(const Messages& in){
        Joint A,B;
        for(int i=0;i<K;++i)for(int j=0;j<K;++j){
            A[i*K+j]=in[0][i];B[i*K+j]=in[1][j];
        }
        return {A,B};
    }
    void inputs(int bid,Messages& r)const{
        const Block& b=blocks_[bid];
        r.resize(2+b.C.size());
        for(int j=0;j<int(r.size());++j){
            const int u=id(b,j);
            contradiction_if_input(logs(u),messages_[bid][j],r[j],priors_[u]);
        }
    }
public:
    explicit Anchored(int n):priors_(n),adjacent_(n){
        assert(n>=0);for(auto& p:priors_)p.fill(1./K);
    }
    int vertices()const{return int(priors_.size());}
    int blocks()const{return int(blocks_.size());}
    const Block& block(int i)const{return blocks_.at(i);}
    bool set_prior(int u,Dist d){
        if(u<0||u>=vertices())return false;
        for(auto v:d)if(!(v>=0.)||!std::isfinite(v))return false;
        double m=*std::max_element(d.begin(),d.end());
        if(!(m>0.))return false;
        for(auto& v:d)v/=m;
        if(!Base::norm(d,priors_[u]))return false;
        priors_[u]=d;return true;
    }
    // Input coordinates of Mass::key are (a,b,leaf.var), not sorted order.
    // Variables in a block must be distinct. On constraint error, no change.
    bool add(int a,int b,std::vector<Leaf> children){
        if(a<0||b<0||a>=vertices()||b>=vertices()||a==b||children.empty())return false;
        std::vector<int> labels{a,b};labels.reserve(2+children.size());
        for(auto& f:children){
            if(f.var<0||f.var>=vertices()||!(f.floor>=0.)||!std::isfinite(f.floor))return false;
            labels.push_back(f.var);
            double max=f.floor;
            for(auto [i,w]:f.adds){
                if(i>=K*K*K||!(w>=0.)||!std::isfinite(w))return false;
                max=std::max(max,w);
            }
            // Normalize the magnitude of arbitrary generic potential values
            // before summing. Constant factor scales are unidentifiable.
            if(max>0.){f.floor/=max;for(auto& h:f.adds)h.weight/=max;}
        }
        std::sort(labels.begin(),labels.end());
        if(std::adjacent_find(labels.begin(),labels.end())!=labels.end())return false;
        const int bi=blocks();
        blocks_.push_back({a,b,std::move(children)});
        Messages x(2+blocks_.back().C.size());
        for(int d=0;d<int(x.size());++d){x[d].fill(1./K);adjacent_[id(blocks_.back(),d)].push_back({bi,d});}
        messages_.push_back(std::move(x));return true;
    }
    // The stop function may be any safe, fast Boolean callback. Entire iterations
    // commit together, so interruption leaves the last committed state intact.
    template<class Stop> Result run(int iterations,double damping,Stop stop){
        assert(iterations>=0&&0.<damping&&damping<=1.);
        Result r;
        auto next=messages_,in=messages_;
        for(int pass=0;pass<iterations;++pass){
            for(int u=0;u<vertices();++u){
                if(!(u%16)&&stop()){r.stopped=true;return r;}
                const auto w=logs(u);
                for(auto [b,d]:adjacent_[u])
                    r.contradictions+=contradiction_if_input(w,messages_[b][d],in[b][d],priors_[u]);
            }
            int messages=0;double err=0.;
            for(int k=0;k<blocks();++k){
                if(stop()){r.stopped=true;return r;}
                const auto& b=blocks_[k];const auto& d=in[k];auto& o=next[k];
                auto z=items(b,d);
                const auto [A,B]=anchor_tables(d);
                const Product sums(z,d[0],d[1]);
                const Joint uv=sums.without(&A),vu=sums.without(&B);
                for(int t=0;t<2;++t)o[t].fill(0.);
                for(int i=0;i<K;++i)for(int j=0;j<K;++j){
                    o[0][i]+=uv[i*K+j];o[1][j]+=vu[i*K+j];
                }
                for(std::size_t j=0;j<b.C.size();++j){
                    if((j%8)==7&&stop()){r.stopped=true;return r;}
                    const auto& f=b.C[j];const auto w=sums.without(&z[j]);
                    o[j+2].fill(f.floor*std::accumulate(w.begin(),w.end(),0.));
                    for(auto [id,value]:f.adds)o[j+2][id%K]+=value*w[id/K];
                }
                for(int t=0;t<int(o.size());++t){
                    r.contradictions+=!Base::norm(o[t],messages_[k][t]);
                    for(int i=0;i<K;++i){
                        auto& v=o[t][i];
                        v=damping*v+(1.-damping)*messages_[k][t][i];
                        err=std::max(err,std::abs(v-messages_[k][t][i]));
                    }
                    ++messages;
                }
            }
            messages_.swap(next);++r.rounds;r.completed_messages+=messages;r.last_error=err;
            if(err<=1e-13)break;
        }
        return r;
    }
    Dist marginal(int u)const{
        Dist z;Base::distribution(logs(u),z,priors_[u]);return z;
    }
    // If no assignment has positive belief under current cavity messages,
    // possible=false; caller can fall back to the protected incumbent.
    BlockPairs pairs(int bid)const{
        const auto& b=blocks_.at(bid);
        Messages d;inputs(bid,d);const auto z=items(b,d);
        const Product sums(z,d[0],d[1]);
        BlockPairs r;
        r.anchor=sums.without();
        r.possible=norm(r.anchor);
        r.leaf.resize(b.C.size());
        for(std::size_t j=0;j<b.C.size();++j){
            const auto w=sums.without(&z[j]);Dist wa{},wb{};
            for(int t=0;t<P;++t){wa[t/K]+=w[t];wb[t%K]+=w[t];}
            auto& [A,B]=r.leaf[j];const auto& f=b.C[j];const auto& c=d[j+2];
            for(int s=0;s<K;++s)for(int t=0;t<K;++t){
                A[s*K+t]=wa[s]*f.floor*c[t];
                B[s*K+t]=wb[s]*f.floor*c[t];
            }
            for(auto [id,v]:f.adds){
                const int t=id%K,p=id/K;
                const double m=v*w[p]*c[t];
                A[(p/K)*K+t]+=m;B[(p%K)*K+t]+=m;
            }
            const bool ap=norm(A),bp=norm(B);
            r.possible=r.possible&&ap&&bp;
        }
        return r;
    }
};
}
#endif
