#ifndef GROUP_ENABLE
#define GROUP_ENABLE 1
#endif
#ifndef GROUP_PRIOR
#define GROUP_PRIOR 100
#endif
#ifndef GROUP_MS
#define GROUP_MS 480
#endif
#ifndef LATENT_ENABLE
#define LATENT_ENABLE 1
#endif
#ifndef LATENT_REG
#define LATENT_REG 10
#endif
#ifndef LATENT_PRIOR
#define LATENT_PRIOR 1
#endif
#ifndef LATENT_PARTICLES
#define LATENT_PARTICLES 6
#endif
#ifndef LATENT_STEPS
#define LATENT_STEPS 130
#endif
#ifndef LATENT_BLEND
#define LATENT_BLEND 70
#endif
#ifndef LATENT_FULL
#define LATENT_FULL 1
#endif
// AHC045 replayable, oracle-certified tree exchange; derived from own MIT baseline.
// https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/problems/ahc045/main.cpp
#pragma GCC optimize("O3")
#ifndef AHC045_ARM
#define AHC045_ARM 2
#endif
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <set>
#include <tuple>
#include <utility>
#include <vector>
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/hilbert-order.hpp
#include <cassert>
#include <cstdint>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/hilbert-order.hpp

// 2次元の点を、近い点どうしが近い番号になりやすいHilbert順へ変換する。
// x, y は 0 <= x,y < 2^bits、bits は1以上31以下。
// 戻り値の大小で点をsortすれば、空間的にまとまった1次元順序を作れる。
//
// 使い方:
// sort(points.begin(), points.end(), [](auto a, auto b) {
//   return hilbert_order_2d(a.x, a.y, 10) <
//          hilbert_order_2d(b.x, b.y, 10);
// });
inline std::uint64_t hilbert_order_2d(std::uint32_t x, std::uint32_t y,
                                      int bits) {
  assert(1 <= bits && bits <= 31);
  const std::uint32_t size = std::uint32_t{1} << bits;
  assert(x < size && y < size);

  const std::uint32_t mask = size - 1;
  std::uint64_t order = 0;
  for (std::uint32_t side = size >> 1; side > 0; side >>= 1) {
    const std::uint32_t right = (x & side) != 0;
    const std::uint32_t top = (y & side) != 0;
    order += std::uint64_t{side} * side * ((3 * right) ^ top);

    if (top == 0) {
      if (right == 1) {
        x = mask - x;
        y = mask - y;
      }
      const std::uint32_t temporary = x;
      x = y;
      y = temporary;
    }
  }
  return order;
}
#if !defined(AHC045_DISCOUNT_ONLY) && !defined(AHC045_ORDINAL)
#define AHC045_ORDINAL
#endif
#ifdef AHC045_ORDINAL
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/bounded-order-projection.hpp
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

// Cyclic pair projections for a bounded ordinal fit. Each pair (a,b)
// requests value[a] >= value[b]. This is a bounded-work approximation,
// not a certificate of global feasibility or a least-squares optimum.
template<class Real>
void project_bounded_order(std::vector<Real>& value,const std::vector<Real>& lower,
                           const std::vector<Real>& upper,
                           const std::vector<std::pair<int,int>>& constraints,
                           int sweeps) {
    static_assert(std::is_floating_point_v<Real>);
    assert(value.size()==lower.size() && value.size()==upper.size() && sweeps>=0);
    for(int pass=0;pass<sweeps;++pass) for(auto [a,b]:constraints) {
        assert(0<=a && a<int(value.size()) && 0<=b && b<int(value.size()));
        if(value[a]>=value[b]) continue;
        const Real lo=std::max(lower[a],lower[b]);
        const Real hi=std::min(upper[a],upper[b]);
        if(lo<=hi) value[a]=value[b]=std::clamp((value[a]+value[b])*Real(.5),lo,hi);
    }
}
#endif


#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

// Constraints are directed: (e,f) means f is earlier than e in the exact
// canonical complete-graph Kruskal ordering. Each nonempty range must come
// from at least one whole earlier-edge path connecting e's endpoints.
namespace certified_mst {
using Edge = std::pair<int,int>;
using Clock = std::chrono::steady_clock;

inline int edge_id(int a,int b,int n) {
    if(a>b) std::swap(a,b);
    return a*n+b;
}

struct Stats {
    int first_bad=0, swaps=0, inserted_bad=0, remaining=0, exhausted=0, dead=0;
    std::uint64_t checked=0;
};

struct WitnessIndex {
    const std::vector<Edge>& ordered;
    std::vector<int> begin,end;
    inline bool rejected(int x) const {return begin[x]>=0;}
    WitnessIndex(int n,const std::vector<Edge>& sorted)
       :ordered(sorted),begin(n*n,-1),end(n*n,-1) {
        assert(std::is_sorted(sorted.begin(),sorted.end()));
        for(int i=0;i<int(sorted.size());++i) {
            int x=sorted[i].first;
            if(begin[x]<0) begin[x]=i;
            end[x]=i+1;
        }
    }
};

inline Stats repair(int n,const std::vector<int>& members,std::vector<Edge>& edges,
                    const std::vector<float>& cost,const WitnessIndex& witness,
                    Clock::time_point deadline,std::vector<std::pair<int,int>>* history=nullptr) {
    Stats result;
    const int count=members.size();
    if(count<=2) return result;
    assert(int(edges.size())==count-1);
    std::vector<int> index(n,-1),current(edges.size()),bad;
    for(int i=0;i<count;++i) index[members[i]]=i;
    for(int i=0;i<count-1;++i) {
        int e=edge_id(edges[i].first,edges[i].second,n);
        current[i]=e;
        if(witness.rejected(e)) bad.push_back(i);
    }
    result.first_bad=bad.size();
    if(bad.empty()) return result;

    std::vector<int> head(count),to(2*(count-1)),next(to.size()),parent(count),
                     from(count),until(count),cursor(count),stack;
    stack.reserve(count);
    // Even ties strictly decrease the canonical Kruskal-rank sum. A deadline
    // and proposal cap are production safeguards, not correctness assumptions.
    constexpr int swap_limit=8192;
    while(!bad.empty() && result.swaps<swap_limit) {
        if(Clock::now()>=deadline) {++result.exhausted;break;}
        std::fill(head.begin(),head.end(),-1);
        for(int i=0;i<count-1;++i) {
            int a=index[current[i]/n],b=index[current[i]%n];
            assert(a>=0 && b>=0);
            to[2*i]=b;next[2*i]=head[a];head[a]=2*i;
            to[2*i+1]=a;next[2*i+1]=head[b];head[b]=2*i+1;
        }
        parent[0]=-1;from[0]=0;cursor=head;
        int tick=1;
        stack.push_back(0);
        while(!stack.empty()) {
            int v=stack.back(),i=cursor[v];
            if(i<0) {until[v]=tick;stack.pop_back();continue;}
            cursor[v]=next[i];
            int u=to[i];
            if(u==parent[v]) continue;
            parent[u]=v;
            from[u]=tick++;
            stack.push_back(u);
        }
        assert(tick==count);
        std::tuple<int,float,int,int> key={2,0,0,0};
        int slot=-1,repl=-1;
        for(int j=0;j<int(bad.size());++j) {
            int i=bad[j],e=current[i];
            int a=index[e/n],b=index[e%n],child=(parent[a]==b?a:b);
            auto side=[&](int v) {return from[child]<=from[v] && from[v]<until[child];};
            for(int k=witness.begin[e];k<witness.end[e];++k) {
                int f=witness.ordered[k].second;
                ++result.checked;
                int x=index[f/n],y=index[f%n];
                if(x<0 || y<0 || side(x)==side(y)) continue;
                const auto merit=std::tuple(int(witness.rejected(f)),cost[f]-cost[e],f,e);
                if(merit<key) {key=merit;slot=j;repl=f;}
            }
        }
        if(slot<0) {++result.dead;break;}
        int i=bad[slot],e=current[i];
        if(history) history->emplace_back(e,repl);
        current[i]=repl;
        edges[i]={repl/n,repl%n};
        ++result.swaps;
        if(witness.rejected(repl)) ++result.inserted_bad;
        else {bad[slot]=bad.back();bad.pop_back();}
    }
    result.remaining=bad.size();
    return result;
}
}

struct Box {
    int lx,rx,ly,ry;
    int x() const {return (lx+rx)/2;}
    int y() const {return (ly+ry)/2;}
};

using Edges=std::vector<std::pair<int,int>>;
struct Model {
    int n,m,budget,limit,width,used=0,extra_projection=0;
    const certified_mst::Clock::time_point stop=
        certified_mst::Clock::now()+std::chrono::milliseconds(1710);
    bool room() const {return certified_mst::Clock::now()<stop;}
    std::vector<int> sizes;
    std::vector<Box> pos;
    std::vector<float> cost,lower,upper;
    std::vector<unsigned char> hit;
    std::vector<std::pair<int,int>> inequalities;
    int edge(int a,int b) const {if(a>b) std::swap(a,b);return a*n+b;}
    float length(int a,int b) const {return cost[edge(a,b)];}
    void measure() {
        cost.resize(n*n);lower.resize(n*n);upper.resize(n*n);hit.resize(n*n);
        for(int a=0;a<n;++a) for(int b=a+1;b<n;++b) {
            const auto& p=pos[a];const auto& q=pos[b];
            auto norm=[](int x,int y) {return std::sqrt(double(1LL*x*x+1LL*y*y));};
            int k=edge(a,b);
            lower[k]=float(std::floor(norm(std::max({0,p.lx-q.rx,q.lx-p.rx}),
                                     std::max({0,p.ly-q.ry,q.ly-p.ry}))));
            upper[k]=float(std::floor(norm(std::max(p.rx-q.lx,q.rx-p.lx),
                                     std::max(p.ry-q.ly,q.ry-p.ly))));
            cost[k]=std::max(lower[k],std::min(upper[k],float(norm(p.x()-q.x(),p.y()-q.y()))));
        }
    }
    std::pair<double,Edges> mst(const std::vector<int>& group,bool export_edges) const {
        const int count=group.size();
        std::vector<float> key(count,std::numeric_limits<float>::infinity());
        std::vector<int> parent(count,-1);
        std::vector<bool> used(count,false);
        Edges result;
        if(export_edges) result.reserve(count-1);
        key[0]=0;
        double sum=0;
        for(int j=0;j<count;++j) {
            int at=-1;
            for(int i=0;i<count;++i) if(!used[i] && (at<0 || key[i]<key[at])) at=i;
            used[at]=true;sum+=key[at];
            if(j && export_edges) result.emplace_back(group[parent[at]],group[at]);
            for(int i=0;i<count;++i) if(!used[i]) {
                float z=length(group[at],group[i]);
                if(z<key[i]) key[i]=z,parent[i]=at;
            }
        }
        return {sum,std::move(result)};
    }
    std::vector<std::vector<int>> groups() const {
        std::vector<std::vector<int>> best;
        double value=std::numeric_limits<double>::infinity();
        for(int mode=0;mode<16;++mode) {
            std::vector<std::pair<std::uint64_t,int>> sorted;
            for(int j=0;j<n;++j) {
                int a=pos[j].x(),b=pos[j].y();
                if(mode&1) std::swap(a,b);
                if(mode&2) a=10000-a;
                if(mode&4) b=10000-b;
                sorted.emplace_back(hilbert_order_2d(a,b,14),j);
            }
            std::sort(sorted.begin(),sorted.end());
            std::vector<int> group_order(m);
            std::iota(group_order.begin(),group_order.end(),0);
            if(mode&8) std::stable_sort(group_order.begin(),group_order.end(),[&](int a,int b) {
                return sizes[a]>sizes[b];
            });
            std::vector<std::vector<int>> own(m);
            double total=0;
            int k=0;
            for(int g:group_order) {
                auto& row=own[g];
                for(int j=0;j<sizes[g];++j) row.push_back(sorted[k++].second);
                total+=mst(row,false).first;
            }
            if(total<value) value=total,best=std::move(own);
        }
        return best;
    }
    Edges query(const std::vector<int>& part,bool train) {
        ++used;
        std::cout<<"? "<<part.size();
        for(int x:part) std::cout<<' '<<x;
        std::cout<<'\n'<<std::flush;
        const int l=part.size();
        Edges answer;
        for(int j=1,a,b;j<l;++j) {
            if(!(std::cin>>a>>b) || a<0 || b<0) std::exit(1);
            answer.emplace_back(a,b);
            if(train) hit[edge(a,b)]=1;
        }
#ifdef AHC045_ORDINAL
        if(train) {
            std::vector<std::vector<std::pair<int,int>>> branching(l);
            for(auto [a,b]:answer) {
                int i=std::find(part.begin(),part.end(),a)-part.begin();
                int j=std::find(part.begin(),part.end(),b)-part.begin();
                int k=edge(a,b);
                branching[i].emplace_back(j,k);branching[j].emplace_back(i,k);
            }
            for(int from=0;from<l;++from) {
                std::vector<int> path;
                auto visit=[&](auto&& self,int v,int p) -> void {
                    if(v>from && path.size()>1)
                        for(int e:path) inequalities.emplace_back(edge(part[from],part[v]),e);
                    for(auto [u,e]:branching[v]) if(u!=p) {
                        path.push_back(e);self(self,u,v);path.pop_back();
                    }
                };
                visit(visit,from,-1);
            }
        }
#else
        (void)train;
#endif
        return answer;
    }
    void calibrate() {
        for(int i=0;i<n*n;++i) if(hit[i]) cost[i]=std::max(lower[i],.87f*cost[i]);
#ifdef AHC045_ORDINAL
        std::sort(inequalities.begin(),inequalities.end());
        inequalities.erase(std::unique(inequalities.begin(),inequalities.end()),inequalities.end());
        project_bounded_order(cost,lower,upper,inequalities,12);
#if AHC045_ARM == 1 || defined(LONG_PROJECTION)
        // Spending the same wall-time allowance on the old fit, same observations.
        // Stop on small residual, cap sweeps rather than intentionally waiting.
        for(int pass=0;pass<244 && room();++pass) {
            double max_violation=0;
            for(auto [a,b]:inequalities) max_violation=std::max(max_violation,double(cost[b])-cost[a]);
            if(max_violation<=.001) break;
            project_bounded_order(cost,lower,upper,inequalities,1);
            ++extra_projection;
        }
#endif
#endif
    }
    void fit(const std::vector<std::vector<int>>& group,std::vector<Edges>& known) {
        std::set<std::vector<int>> seen;
        std::vector<std::vector<int>> windows;
        for(int g=0;g<m;++g) {
            const auto& c=group[g];
            if(c.size()>=3 && int(c.size())<=limit && used<budget) known[g]=query(c,false);
            if(int(c.size())<=limit) continue;
            for(int v:c) {
                std::vector<int> near=c;
                std::partial_sort(near.begin(),near.begin()+limit,near.end(),[&](int a,int b) {
                    return std::pair(length(v,a),a)<std::pair(length(v,b),b);
                });
                near.resize(limit);
                std::sort(near.begin(),near.end());
                if(seen.insert(near).second) windows.push_back(std::move(near));
            }
        }
        std::vector<int> freq(n);
        while(used<budget && !windows.empty()) {
            int best=-1,idx=-1;
            for(int i=0;i<int(windows.size());++i) {
                int score=0;
                for(int v:windows[i]) score+=512/(1+freq[v]);
                if(score>best) best=score,idx=i;
            }
            for(int v:windows[idx]) ++freq[v];
            query(windows[idx],true);
            windows[idx]=std::move(windows.back());
            windows.pop_back();
        }
        calibrate();
    }
};

void latent(Model& model) {
    const auto began=certified_mst::Clock::now();
    const int n=model.n;
    if(model.inequalities.empty())return;
    using F=std::array<float,2>;
    struct End{uint16_t a,b;float w;};
    std::vector<int> table(n*n,-1);
    std::vector<End> ends;
    std::vector<std::pair<int,int>> compare;
    compare.reserve(model.inequalities.size());
    std::vector<int> deg(n);
    std::vector<F> low(n),high(n),center(n);
    const float scale=1.0f/std::max(1,model.width);
    for(int i=0;i<n;++i){
        const auto a=model.pos[i];low[i]={a.lx*scale,a.ly*scale};high[i]={a.rx*scale,a.ry*scale};
        for(int k=0;k<2;++k)center[i][k]=(low[i][k]+high[i][k])*0.5f;
    }
    auto intern=[&](int code) {
        if(table[code]>=0)return table[code];
        int a=code/n,b=code%n;assert(a<b);
        table[code]=ends.size();
        ends.push_back({uint16_t(a),uint16_t(b),0.0f});
        return table[code];
    };
    for(auto [a,b]:model.inequalities){
        const int u=intern(a),v=intern(b);
        ++deg[ends[u].a];++deg[ends[u].b];++deg[ends[v].a];++deg[ends[v].b];
        compare.emplace_back(u,v);
    }
    std::vector<float> dist(ends.size()),delta(ends.size()),expect(n*n);
    std::vector<F> x(n),anchor(n),vel(n),square(n),force(n);
    std::vector<float> precision(n);
    for(int i=0;i<n;++i)precision[i]=(LATENT_REG/100.0f)*std::sqrt(float(deg[i]));
    std::vector<F> slope(ends.size());
    std::vector<int> pairs;
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back(i*n+j);
    uint64_t state=0xa921a8a6931abf11ULL;
    auto random=[&](){
        state^=state<<13;state^=state>>7;state^=state<<17;
        return float((state>>40)&16777215)/16777216.0f;
    };
    int reps=0,steps=0;
    const int particles=LATENT_PARTICLES;
    auto reserve=std::chrono::milliseconds(120);
    for(int j=0;j<particles;++j){
        if(certified_mst::Clock::now()+reserve>=model.stop)break;
        for(int i=0;i<n;++i)for(int k=0;k<2;++k) {
            anchor[i][k]=LATENT_PRIOR ? low[i][k]+(high[i][k]-low[i][k])*random() : center[i][k];
            x[i][k]=anchor[i][k];
        }
        std::fill(vel.begin(),vel.end(),F{});std::fill(square.begin(),square.end(),F{});
        int frame=0;
        for(int it=0;it<LATENT_STEPS;++it){
            if(it%4==0&&certified_mst::Clock::now()+reserve>=model.stop)break;
            ++frame;
            for(int e=0;e<int(ends.size());++e){
                auto [a,b,_]=ends[e];
                float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                float d=std::sqrt(dx*dx+dy*dy+1e-10f);
                dist[e]=d;slope[e]={dx/d,dy/d};
            }
            std::fill(delta.begin(),delta.end(),0.0f);
            for(auto [large,small]:compare){
                float z=dist[small]-dist[large];
                if(z>0){delta[small]+=z;delta[large]-=z;}
            }
            std::fill(force.begin(),force.end(),F{});
            for(int e=0;e<int(ends.size());++e) {
                auto [a,b,_]=ends[e];
                for(int k=0;k<2;++k){
                    const float f=delta[e]*slope[e][k];
                    force[a][k]+=f;force[b][k]-=f;
                }
            }
            const float eta=0.021f*(1.0f-0.71f*it/LATENT_STEPS);
            for(int i=0;i<n;++i)for(int k=0;k<2;++k){
                float span=std::max(0.12f,high[i][k]-low[i][k]);
                float f=force[i][k]+precision[i]*(x[i][k]-anchor[i][k])/(span*span);
                vel[i][k]=0.84f*vel[i][k]+0.16f*f;
                square[i][k]=0.96f*square[i][k]+0.04f*f*f;
                x[i][k]=std::clamp(x[i][k]-eta*vel[i][k]/(0.00001f+std::sqrt(square[i][k])),low[i][k],high[i][k]);
            }
        }
        if(frame<12)break;
        if constexpr(LATENT_FULL){
            for(int key:pairs){
                int a=key/n,b=key%n;float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                expect[key]+=std::sqrt(dx*dx+dy*dy);
            }
        }
        steps+=frame;++reps;
    }
    if(!reps)return;
    const float ratio=LATENT_BLEND/100.0f;
    const float mul=model.width/float(reps);
    for(int key:pairs) {
        auto val=model.cost[key]*(1-ratio)+expect[key]*ratio*mul;
        model.cost[key]=std::clamp(val,model.lower[key],model.upper[key]);
    }
    project_bounded_order(model.cost,model.lower,model.upper,model.inequalities,6);
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"LATENT "<<reps<<' '<<steps<<' '<<ends.size()<<' '<<compare.size()<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(certified_mst::Clock::now()-began).count()<<'\n';
#endif
}

// Remove one vertex from a known MST, contract unchanged fragments, then add
// the incoming vertex with all spokes. Two exact graphic-matroid updates.
struct PriorRegroup {
    using C=certified_mst::Clock;
    struct E{
        float w;int a,b;
        bool operator<(const E& x)const{return std::tie(w,a,b)<std::tie(x.w,x.a,x.b);}
    };
    struct T{double total=0;std::vector<E> edges;};
    struct DSU {
        std::vector<int> p;
        explicit DSU(int n):p(n,-1){}
        int root(int a){while(p[a]>=0){if(p[p[a]]>=0)p[a]=p[p[a]];a=p[a];}return a;}
        bool join(int a,int b){a=root(a);b=root(b);if(a==b)return false;if(p[a]>p[b])std::swap(a,b);
            p[a]+=p[b];p[b]=a;return true;}
    };
    Model& m;
    const int n;
    std::vector<float> w;
    std::vector<int> where,index;
    std::vector<T> tree;
    std::vector<std::vector<int>> near;
    PriorRegroup(Model& model):m(model),n(m.n),w(n*n),where(n),index(n),tree(m.m),near(n){}
    E edge(int a,int b)const{if(a>b)std::swap(a,b);return {w[a*n+b],a,b};}
    void matrix(){
        for(int a=0;a<n;++a)for(int b=a+1;b<n;++b){
            auto p=m.pos[a],q=m.pos[b];float x=p.x()-q.x(),y=p.y()-q.y(),dist=m.cost[a*n+b];
            if constexpr(GROUP_PRIOR){
                float px=p.rx-p.lx,qx=q.rx-q.lx,py=p.ry-p.ly,qy=q.ry-q.ly;
                float sx=std::sqrt((px*px+qx*qx)/6),sy=std::sqrt((py*py+qy*qy)/6);
                auto norm=[](float dx,float dy){return std::sqrt(dx*dx+dy*dy);};
                float mean=(norm(x-sx,y)+norm(x+sx,y)+norm(x,y-sy)+norm(x,y+sy))*0.25f;
                dist=dist+(mean-dist)*(GROUP_PRIOR/100.0f);
            }
            w[a*n+b]=w[b*n+a]=dist;
        }
    }
    T mst(const std::vector<int>& ids)const{
        int z=ids.size();T ret;
        std::vector<float> key(z,std::numeric_limits<float>::infinity());
        std::vector<int> lead(z,-1);
        std::vector<unsigned char> used(z);
        key[0]=0;
        for(int t=0;t<z;++t){
            int i=-1;
            for(int j=0;j<z;++j)if(!used[j]&&(i<0||key[j]<key[i]))i=j;
            used[i]=1;
            if(lead[i]>=0){auto e=edge(ids[i],ids[lead[i]]);ret.total+=e.w;ret.edges.push_back(e);}
            for(int j=0;j<z;++j)if(!used[j]){
                float v=w[ids[i]*n+ids[j]];if(v<key[j])key[j]=v,lead[j]=i;
            }
        }
        return ret;
    }
    T removeThenInsert(const std::vector<int>& ids,const T& now,int u,int v)const{
        if(ids.size()==1)return {};
        DSU pieces(n);
        std::vector<E> remain;remain.reserve(ids.size()*2);
        for(auto e:now.edges)if(e.a!=u&&e.b!=u){pieces.join(e.a,e.b);remain.push_back(e);}
        const int degree=int(ids.size())-1-int(remain.size());
        if(degree>0){
            std::vector<std::vector<int>> partition;
            std::vector<int> names(n,-1);
            for(int a:ids)if(a!=u){
                int k=pieces.root(a);
                if(names[k]<0){names[k]=partition.size();partition.push_back({});}
                partition[names[k]].push_back(a);
            }
            std::vector<E> extensions;
            for(int i=0;i<int(partition.size());++i)for(int j=0;j<i;++j){
                E best{std::numeric_limits<float>::infinity(),-1,-1};
                for(int a:partition[i])for(int b:partition[j])best=std::min(best,edge(a,b));
                extensions.push_back(best);
            }
            std::sort(extensions.begin(),extensions.end());
            for(auto e:extensions)if(pieces.join(e.a,e.b))remain.push_back(e);
        }
        for(int a:ids)if(a!=u)remain.push_back(edge(a,v));
        std::sort(remain.begin(),remain.end());
        DSU all(n);T ans;ans.edges.reserve(ids.size()-1);
        for(auto e:remain)if(all.join(e.a,e.b)){
            ans.total+=e.w;ans.edges.push_back(e);
            if(ans.edges.size()+1==ids.size())break;
        }
        assert(ans.edges.size()+1==ids.size());
        return ans;
    }
    std::pair<int,int> refine(std::vector<std::vector<int>>& groups) {
        if(m.m<2)return {0,0};
        auto deadline=std::min(m.stop-std::chrono::milliseconds(900),C::now()+std::chrono::milliseconds(GROUP_MS));
        matrix();
        for(int i=0;i<m.m;++i){
            tree[i]=mst(groups[i]);
            for(int k=0;k<int(groups[i].size());++k){int a=groups[i][k];where[a]=i;index[a]=k;}
        }
        std::vector<int> ids(n);std::iota(ids.begin(),ids.end(),0);
        for(int a=0;a<n;++a){
            auto nodes=ids;
            const int span=std::min(28,n);
            std::partial_sort(nodes.begin(),nodes.begin()+span,nodes.end(),
                [&](int u,int v){return std::pair{w[a*n+u],u}<std::pair{w[a*n+v],v};});
            nodes.resize(span);near[a]=std::move(nodes);
        }
        uint64_t random=0xe81a2203f0db02d5ULL;
        auto pick=[&](int k){random^=random<<13;random^=random>>7;random^=random<<17;return int(random%k);};
        int accepted=0,tried=0,stable=0;
        for(int iter=0;iter<22000&&(iter%16||C::now()<deadline);++iter){
            int a=pick(n),A=where[a],b=-1;
            for(int j=0;j<8;++j){int q=near[a][pick(near[a].size())];if(where[q]!=A){b=q;break;}}
            if(b<0&&iter%5==0)b=pick(n);
            if(b<0)continue;
            int B=where[b];if(A==B)continue;
            if(groups[A].size()==1&&groups[B].size()==1)continue;
            ++tried;
            auto x=removeThenInsert(groups[A],tree[A],a,b);
            auto y=removeThenInsert(groups[B],tree[B],b,a);
            if(x.total+y.total+0.005<tree[A].total+tree[B].total){
                const int aPos=index[a],bPos=index[b];
                groups[A][aPos]=b;groups[B][bPos]=a;
                std::swap(where[a],where[b]);std::swap(index[a],index[b]);
                tree[A]=std::move(x);tree[B]=std::move(y);
                ++accepted;stable=0;
            }else if(++stable>=2600&&tried>=4500)break;
        }
        return {tried,accepted};
    }
};

#ifndef AHC045_UNIT
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model model;
    if(!(std::cin>>model.n>>model.m>>model.budget>>model.limit>>model.width)) return 1;
    model.sizes.resize(model.m);
    model.pos.resize(model.n);
    for(auto& i:model.sizes) std::cin>>i;
    for(auto& p:model.pos) std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
    model.measure();
    auto group=model.groups();
    if constexpr(GROUP_ENABLE){
      PriorRegroup position_model(model);
      auto [tried,changed]=position_model.refine(group);
#ifdef AHC045_DIAGNOSTIC
      std::cerr<<"GROUP "<<tried<<' '<<changed<<'\n';
#endif
    }
    std::vector<Edges> known(model.m);
    model.fit(group,known);
    if constexpr(LATENT_ENABLE)latent(model);
    certified_mst::Stats sum;
#if AHC045_ARM == 2
    certified_mst::WitnessIndex witness(model.n,model.inequalities);
    for(int g=0;g<model.m;++g) if(known[g].empty() && group[g].size()>1) {
        known[g]=model.mst(group[g],true).second;
        const auto stats=certified_mst::repair(model.n,group[g],known[g],model.cost,witness,model.stop);
        sum.first_bad+=stats.first_bad;
        sum.swaps+=stats.swaps;
        sum.inserted_bad+=stats.inserted_bad;
        sum.remaining+=stats.remaining;
        sum.exhausted+=stats.exhausted;
        sum.dead+=stats.dead;
        sum.checked+=stats.checked;
    }
#endif
    std::cout<<"!\n";
    for(int g=0;g<model.m;++g) {
        const auto& c=group[g];
        for(int i=0;i<int(c.size());++i) std::cout<<c[i]<<(i+1==int(c.size())?'\n':' ');
        if(known[g].empty()) known[g]=model.mst(c,true).second;
        for(auto [a,b]:known[g]) std::cout<<a<<' '<<b<<'\n';
    }
    std::cout<<std::flush;
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"CERT "<<model.used<<' '<<model.inequalities.size()<<' '
             <<model.extra_projection<<' '<<sum.first_bad<<' '<<sum.swaps<<' '
             <<sum.inserted_bad<<' '<<sum.remaining<<' '<<sum.exhausted<<' '
             <<sum.dead<<' '<<sum.checked<<'\n';
#endif
}

#endif
