#pragma once

#include "split_reserve.hpp"

namespace split_reserve {
struct TailStats {
    uint64_t candidates=0,positions=0;
    int links=0;
    double saved_error=0;
};

// Only fuse after the last pour into both labels. From then on, both colors
// would otherwise remain fixed until consumed. The entire affected suffix of
// both wells is visible, so this is a certified improvement, not a proxy.
inline Plan finish_sealed_tails(const Plan& original,int n,int h,int T,int D,
                    const std::vector<Color>& tube,const std::vector<Color>& target,
                    Clock::time_point deadline,TailStats* stats=nullptr) {
    if(int(original.events.size())>=T || n%2)return original;
    for(const auto& a:original.events)if(a.type!=1&&a.type!=2)return original;
    const int w=original.cells,bins=n/w,total=n*bins;
    struct Draw{int pos,desired;double raw;};
    struct Suffix {
        Color color{};
        int mass=0,last=-1;
        std::vector<Draw> tail;
    };
    std::vector<Suffix> well(total);
    int delivery=0,pours=0;
    double E=0;
    auto group=[&](int flat) {return (flat/n)*bins+flat%n/w;};
    for(int i=0;i<int(original.events.size());++i) {
        const auto& a=original.events[i];
        auto& q=well[group(a.a)];
        if(a.type==1) {
            assert(q.mass<w);
            q.color=combine(q.color,tube[a.tube],q.mass,1);
            ++q.mass;++pours;q.last=i;q.tail.clear();
        } else {
            assert(q.mass>0 && delivery<h);
            double cost=std::sqrt(norm_squared(q.color,target[delivery]));
            E+=cost;q.tail.push_back({i,delivery++,cost});--q.mass;
        }
    }
    assert(delivery==h && pours==original.pours);
    struct Edge {int a,b,pos;double gain;};
    std::vector<Edge> picks;
    uint64_t cases=0,tries=0;
    for(int a=0;a<total&&Clock::now()<deadline;++a)for(int b=a+1;b<total;++b) {
        const auto& x=well[a]; const auto& y=well[b];
        if((x.tail.empty()&&!x.mass)||(y.tail.empty()&&!y.mass)) continue;
        const int lock=std::max(x.last,y.last);
        auto after=[&](const auto& v) {
            return std::upper_bound(v.begin(),v.end(),lock,
                [](int t,const Draw& d){return t<d.pos;});
        };
        auto i=after(x.tail),j=after(y.tail);
        const auto m=x.tail.end(),r=y.tail.end();
        if((i==m&&!x.mass)||(j==r&&!y.mass)) continue;
        ++cases;
        double gain=0;
        int at=-1;
        while(i!=m||j!=r) {
            const int a_grams=(m-i)+x.mass,b_grams=(r-j)+y.mass;
            if(!a_grams||!b_grams)break;
            const bool x_first=(j==r||(i!=m&&i->pos<j->pos));
            const int tick=x_first?i->pos:j->pos;
            const auto c=combine(x.color,y.color,a_grams,b_grams);
            double g=0.;
            for(auto k=i;k!=m;++k) g+=k->raw-std::sqrt(norm_squared(c,target[k->desired]));
            for(auto k=j;k!=r;++k) g+=k->raw-std::sqrt(norm_squared(c,target[k->desired]));
            ++tries;
            if(g>gain)gain=g,at=tick;
            if(x_first)++i;else ++j;
        }
        if(gain>1e-9)picks.push_back({a,b,at,gain});
    }
    if(stats){stats->candidates=cases;stats->positions=tries;}
    if(picks.empty())return original;
    std::sort(picks.begin(),picks.end(),[](const Edge& a,const Edge& b) {
        if(a.gain!=b.gain)return a.gain>b.gain;
        if(a.pos!=b.pos)return a.pos<b.pos;
        return std::pair(a.a,a.b)<std::pair(b.a,b.b);
    });
    std::vector<int> map(total,-1),used(total);
    std::vector<std::pair<int,int>> at(original.events.size(),{-1,-1});
    int count=0;
    double error=E;
    for(auto [a,b,pos,gain]:picks) {
        if(int(original.events.size())+count==T)break;
        if(map[a]>=0||map[b]>=0)continue;
        // Each pair is placed vertically across rows 2r and 2r+1; the
        // membership permutation is free because all initial wells are equal.
        int u=2*(count/bins)*bins+count%bins,v=u+bins;
        assert(v<total && at[pos].first<0);
        map[a]=u;map[b]=v;
        used[u]=used[v]=1;
        at[pos]={u,v};
        ++count;error-=gain;
    }
    const long long score=1+1LL*D*(pours-h)+std::llround(error*1e4);
    if(!count||score>=original.absolute)return original;
    int j=0;
    for(int i=0;i<total;++i)if(map[i]<0) {
        while(used[j])++j;
        map[i]=j;used[j]=1;
    }
    auto cell=[&](int a){return (a/bins)*n+(a%bins)*w;};
    Plan out=original;
    out.events.clear();out.events.reserve(original.events.size()+count);
    for(int i=0;i<int(original.events.size());++i) {
        const auto [u,v]=at[i];
        if(u>=0) out.events.push_back({4,cell(u),cell(v)});
        auto a=original.events[i];
        a.a=cell(map[group(a.a)]);
        out.events.push_back(a);
    }
    out.pairs+=count;out.sum_error=error;out.absolute=score;
    if(stats){stats->links=count;stats->saved_error=E-error;}
    return out;
}
}
