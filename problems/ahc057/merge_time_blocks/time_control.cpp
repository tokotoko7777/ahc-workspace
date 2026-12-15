#pragma GCC optimize("O3")
#include <algorithm>
#include <bit>
#include <cassert>
#include <random>
#include <array>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <tuple>
#include <utility>
#include <vector>
// Inlined own library/periodic-closest-approach.hpp.
#include <algorithm>
#include <bit>
#include <cassert>
#include <random>
#include <cmath>
#include <limits>

struct PeriodicApproach {
    int time;
    double squared_distance;
};

// Exact nearest integer sample on a rectangular torus, up to floating-point precision.
// Positive periods, lo <= hi, finite inputs and image indices fitting long long.
// Image sweep work is proportional to the product of the wrap counts in the two axes.
inline PeriodicApproach periodic_closest_approach(double dx, double dy, double vx, double vy,
                                                    double px, double py, int lo, int hi) {
    const double a=dx+lo*vx,b=dx+hi*vx,c=dy+lo*vy,d=dy+hi*vy;
    const auto image=[](double x,double period){return static_cast<long long>(std::floor(x/period+.5));};
    const double speed=vx*vx+vy*vy;
    PeriodicApproach best{lo,std::numeric_limits<double>::infinity()};
    for(long long ix=image(std::min(a,b),px);ix<=image(std::max(a,b),px);++ix) {
        for(long long iy=image(std::min(c,d),py);iy<=image(std::max(c,d),py);++iy) {
            const double x=dx-ix*px,y=dy-iy*py;
            const double t=speed==0 ? lo : std::clamp(-(x*vx+y*vy)/speed,double(lo),double(hi));
            const int p=static_cast<int>(std::floor(t)),q=static_cast<int>(std::ceil(t));
            for(int u : {p,q}) {
                const double xx=x+u*vx,yy=y+u*vy;
                const double f=xx*xx+yy*yy;
                if(f<best.squared_distance || (f==best.squared_distance && u<best.time))
                    best={u,f};
            }
        }
    }
    return best;
}


struct Point {
    double x{},y{};
    Point operator+(Point a) const {return {x+a.x,y+a.y};}
    Point operator-(Point a) const {return {x-a.x,y-a.y};}
    Point operator*(double s) const {return {x*s,y*s};}
};
struct Plan {
    int cost{};
    std::vector<std::tuple<int,int,int>> edges;
    void add(const Plan& p) {
        cost+=p.cost;
        edges.insert(edges.end(),p.edges.begin(),p.edges.end());
    }
};
struct Problem {
    int n,T,m,k,L;
    std::vector<Point> p,v;
    double norm2(Point a) const {
        const double x=std::remainder(a.x,L),y=std::remainder(a.y,L);
        return x*x+y*y;
    }
    int edge(Point a,Point b) const { return std::lround(std::sqrt(norm2(a-b))); }
    std::vector<std::vector<int>> partition(const std::vector<Point>& pts,int first) const {
        std::vector<Point> center{pts[first]};
        std::vector<double> near(n,std::numeric_limits<double>::infinity());
        while(int(center.size())<m) {
            for(int i=0;i<n;++i) near[i]=std::min(near[i],norm2(pts[i]-center.back()));
            center.push_back(pts[std::max_element(near.begin(),near.end())-near.begin()]);
        }
        std::vector<std::vector<int>> group(m);
        for(int repeat=0;repeat<5;++repeat) {
            for(auto& g:group) g.clear();
            std::vector<int> used(n);
            std::vector<std::vector<double>> dist(n,std::vector<double>(m));
            for(int i=0;i<n;++i) for(int j=0;j<m;++j) dist[i][j]=norm2(pts[i]-center[j]);
            for(int pos=0;pos<n;++pos) {
                double max_gap=-1;
                int pick=-1,gid=-1;
                for(int i=0;i<n;++i) if(!used[i]) {
                    double d1=1e30,d2=1e30;
                    int id=-1;
                    for(int j=0;j<m;++j) if(int(group[j].size())<k) {
                        double d=dist[i][j];
                        if(d<d1) d2=d1,d1=d,id=j;
                        else if(d<d2) d2=d;
                    }
                    if(d2-d1>max_gap) max_gap=d2-d1,pick=i,gid=id;
                }
                used[pick]=true;group[gid].push_back(pick);
            }
            for(int j=0;j<m;++j) {
                Point shift{};
                for(int i:group[j]) {
                    Point d=pts[i]-center[j];
                    shift=shift+Point{std::remainder(d.x,L),std::remainder(d.y,L)};
                }
                center[j]=center[j]+shift*(1.0/k);
            }
        }
        return group;
    }
    Plan mst(const std::vector<int>& g,const std::vector<Point>& pts,int t) const {
        Plan out;
        std::vector<int> dist(k,1<<30),pre(k,-1),used(k);
        dist[0]=0;
        for(int s=0;s<k;++s) {
            int pick=-1;
            for(int i=0;i<k;++i) if(!used[i] && (pick<0 || dist[i]<dist[pick])) pick=i;
            used[pick]=true;
            if(pre[pick]>=0) out.cost+=dist[pick],out.edges.emplace_back(t,g[pre[pick]],g[pick]);
            for(int j=0;j<k;++j) if(!used[j]) {
                int d=edge(pts[g[pick]],pts[g[j]]);
                if(d<dist[j]) dist[j]=d,pre[j]=pick;
            }
        }
        return out;
    }
    Plan moving(const std::vector<int>& g,double wait_cost) const {
        std::vector<Point> points(k),velocity(k);
        std::vector<std::vector<int>> connected(k);
        std::vector<int> active(k);
        std::iota(active.begin(),active.end(),0);
        for(int i=0;i<k;++i) points[i]=p[g[i]],velocity[i]=v[g[i]],connected[i]={i};
        Plan out;
        int now=0;
        while(active.size()>1) {
            double value=std::numeric_limits<double>::infinity();
            int a=-1,b=-1,i=-1,j=-1,t=0,cost=0;
            // Recheck at increasing horizons: distant opportunities include more deferral.
            // After committing, all later costs are computed from the new component velocities.
            for(unsigned u=0;u<active.size();++u) for(unsigned w=u+1;w<active.size();++w) {
                const int A=active[u],B=active[w];
                const Point dv=velocity[A]-velocity[B];
                for(int I:connected[A]) for(int J:connected[B]) {
                    const Point dx=points[I]-points[J];
                    for(int horizon:{70,230,T}) {
                        auto z=periodic_closest_approach(dx.x,dx.y,dv.x,dv.y,L,L,0,std::min(T-1-now,horizon));
                        double d=std::sqrt(z.squared_distance),r=d+wait_cost*z.time;
                        if(r<value) value=r,a=A,b=B,i=I,j=J,t=z.time,cost=std::lround(d);
                    }
                }
            }
            out.edges.emplace_back(now+t,g[i],g[j]);out.cost+=cost;
            for(int r:active) for(int u:connected[r]) points[u]=points[u]+velocity[r]*t;
            now+=t;
            const double sa=connected[a].size(),sb=connected[b].size();
            velocity[a]=(velocity[a]*sa+velocity[b]*sb)*(1/(sa+sb));
            connected[a].insert(connected[a].end(),connected[b].begin(),connected[b].end());
            connected[b].clear();
            active.erase(std::find(active.begin(),active.end(),b));
        }
        return out;
    }
    Plan plan_group(const std::vector<int>& g,const std::vector<Point>& pts,int t) const {
        Plan pick=mst(g,pts,t);
#ifndef AHC057_STATIC
        for(double delay : {0.,6.,20.}) {
            Plan trial=moving(g,delay);
            if(trial.cost<pick.cost) pick=std::move(trial);
        }
#endif
        return pick;
    }
    // Two variants use the same sample/attempt budget and exact evaluator.
    void exchange(std::vector<std::vector<int>>& groups,std::vector<Plan>& plans,
                  const std::vector<Point>& at,int time,bool periodic,
                  std::chrono::steady_clock::time_point deadline) const {
        std::vector<std::vector<double>> d(n,std::vector<double>(n));
        for(int i=0;i<n;++i) for(int j=0;j<i;++j) {
            Point diff=p[i]-p[j],vel=v[i]-v[j];
            d[i][j]=d[j][i]=periodic ? std::sqrt(periodic_closest_approach(
                diff.x,diff.y,vel.x,vel.y,L,L,std::max(0,time-350),std::min(T-1,time+350)).squared_distance)
                : std::sqrt(norm2(at[i]-at[j]));
        }
        uint32_t state=1845116969;
        auto rng=[&]() {
            state^=state<<13;state^=state>>17;state^=state<<5;
            return state;
        };
        auto fit=[&](int u,const std::vector<int>& group,int skip) {
            std::array<double,3> best{1e20,1e20,1e20};
            for(int j:group) if(j!=skip) {
                double value=d[u][j];
                for(double& prior:best) if(value<prior) std::swap(value,prior);
            }
            return best[0]+best[1]+best[2];
        };
        for(int iteration=0;iteration<32 && std::chrono::steady_clock::now()<deadline;++iteration) {
            int out_a=0,out_b=0,out_x=0,out_y=0;
            double value=-1e30;
            for(int draw=0;draw<72;++draw) {
                int a=rng()%m,b=(a+1+rng()%(m-1))%m,x=rng()%k,y=rng()%k;
                int u=groups[a][x],v=groups[b][y];
                double gain=fit(u,groups[a],u)+fit(v,groups[b],v)
                           -fit(u,groups[b],v)-fit(v,groups[a],u);
                if(gain>value) value=gain,out_a=a,out_b=b,out_x=x,out_y=y;
            }
            auto& a=groups[out_a];auto& b=groups[out_b];
            std::swap(a[out_x],b[out_y]);
            Plan aa=plan_group(a,at,time),bb=plan_group(b,at,time);
            if(aa.cost+bb.cost < plans[out_a].cost+plans[out_b].cost) {
                plans[out_a]=std::move(aa);plans[out_b]=std::move(bb);
            } else std::swap(a[out_x],b[out_y]);
        }
    }

};

using Clock057=std::chrono::steady_clock;
#ifndef AHC057_ARM
#define AHC057_ARM 3  // 0: old extra exchanges; 1: fixed retiming; 2: integrated; 3: time restarts; 4: rotations
#endif
#ifndef AHC057_MILLIS
#define AHC057_MILLIS 1620
#endif
#ifndef AHC057_TRACE
#define AHC057_TRACE 0
#endif
#ifndef AHC057_BLOCKS
#define AHC057_BLOCKS 1
#endif
struct Counters {
    long long scans=0,coords=0,blocks=0,delta_checks=0,endpoint_swaps=0;
    long long shifts=0,block_shifts=0,improved_group=0,tries=0,takes=0;
    long long perturb=0,rotations=0,perturb_wins=0,rotation_wins=0;
};
struct MergeTime {
    struct Node{
        int t=0,left=-1,right=-1,up=-1,a=-1,b=-1,count=1;
        uint32_t bits=0;
        Point velocity{},sum{};
    };
    struct Delta{int j;Point x;};
    const Problem& p;
    std::vector<int> group;
    std::vector<Node> nodes;
    std::vector<std::vector<Point>> at;
    std::vector<std::vector<Delta>> influence;
    std::vector<Point> difference;
    std::vector<int> bond;
    int cost=0;
    explicit MergeTime(const Problem& q,const std::vector<int>& g,const Plan& plan,int seed)
        :p(q),group(g) {
        const int K=g.size();assert(K==p.k&&K<=32&&K>1);
        std::vector<std::tuple<int,int,int>> order=plan.edges;
        std::sort(order.begin(),order.end());
        if(seed>0) {
            std::mt19937 gen(seed);
            for(int a=0;a<int(order.size());){
                int b=a+1;
                while(b<int(order.size())&&std::get<0>(order[b])==std::get<0>(order[a]))++b;
                std::shuffle(order.begin()+a,order.begin()+b,gen);a=b;
            }
        }
        nodes.reserve(2*K);
        std::vector<int> local(p.n,-1),rep(K),parent(K);
        for(int i=0;i<K;++i){
            local[g[i]]=i;rep[i]=i;parent[i]=i;
            Node o;o.bits=uint32_t(1)<<i;o.velocity=o.sum=p.v[g[i]];nodes.push_back(o);
        }
        auto root=[&](int u){
            while(parent[u]!=u){parent[u]=parent[parent[u]];u=parent[u];}return u;
        };
        for(auto [time,xx,yy]:order){
            const int a=local[xx],b=local[yy];assert(a>=0&&b>=0);
            const int u=root(a),w=root(b);assert(u!=w);
            const int l=rep[u],r=rep[w],j=nodes.size();
            Node o;
            o.t=time;o.left=l;o.right=r;o.a=a;o.b=b;
            o.bits=nodes[l].bits|nodes[r].bits;
            o.count=nodes[l].count+nodes[r].count;
            o.sum=nodes[l].sum+nodes[r].sum;o.velocity=o.sum*(1.0/o.count);
            nodes[l].up=nodes[r].up=j;
            nodes.push_back(o);parent[w]=u;rep[u]=j;
        }
        assert(int(nodes.size())==2*K-1&&nodes.back().count==K);
        at.assign(nodes.size(),std::vector<Point>(K));
        difference.resize(nodes.size());bond.resize(nodes.size());influence.resize(nodes.size());
        refresh(false);
    }
    static bool member(int i,uint32_t bits){return (bits>>i)&1;}
    template<class F> static void all(uint32_t s,F&& f){
        while(s){int v=std::countr_zero(s);s&=s-1;f(v);}
    }
    int rounded(const Point& u) const {
        const double ing=1.0/p.L;
        const double x=u.x-std::nearbyint(u.x*ing)*p.L, y=u.y-std::nearbyint(u.y*ing)*p.L;
        return std::lround(std::sqrt(x*x+y*y));
    }
    int refresh(bool pick_ends){
        int changed=0;cost=0;
        const int K=group.size();
        for(int i=0;i<K;++i)at[i][i]=p.p[group[i]];
        for(int j=K;j<int(nodes.size());++j){
            auto& o=nodes[j];const auto& l=nodes[o.left];const auto& r=nodes[o.right];
            assert(l.t<=o.t&&r.t<=o.t);
            for(int a:{o.left,o.right}){
                const Point shift=nodes[a].velocity*(o.t-nodes[a].t);
                all(nodes[a].bits,[&](int v){at[j][v]=at[a][v]+shift;});
            }
            Point d=at[j][o.a]-at[j][o.b];
            int best=rounded(d);
            if(pick_ends) {
                int a=o.a,b=o.b;
                all(l.bits,[&](int i){
                    all(r.bits,[&](int k){
                        Point diff=at[j][i]-at[j][k];
                        int now=rounded(diff);
                        if(now<best){a=i;b=k;d=diff;best=now;}
                    });
                });
                changed+=(a!=o.a||b!=o.b);o.a=a;o.b=b;
            }
            difference[j]=d;bond[j]=best;cost+=best;
        }
        for(int u=K;u<int(nodes.size());++u){
            const auto& o=nodes[u];
            auto& list=influence[u];list.clear();
            const Point dl=nodes[o.left].velocity-o.velocity,dr=nodes[o.right].velocity-o.velocity;
            list.push_back({u,nodes[o.left].velocity-nodes[o.right].velocity});
            for(int v=o.up;v>=0;v=nodes[v].up){
                int sign=0,at=-1;
                if(member(nodes[v].a,o.bits))sign=1,at=nodes[v].a;
                else if(member(nodes[v].b,o.bits))sign=-1,at=nodes[v].b;
                if(sign)list.push_back({v,(member(at,nodes[o.left].bits)?dl:dr)*sign});
            }
        }
        return changed;
    }
    bool shift_times(const std::vector<int>& ids,Counters& stat,Clock057::time_point stop){
        uint64_t selected=0;
        for(int j:ids)selected|=uint64_t(1)<<j;
        const int time=nodes[ids.front()].t,K=group.size();
        int lo=0,hi=p.T-1;
        for(int j:ids){
            const auto& o=nodes[j];assert(o.t==time);
            if(!(selected>>o.left&1))lo=std::max(lo,nodes[o.left].t);
            if(!(selected>>o.right&1))lo=std::max(lo,nodes[o.right].t);
            if(o.up>=0&&!(selected>>o.up&1))hi=std::min(hi,nodes[o.up].t);
        }
        assert(lo<=time&&time<=hi);
        if(lo==hi||Clock057::now()>=stop)return false;
        Point slopes[64]{};
        for(int j:ids)for(auto d:influence[j])slopes[d.j]=slopes[d.j]+d.x;
        int r=0;Delta live[64];
        for(int j=K;j<int(nodes.size());++j)
            if(std::abs(slopes[j].x)>1e-12||std::abs(slopes[j].y)>1e-12)live[r++]={j,slopes[j]};
        if(!r)return false;
        int before=0;
        for(int i=0;i<r;++i)before+=bond[live[i].j];
        int best=before,best_dt=0;
        // Each unrounded difference is affine; the integer per-edge rounding
        // can make the sum nonconvex, so evaluate every legal integer time.
        // Early partial sums are valid lower bounds (all edge costs >= 0).
        const int first=lo-time,last=hi-time;
        for(int dt=first;dt<=last;++dt)if(dt) {
            if((dt&63)==0&&Clock057::now()>=stop)break;
            ++stat.scans;
            int trial=0;
            for(int i=0;i<r;++i){
                auto [j,v]=live[i];
                trial+=rounded(difference[j]+v*dt);
                ++stat.delta_checks;
                if(trial>=best)break;
            }
            if(trial<best){best=trial;best_dt=dt;}
        }
        if(ids.size()==1)++stat.coords;else ++stat.blocks;
        if(!best_dt)return false;
        ++stat.shifts;stat.block_shifts+=ids.size()>1;
        cost+=best-before;
        for(int j:ids)nodes[j].t+=best_dt;
        for(int i=0;i<r;++i){
            auto [j,v]=live[i];difference[j]=difference[j]+v*best_dt;
            bond[j]=rounded(difference[j]);
        }
        return true;
    }
    std::vector<std::vector<int>> same_time_blocks() const {
        const int K=group.size();
        std::vector<std::vector<int>> ans;
        std::vector<int> id(nodes.size(),-1);
        for(int j=int(nodes.size())-1;j>=K;--j){
            const auto& o=nodes[j];
            if(o.up>=0&&nodes[o.up].t==o.t)id[j]=id[o.up];
            else {id[j]=ans.size();ans.emplace_back();}
            ans[id[j]].push_back(j);
        }
        return ans;
    }
    Plan emit() const {
        Plan ans;
        ans.cost=cost;
        for(int j=group.size();j<int(nodes.size());++j){
            const auto& o=nodes[j];ans.edges.emplace_back(o.t,group[o.a],group[o.b]);
        }
        return ans;
    }
    Plan optimize(int sweeps,Counters& stat,Clock057::time_point stop){
        Plan best=emit();
        const int K=group.size();
        for(int rep=0;rep<sweeps&&Clock057::now()<stop;++rep){
            bool moved=false;
            auto improve=[&](const std::vector<int>& ids){
                moved|=shift_times(ids,stat,stop);
            };
            if(AHC057_BLOCKS)for(const auto& b:same_time_blocks())
                if(b.size()>1&&Clock057::now()<stop)improve(b);
            std::vector<int> id(1);
            for(int i=0;i<K-1&&Clock057::now()<stop;++i){
                id[0]=(rep%2==0 ? 2*K-2-i : K+i);improve(id);
            }
            const int changed=refresh(true);
            stat.endpoint_swaps+=changed;
            if(cost<best.cost)best=emit();
            if(!moved&&!changed)break;
        }
        return best;
    }
};

// The affine model is exact in real arithmetic, but the official judge rounds
// a *stepped double* position. Even an error much smaller than one unit can
// matter at a half-integer. Certify every kept molecule with the same stepping
// and sorted event order before accepting it.
static int stepped_cost057(const Problem& p,const std::vector<int>& g,const Plan& plan) {
    int k=g.size();std::vector<int> id(p.n,-1);
    std::vector<std::tuple<int,int,int>> order=plan.edges;std::sort(order.begin(),order.end());
    std::vector<Point> x(k),v(k);
    std::vector<int> part(k),count(k,1);
    for(int i=0;i<k;++i){id[g[i]]=i;part[i]=i;x[i]=p.p[g[i]];v[i]=p.v[g[i]];}
    const double L=p.L,H=L*.5;
    auto norm=[&](double x){auto r=std::fmod(x,L);return r<0?r+L:r;};
    auto advance=[&](double x,double v) {
        double r=x+v;
        return r<0?r+L:r>=L?r-L:r;
    };
    int cost=0,at=0;
    for(int t=0;at<int(order.size());++t){
        assert(t<p.T);
        while(at<int(order.size())&&std::get<0>(order[at])==t){
            auto [_,a,b]=order[at++];const int u=id[a],w=id[b];
            assert(u>=0&&w>=0);
            const int A=part[u],B=part[w],sa=count[A],sb=count[B];
            assert(A!=B&&sa>0&&sb>0);
            const Point d=x[u]-x[w];
            double dx=norm(d.x+H)-H,dy=norm(d.y+H)-H;
            cost+=std::lround(std::sqrt(dx*dx+dy*dy));
            const Point vnew{(v[u].x*sa+v[w].x*sb)/(sa+sb),(v[u].y*sa+v[w].y*sb)/(sa+sb)};
            for(int i=0;i<k;++i)if(part[i]==A||part[i]==B){part[i]=A;v[i]=vnew;}
            count[A]=sa+sb;count[B]=0;
        }
        if(at<int(order.size()))for(int j=0;j<k;++j){
            x[j]={advance(x[j].x,v[j].x),advance(x[j].y,v[j].y)};
        }
    }
    return cost;
}
static Plan retime057(const Problem& p,const std::vector<int>& g,const Plan& from,
                    int seed,int sweeps,Counters& stats,Clock057::time_point stop){
    if(Clock057::now()>=stop)return from;
    MergeTime q(p,g,from,seed);
    Plan cand=q.optimize(sweeps,stats,stop);
    cand.cost=stepped_cost057(p,g,cand);
    if(cand.cost<from.cost){++stats.improved_group;return cand;}
    return from;
}
static bool perturb057(MergeTime& z,std::mt19937& rnd){
    const int K=z.group.size();
    for(int tries=0;tries<20;++tries){
        const int j=K+rnd()%(K-1);
        const auto& o=z.nodes[j];
        const int lo=std::max(z.nodes[o.left].t,z.nodes[o.right].t);
        const int hi=o.up<0?z.p.T-1:z.nodes[o.up].t;
        const int L=std::max(lo,o.t-220),R=std::min(hi,o.t+220);
        if(L>=R)continue;
        const int t=L+rnd()%(R-L+1);
        if(t==o.t)continue;
        z.nodes[j].t=t;
        z.refresh(true);
        return true;
    }
    return false;
}
static Plan rotated057(const MergeTime& old,std::mt19937& rnd) {
    const int K=old.group.size();
    auto& ns=old.nodes;
    const int hi=2*K-2;
    const auto choose=[&](){
        int best=-1,value=-1;
        for(int i=0;i<3;++i){
            const int j=K+rnd()%(K-1);
            int d=int(old.bond[j]);
            if(std::max(ns[j].left,ns[j].right)>=K&&d>value)best=j,value=d;
        }
        return best;
    };
    int parent=choose();
    if(parent<0)parent=hi;
    auto& top=ns[parent];
    int low=top.left,other=top.right;
    if(low<K||(other>=K&&(rnd()&1)))std::swap(low,other);
    assert(low>=K);
    int a=ns[low].left,b=ns[low].right;
    if(rnd()&1)std::swap(a,b);
    const int ta=std::max({ns[a].t,ns[other].t,ns[low].t});
    assert(ta<=top.t);
    auto rep=[&](int i){return old.group[std::countr_zero(ns[i].bits)];};
    Plan ans;
    for(int j=K;j<=hi;++j) {
        if(j==low)ans.edges.emplace_back(ta,rep(a),rep(other));
        else if(j==parent)ans.edges.emplace_back(top.t,rep(a),rep(b));
        else ans.edges.emplace_back(ns[j].t,old.group[ns[j].a],old.group[ns[j].b]);
    }
    return ans;
}
static void continue_retime057(const Problem& p,const std::vector<std::vector<int>>& groups,
                               std::vector<Plan>& plans,Counters& stats,
                               Clock057::time_point cutoff,bool rotations) {
    std::mt19937 rnd(248950177);
    int iteration=0;
    while(Clock057::now()<cutoff){
        int i=iteration++%p.m;
        auto& plan=plans[i];auto& g=groups[i];
        MergeTime z(p,g,plan,0);
        Plan next;
        const bool rotate=rotations&&iteration%4!=0;
        if(rotate){
            auto changed=rotated057(z,rnd);
            MergeTime fresh(p,g,changed,0);
            fresh.refresh(true);
            ++stats.rotations;
            next=fresh.optimize(2,stats,cutoff);
        } else {
            if(!perturb057(z,rnd))continue;
            ++stats.perturb;
            next=z.optimize(2,stats,cutoff);
        }
        next.cost=stepped_cost057(p,g,next);
        if(next.cost<plan.cost){
            stats.rotation_wins+=rotate;stats.perturb_wins+=!rotate;
            plan=std::move(next);
        }
    }
}
struct Resume057 {
    const Problem& p;
    std::vector<std::vector<double>> d;
    uint32_t state=1845116969;
    unsigned rng(){
        state^=state<<13;state^=state>>17;state^=state<<5;return state;
    }
    Resume057(const Problem& p,const std::vector<Point>& at):p(p),d(p.n,std::vector<double>(p.n)){
        for(int i=0;i<p.n;++i)for(int j=0;j<i;++j)d[i][j]=d[j][i]=std::sqrt(p.norm2(at[i]-at[j]));
        // Same random stream after the 32 warm selections.
        for(int i=0;i<32*72*4;++i)rng();
    }
    double fit(int u,const std::vector<int>& group,int skip) const {
        double a=1e20,b=1e20,c=1e20;
        for(int j:group)if(j!=skip){
            const double z=d[u][j];
            if(z<a)c=b,b=a,a=z;
            else if(z<b)c=b,b=z;
            else if(z<c)c=z;
        }
        return a+b+c;
    }
    void swap_groups(std::vector<std::vector<int>>& groups,std::vector<Plan>& plans,
        const std::vector<Point>& pts,int time,Counters& stat,Clock057::time_point cutoff,bool coupled) {
        while(Clock057::now()<cutoff){
            int A=0,B=0,X=0,Y=0;double score=-1e30;
            for(int draw=0;draw<72;++draw){
                int a=rng()%p.m,b=(a+1+rng()%(p.m-1))%p.m,x=rng()%p.k,y=rng()%p.k;
                int u=groups[a][x],v=groups[b][y];
                const double g=fit(u,groups[a],u)+fit(v,groups[b],v)-fit(u,groups[b],v)-fit(v,groups[a],u);
                if(g>score)score=g,A=a,B=b,X=x,Y=y;
            }
            ++stat.tries;
            auto& a=groups[A];auto& b=groups[B];std::swap(a[X],b[Y]);
            auto aa=p.plan_group(a,pts,time);
            auto bb=p.plan_group(b,pts,time);
            aa.cost=stepped_cost057(p,a,aa);
            bb.cost=stepped_cost057(p,b,bb);
            if(coupled){
                aa=retime057(p,a,aa,0,1,stat,cutoff);
                bb=retime057(p,b,bb,0,1,stat,cutoff);
            }
            if(aa.cost+bb.cost<plans[A].cost+plans[B].cost){
                ++stat.takes;plans[A]=std::move(aa);plans[B]=std::move(bb);
            } else std::swap(a[X],b[Y]);
        }
    }
};
int run057(Clock057::time_point begin) {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem q;
    if(!(std::cin>>q.n>>q.T>>q.m>>q.k>>q.L))return 0;
    q.p.resize(q.n);q.v.resize(q.n);
    for(int i=0;i<q.n;++i)std::cin>>q.p[i].x>>q.p[i].y>>q.v[i].x>>q.v[i].y;
    const auto cutoff=begin+std::chrono::milliseconds(AHC057_MILLIS);
    std::vector<std::vector<int>> groups;
    std::vector<Plan> plans;
    int best=std::numeric_limits<int>::max(),time=0;
    std::vector<Point> points;
    for(int s=0;s<=10;++s){
        const int t=s*(q.T-1)/10;
        std::vector<Point> at(q.n);
        for(int i=0;i<q.n;++i)at[i]=q.p[i]+q.v[i]*t;
        auto gs=q.partition(at,(79*s)%q.n);
        std::vector<Plan> ps;int sum=0;
        for(auto& g:gs){ps.push_back(q.mst(g,at,t));sum+=ps.back().cost;}
        if(sum<best)best=sum,time=t,points=std::move(at),groups=std::move(gs),plans=std::move(ps);
    }
    for(int i=0;i<q.m;++i)plans[i]=q.plan_group(groups[i],points,time);
    q.exchange(groups,plans,points,time,false,cutoff);
    for(int i=0;i<q.m;++i)plans[i].cost=stepped_cost057(q,groups[i],plans[i]);
    auto total=[&](){int sum=0;for(const auto& p:plans)sum+=p.cost;return sum;};
    const int warm=total();
    Counters stats;
    if(AHC057_ARM>0) {
        const auto frozen=plans;
        // Start with the exact same old solution. Change times and endpoints,
        // without changing any group, for the first structural slice.
        const int restarts=(AHC057_ARM==2?3:16);
        const auto solo=(AHC057_ARM!=2?cutoff:std::min(cutoff,Clock057::now()+std::chrono::milliseconds(280)));
        for(int pass=0;pass<restarts&&Clock057::now()<solo;++pass){
            for(int i=0;i<q.m&&Clock057::now()<solo;++i) {
                const int h=pass==0?0:57138091+2819*pass+8033*i;
                const auto& take=pass<=1?frozen[i]:plans[i];
                auto cand=retime057(q,groups[i],take,h,2,stats,solo);
                if(cand.cost<plans[i].cost)plans[i]=std::move(cand);
            }
        }
    }
    const int fixed=total();
    if(AHC057_ARM>=3)continue_retime057(q,groups,plans,stats,cutoff,AHC057_ARM==4);
    if((AHC057_ARM==0||AHC057_ARM==2)&&Clock057::now()<cutoff){
        Resume057 resume(q,points);
        resume.swap_groups(groups,plans,points,time,stats,cutoff,AHC057_ARM==2);
    }
    Plan out;
    for(auto& s:plans)out.add(s);
    std::sort(out.edges.begin(),out.edges.end());
    assert(int(out.edges.size())==q.n-q.m);
    for(auto [t,a,b]:out.edges)std::cout<<t<<' '<<a<<' '<<b<<'\n';
    std::cerr<<"Cost = "<<out.cost<<'\n';
    if(AHC057_TRACE)std::cerr<<"Info "<<warm<<' '<<fixed<<' '<<time<<' '
        <<stats.scans<<' '<<stats.delta_checks<<' '<<stats.coords<<' '<<stats.blocks<<' '
        <<stats.shifts<<' '<<stats.block_shifts<<' '<<stats.endpoint_swaps<<' '<<stats.improved_group<<' '
        <<stats.tries<<' '<<stats.takes<<' '<<stats.perturb<<' '<<stats.rotations<<' '
        <<stats.perturb_wins<<' '<<stats.rotation_wins<<'\n' ;
    return 0;
}

int main(){return run057(Clock057::now());}
