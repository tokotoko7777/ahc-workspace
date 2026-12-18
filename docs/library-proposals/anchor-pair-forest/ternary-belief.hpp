#ifndef AHC_TERNARY_BELIEF_HPP
#define AHC_TERNARY_BELIEF_HPP
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <utility>
#include <vector>

// Categorical ternary factors with a uniform non-negative floor plus sparse masses.
// Exact sum-product on factor forests at convergence; approximate on loopy components.
// A stopped iteration does not commit incomplete factor messages.
namespace ahc_ternary_belief {
template<int K>struct Belief {
    static_assert(2<=K&&K<=40);
    using Dist=std::array<double,K>;
    using Joint=std::array<double,K*K>;
    struct Mass {std::uint16_t key;double weight;};
    struct Entry{int id,dim;};
    struct Factor{
        std::array<int,3> vars;
        std::vector<Mass> adds;
        double floor;
    };
    struct Result{
        int rounds=0,completed_messages=0,contradictions=0;
        double last_error=0;
        bool stopped=false;
    };
    std::vector<Dist> prior;
    std::vector<std::vector<Entry>> incident;
    std::vector<Factor> F;
    std::vector<std::array<Dist,3>> msg;
    using Logs=std::array<std::pair<double,int>,K>;
    explicit Belief(int n):prior(n),incident(n){
        assert(n>=0);
        for(auto& p:prior)p.fill(1./K);
    }
    static unsigned encode(int a,int b,int c){
        assert(0<=a&&a<K&&0<=b&&b<K&&0<=c&&c<K);return (a*K+b)*K+c;
    }
    static std::array<int,3> digits(unsigned q){
        return {int(q/(K*K)),int(q/K)%K,int(q%K)};
    }
    static bool norm(Dist& x,const Dist& fallback){
        double d=std::accumulate(x.begin(),x.end(),0.);
        if(!(d>0.)||!std::isfinite(d)){x=fallback;return false;}
        for(auto& v:x)v/=d;
        return true;
    }
    bool set_prior(int v,Dist p){
        if(v<0||v>=int(prior.size()))return false;
        for(double x:p)if(!(x>=0.)||!std::isfinite(x))return false;
        const auto z=prior[v];if(!norm(p,z))return false;
        prior[v]=p;return true;
    }
    bool add(std::array<int,3> v,double floor,std::vector<Mass> x){
        if(!(floor>=0.)||!std::isfinite(floor)||v[0]==v[1]||v[0]==v[2]||v[1]==v[2])return false;
        for(int u:v)if(u<0||u>=int(prior.size()))return false;
        for(auto a:x)if(a.key>=K*K*K||!(a.weight>=0.)||!std::isfinite(a.weight))return false;
        const int f=F.size();F.push_back({v,std::move(x),floor});
        auto& w=msg.emplace_back();
        for(int j=0;j<3;++j){w[j].fill(1./K);incident[v[j]].push_back({f,j});}
        return true;
    }
    static void factor_logs(Logs& w,const Dist& z){
        for(int s=0;s<K;++s)if(z[s]>0.)w[s].first+=std::log(z[s]);else ++w[s].second;
    }
    Logs logs(int u)const{
        Logs w{};factor_logs(w,prior[u]);
        for(auto [f,d]:incident[u])factor_logs(w,msg[f][d]);
        return w;
    }
    static void exclude(Logs& w,const Dist& z){
        for(int s=0;s<K;++s)if(z[s]>0.)w[s].first-=std::log(z[s]);else --w[s].second;
    }
    static bool distribution(const Logs& w,Dist& y,const Dist& fallback){
        double max=-std::numeric_limits<double>::infinity();
        for(auto [value,zeros]:w){assert(zeros>=0);if(!zeros)max=std::max(max,value);}
        if(!std::isfinite(max)){y=fallback;return false;}
        for(int x=0;x<K;++x)y[x]=w[x].second?0.:std::exp(w[x].first-max);
        return norm(y,fallback);
    }
    template<class Stop>
    Result run(int iterations,double update,Stop stop){
        assert(iterations>=0&&0.<update&&update<=1.);
        Result r;
        std::vector<std::array<Dist,3>> input(F.size()),next(F.size());
        for(int step=0;step<iterations;++step){
            for(int u=0;u<int(prior.size());++u){
                if(!(u%16)&&stop()){r.stopped=true;return r;}
                const auto li=logs(u);
                for(auto [f,v]:incident[u]){
                    auto x=li;exclude(x,msg[f][v]);
                    r.contradictions+=!distribution(x,input[f][v],prior[u]);
                }
            }
            double delta=0.;int messages=0;
            for(int k=0;k<int(F.size());++k){
                if(!(k%16)&&stop()){r.stopped=true;return r;}
                const auto& f=F[k];const auto& a=input[k];
                auto& out=next[k];
                for(auto& v:out)v.fill(f.floor);
                for(auto [id,w]:f.adds){
                    auto [s,t,u]=digits(id);
                    out[0][s]+=w*a[1][t]*a[2][u];
                    out[1][t]+=w*a[0][s]*a[2][u];
                    out[2][u]+=w*a[0][s]*a[1][t];
                }
                for(int j=0;j<3;++j){
                    r.contradictions+=!norm(out[j],msg[k][j]);
                    for(int t=0;t<K;++t){
                        out[j][t]=update*out[j][t]+(1.-update)*msg[k][j][t];
                        delta=std::max(delta,std::abs(out[j][t]-msg[k][j][t]));
                    }
                    ++messages;
                }
            }
            msg.swap(next);r.rounds=step+1;r.completed_messages+=messages;r.last_error=delta;
            if(delta<=1e-13)break;
        }
        return r;
    }
    Dist marginal(int u)const{
        Dist z;distribution(logs(u),z,prior[u]);return z;
    }
    Joint pair(int f,int a,int b)const{
        assert(0<=f&&f<int(F.size())&&0<=a&&a<=2&&0<=b&&b<=2&&a!=b);
        std::array<Dist,3> x;
        const auto& u=F[f];
        for(int j=0;j<3;++j){
            const int v=u.vars[j];auto w=logs(v);exclude(w,msg[f][j]);distribution(w,x[j],prior[v]);
        }
        Joint w{};
        for(auto [z,t]:u.adds){
            auto d=digits(z);
            w[d[a]*K+d[b]]+=t*x[0][d[0]]*x[1][d[1]]*x[2][d[2]];
        }
        double sum=0.;
        for(int s=0;s<K;++s)for(int t=0;t<K;++t){
            auto& q=w[s*K+t];q+=u.floor*x[a][s]*x[b][t];sum+=q;
        }
        if(sum>0.&&std::isfinite(sum)){for(auto& z:w)z/=sum;}
        else{
            const auto i=marginal(u.vars[a]),j=marginal(u.vars[b]);
            for(int s=0;s<K;++s)for(int t=0;t<K;++t)w[s*K+t]=i[s]*j[t];
        }
        return w;
    }
};
}
#endif
