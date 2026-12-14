// Included after the pre-existing Grid and GaussianModel definitions.
#include "probe_value.hpp"
#include <tuple>
namespace route_probe {
using Path=std::pair<std::string,std::vector<int>>;
struct Counters {
    int scheduled=0, uncertain=0, opposed=0, eligible=0;
    int would_fixed=0, would_tempered=0, objectives_disagree=0;
    int override_path=0, first_divergent_turn=-1;
    double extra_sec=0, modified_predicted_cost=0;
};
std::vector<int> counts(const GaussianModel& m,const Path& a) {
    std::vector<int> x(m.size);
    for(int e:a.second)++x[m.feature[e]];
    return x;
}
double dot(const std::vector<int>& a,const std::vector<double>& b) {
    double v=0.;
    for(int i=0;i<int(a.size());++i) v+=a[i]*b[i];
    return v;
}
probe_value::Component project(const GaussianModel& m,const Path& path,
    const std::vector<int>& obs,const std::vector<int>& contrast,double target_mean) {
    std::vector<double> cx(m.size,0.0);
    for(int i=0;i<m.size;++i) if(obs[i]) {
        const double* row=m.covariance.data()+i*m.size;
        for(int j=0;j<m.size;++j)cx[j]+=obs[i]*row[j];
    }
    double prediction=dot(obs,m.mean);
    double noise=std::max(1.,prediction*prediction/300.+m.extra_noise*path.second.size());
    return {prediction,std::max(1e-9,noise+dot(obs,cx)),target_mean,dot(contrast,cx)};
}
void choose(int s,int t,int turn,const Grid& grid,const GaussianModel& a,const GaussianModel& b,
            double p,Path& incumbent,Counters& stat) {
    ++stat.scheduled;
    if(p<.10||p>.90)return;
    ++stat.uncertain;

    EdgeCosts mean,explore;
    for(int e=0;e<EDGES;++e) {
        int i=a.feature[e],j=b.feature[e];
        double x=a.mean[i],y=b.mean[j];
        double v=p*a.covariance[i*a.size+i]+(1.-p)*b.covariance[j*b.size+j]+p*(1.-p)*(x-y)*(x-y);
        mean.values[e]=std::clamp(p*x+(1.-p)*y,.8,9.);
        explore.values[e]=std::clamp(p*x+(1.-p)*y-2.25*std::sqrt(std::max(0.,v)),.8,9.);
    }
    std::array<Path,3> routes{incumbent,grid.route(s,t,mean),grid.route(s,t,explore)};
    std::array<bool,3> unique{true,true,true};
    std::array<std::vector<int>,3> x0,x1;
    std::array<double,3> m0{},m1{},pred{};
    int best=0;
    for(int i=0;i<3;++i) {
        for(int j=0;j<i;++j)if(routes[i].first==routes[j].first)unique[i]=false;
        if(!unique[i])continue;
        x0[i]=counts(a,routes[i]); x1[i]=counts(b,routes[i]);
        m0[i]=dot(x0[i],a.mean);m1[i]=dot(x1[i],b.mean);
        pred[i]=p*m0[i]+(1.-p)*m1[i];
        if(pred[i]<pred[best])best=i;
    }
    int rival=-1;
    bool has_opposed=false;
    for(int i=0;i<3;++i)if(unique[i]&&i!=best) {
        const double d0=m0[i]-m0[best],d1=m1[i]-m1[best];
        if(d0*d1>=0.)continue;
        has_opposed=true;
        if(pred[i]>1.02*pred[best])continue;
        if(rival<0||pred[i]<pred[rival])rival=i;
    }
    stat.opposed+=has_opposed;
    if(rival<0)return;
    ++stat.eligible;
    std::vector<int> d0=x0[rival],d1=x1[rival];
    for(int j=0;j<a.size;++j)d0[j]-=x0[best][j];
    for(int j=0;j<b.size;++j)d1[j]-=x1[best][j];
    const double g0=m0[rival]-m0[best],g1=m1[rival]-m1[best];
    std::array<probe_value::Value,3> info{};
    for(int i=0;i<3;++i)if(unique[i]&&pred[i]<=1.02*pred[0]) {
        info[i]=probe_value::score({
            project(a,routes[i],x0[i],d0,g0),
            project(b,routes[i],x1[i],d1,g1)},p);
    }
    const auto select=[&](bool temper) {
        const auto value=[&](int i){return temper?info[i].tempered:info[i].fixed;};
        int k=0;
        for(int i=1;i<3;++i) {
            if(!unique[i]||pred[i]>1.02*pred[0]||value(i)<=value(0)+1e-5*pred[0])continue;
            if(pred[i]-8.*value(i)<pred[k]-8.*value(k))k=i;
        }
        return k;
    };
    const int j0=select(false),j1=select(true);
    stat.would_fixed+=(j0!=0);
    stat.would_tempered+=(j1!=0);
    if(j0!=j1) {
        ++stat.objectives_disagree;
        if(stat.first_divergent_turn<0)stat.first_divergent_turn=turn;
    }
#if AHC003_PROBE_ARM == 1
    const int choice=j0;
#elif AHC003_PROBE_ARM == 2
    const int choice=j1;
#else
    const int choice=0; // both alternatives logged, actual route stays unmodified
#endif
    if(choice) {
        ++stat.override_path;
        stat.modified_predicted_cost+=pred[choice]-pred[0];
        incumbent=std::move(routes[choice]);
    }
}
}
