#pragma once
// Integrate opportunity measured by an analytic demand proxy, not hidden demand.
// Times below are relative to the currently observed arrival.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>
namespace lease_opportunity {
struct Lease{int duration,area;};
struct Past{int duration,area;double density;};
inline double recent_event_integral(double first,double last,double y0,double y1,double cap){
    assert(first<=last&&0<cap);
    const auto primitive=[&](double x){
        if(x<=0)return 0.0;
        if(x<=cap)return x*x*.5;
        return cap*x-cap*cap*.5;
    };
    if(std::abs(y1-y0)<1e-9)return (last-first)*std::clamp(y0,0.,cap);
    return (last-first)*(primitive(y1)-primitive(y0))/(y1-y0);
}
// y(t)=base-future*exp(-t/theta). Threshold crossings are solved analytically.
inline double clamped_exponential(double first,double last,double base,double future,double theta,double cap){
    assert(first<=last&&future>=0&&theta>0&&cap>0);
    if(future==0)return (last-first)*std::clamp(base,0.,cap);
    auto root=[&](double y){
        if(base<=y)return last;
        const double x=theta*std::log(future/(base-y));
        return std::clamp(x,first,last);
    };
    const double left=root(0),right=root(cap);
    return base*(right-left)+future*theta*(std::exp(-right/theta)-std::exp(-left/theta))+cap*(last-right);
}
inline double old_proxy_exact(int area,int candidate_duration,int capacity,
                           const std::vector<Lease>& known,double mean_people,double mean_duration,double rate){
    assert(area>0&&candidate_duration>0&&capacity>0&&mean_duration>0&&rate>=0);
    std::vector<Lease> end=known;
    std::sort(end.begin(),end.end(),[](auto a,auto b){return a.duration<b.duration;});
    int used=0;
    for(auto l:known){assert(l.duration>0&&l.area>0);used+=l.area;}
    const double factor=.84*rate*mean_people*mean_duration;
    double loss=0;int last=0;
    auto part=[&](int t){
        const double y=(area+used+factor)/capacity;
        loss+=clamped_exponential(last,t,(y-.68)/.51,factor/(capacity*.51),mean_duration,1.4);
        last=t;
    };
    for(auto l:end){
        if(l.duration>=candidate_duration)break;
        part(l.duration);used-=l.area;
    }
    part(candidate_duration);
    return loss/candidate_duration;
}
inline double empirical_displacement(int area,int duration,int capacity,const std::vector<Lease>& known,
                                     const std::vector<Past>& past,double rate,double min_density){
    assert(area>0&&duration>0&&capacity>0&&rate>=0&&!past.empty());
    struct Event{int at;double slope;int fixed;};
    std::vector<Event> e;
    int busy=0;
    for(auto g:known)if(g.duration>0){
        busy+=g.area;
        if(g.duration<duration)e.push_back({g.duration,0,-g.area});
    }
    const double c=.84*rate/past.size();
    double slope=0;
    for(auto p:past)if(p.density>=min_density){
        slope+=c*p.area;
        if(p.duration<duration)e.push_back({p.duration,-c*p.area,0});
    }
    std::sort(e.begin(),e.end(),[](const Event& a,const Event& b){return a.at<b.at;});
    double f=0,price=0;int last=0;
    // The same documented packing slack for both total- and premium-flow arms.
    // It is not a hard legal bound, only a common economic capacity proxy.
    const double effective=.86*capacity;
    auto event=[&](int t){
        const double g=f+std::max(0.,slope)*(t-last);
        const double x=(busy+f+area-effective)/area,y=(busy+g+area-effective)/area;
        price+=recent_event_integral(last,t,x,y,1.);
        f=g;last=t;
    };
    for(auto z:e){event(z.at);slope+=z.slope;busy+=z.fixed;}
    event(duration);
    return price/duration;
}
}
