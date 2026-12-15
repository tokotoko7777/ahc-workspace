// AHC050: exact four-item full-suffix comparisons by joining both directions.
// The suffix continuation and OrthogonalSlideGrid are the own frozen incumbent:
// https://github.com/tokotoko7777/ahc-workspace/tree/369761882afe4a63f254cb9752a8563ce55f1697
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <numeric>
#include <vector>

namespace exact_window {
using Clock=std::chrono::steady_clock;
constexpr double eps=1e-10;
struct Meter {
    long long w2=0,w4=0,p2=0,p4=0,sweeps=0,cut=0,accept2=0,accept4=0,escape4=0,moved34=0;
    double gain=0.,gain4=0.,gain_escape=0.;
};
inline double dot(const std::vector<double>& x,const std::vector<double>& y) {
    return std::inner_product(x.begin(),x.end(),y.begin(),0.0);
}
struct Four {
    const int n;
    std::vector<double> first,cache;
    std::array<std::vector<double>,4> second,last;
    std::array<std::vector<double>,16> back_pair;
    explicit Four(int n_):n(n_),first(n),cache(n) {
        for(auto& v:second)v.resize(n);
        for(auto& v:last)v.resize(n);
        for(auto& v:back_pair)v.resize(n);
    }
    // From immediately before a slide, record this step's reward and
    // continuation for each possible starting cell.
    void back(const OrthogonalSlideGrid& board,int kill,
              const std::vector<double>& future,std::vector<double>& now) {
        for(int v=0;v<n;++v)cache[v]=1.+future[v];
        cache[kill]=0.;
        for(int u=0;u<n;++u) {
            auto [a,b,c,d]=board.destinations(u);
            now[u]=board.blocked(u)?0.:.25*(cache[a]+cache[b]+cache[c]+cache[d]);
        }
    }
    std::array<double,24> measure(OrthogonalSlideGrid& board,const std::array<int,4>& ids,
                                  const std::vector<double>& mass,double survival,
                                  const std::vector<double>& future) {
        board.redistribute(mass,first);
        // Prefix has only one slide depending on which cells have been removed.
        for(int a=0;a<4;++a) {
            board.set_blocked(ids[a],true);
            board.redistribute(first,second[a]);
            board.set_blocked(ids[a],false);
        }
        // Board before the last move depends only on the last cell chosen.
        for(int d=0;d<4;++d) {
            for(int z=0;z<4;++z)if(z!=d)board.set_blocked(ids[z],true);
            back(board,ids[d],future,last[d]);
            for(int z=0;z<4;++z)if(z!=d)board.set_blocked(ids[z],false);
        }
        // Board before the third move depends on the *set* of first two cells.
        for(int a=0;a<4;++a) for(int b=a+1;b<4;++b) {
            int c=-1,d=-1;
            for(int z=0;z<4;++z)if(z!=a&&z!=b) { if(c<0)c=z;else d=z; }
            board.set_blocked(ids[a],true);board.set_blocked(ids[b],true);
            back(board,ids[c],last[d],back_pair[4*c+d]);
            back(board,ids[d],last[c],back_pair[4*d+c]);
            board.set_blocked(ids[a],false);board.set_blocked(ids[b],false);
        }
        std::array<int,4> perm{0,1,2,3};
        std::array<double,24> score{};
        int j=0;
        do {
            auto [a,b,c,d]=perm;
            const double r1=survival-first[ids[a]],r2=r1-second[a][ids[b]];
            // The already closed cells a and b have zero continuation in
            // back_pair, so second[a][b] is removed without copying second[a].
            score[j++]=r1+r2+dot(second[a],back_pair[4*c+d]);
        } while(std::next_permutation(perm.begin(),perm.end()));
        return score;
    }
};

inline suffix_swap::Improvement sweep(int n,const std::vector<unsigned char>& initial,
                const std::vector<int>& order,int width,int offset,Clock::time_point deadline,
                Meter& meter) {
    const int m=n*n,k=order.size();
    const auto future=suffix_swap::continuation(n,order);
    suffix_swap::Improvement result{order,0.};
    OrthogonalSlideGrid board(n,n,initial);
    std::vector<double> mass(m),step(m),orig(m),swap(m);
    Four four(m);
    for(int v:order)mass[v]=1./k;
    double survive=1.;
    auto place=[&](int v) {
        board.redistribute(mass,step);
        survive-=step[v];
        result.expected+=survive;
        step[v]=0.;
        mass.swap(step);
        board.set_blocked(v,true);
    };
    int t=0;
    for(;t<std::min(offset,k);++t)place(order[t]);
    for(;t+width<=k;t+=width) {
        if(Clock::now()>=deadline) {
            ++meter.cut;
            // Prefix is committed, remainder is still the exact precomputed suffix.
            result.expected+=dot(mass,future[t]);
            return result;
        }
        if(width==2) {
            ++meter.w2;meter.p2+=2;
            const int a=order[t],b=order[t+1];
            board.redistribute(mass,step);
            auto trial=[&](int x,int y,std::vector<double>& after) {
                board.set_blocked(x,true);
                board.redistribute(step,after);
                board.set_blocked(x,false);
                const double r1=survive-step[x],r2=r1-after[y];
                after[y]=0.;
                return std::pair(r1+r2,r2);
            };
            const auto [e0,s0]=trial(a,b,orig);
            const auto [e1,s1]=trial(b,a,swap);
            const double d=e1+dot(swap,future[t+2])-(e0+dot(orig,future[t+2]));
            if(d>eps) {
                std::swap(result.path[t],result.path[t+1]);
                result.expected+=e1;survive=s1;mass.swap(swap);
                ++meter.accept2;meter.gain+=d;
            } else {
                result.expected+=e0;survive=s0;mass.swap(orig);
            }
            board.set_blocked(a,true);board.set_blocked(b,true);
        } else {
            ++meter.w4;meter.p4+=24;
            std::array<int,4> v{order[t],order[t+1],order[t+2],order[t+3]};
            const auto es=four.measure(board,v,mass,survive,future[t+4]);
            std::array<int,4> p{0,1,2,3},best=p;
            int j=0; double highest=es[0],neighbor=es[0];
            do {
                int hd=0;for(int z=0;z<4;++z)hd+=p[z]!=z;
                if(hd==2 && (p[0]==1 || p[1]==2 || p[2]==3))
                    neighbor=std::max(neighbor,es[j]);
                if(es[j]>highest+eps) { highest=es[j];best=p; }
                ++j;
            } while(std::next_permutation(p.begin(),p.end()));
            if(highest>es[0]+eps) {
                ++meter.accept4;meter.gain+=highest-es[0];meter.gain4+=highest-es[0];
                if(neighbor<=es[0]+eps) {
                    ++meter.escape4;meter.gain_escape+=highest-es[0];
                }
                int moved=0;for(int z=0;z<4;++z)moved+=best[z]!=z;
                meter.moved34+=(moved>=3);
            }
            const int a=best[0],b=best[1];
            const double s1=survive-four.first[v[a]];
            survive=s1-four.second[a][v[b]];
            result.expected+=s1+survive;
            mass.swap(four.second[a]);
            mass[v[b]]=0.;
            board.set_blocked(v[a],true);board.set_blocked(v[b],true);
            for(int j2=0;j2<4;++j2)result.path[t+j2]=v[best[j2]];
            place(v[best[2]]);place(v[best[3]]);
        }
    }
    for(;t<k;++t)place(order[t]);
    return result;
}
}
