#pragma GCC optimize("O3")
#include <cfloat>
#include <climits>
#ifndef AHC048_MIRROR
#define AHC048_MIRROR 1
#endif
// Public frozen baseline: https://github.com/tokotoko7777/ahc-workspace/blob/2264494b2ec7fa3fa9cc1161c9cc7d3891649bcb/problems/ahc048/main.cpp
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

#if !defined(AHC048_2GRAM_POOL) && !defined(AHC048_RECIPES_ONLY) && !defined(AHC048_DILUTION_ONLY)
#define AHC048_RESERVOIR
#endif

using Color=std::array<double,3>;
struct Operation {int type,well,tube;};
struct Option {
    Color color{};
    int well=-1,tube=-1,second=-1,used=0;
    bool keeps=false;
    double priority=std::numeric_limits<double>::infinity();
};
struct Result {
    std::vector<Operation> ops;
    long long score=0;
    int capacity=2;
};
static Color mix(const Color& a,const Color& b) {
    return {(a[0]+b[0])*.5,(a[1]+b[1])*.5,(a[2]+b[2])*.5};
}
static double error(const Color& a,const Color& b) {
    double x=a[0]-b[0],y=a[1]-b[1],z=a[2]-b[2];
    return std::sqrt(x*x+y*y+z*z);
}
struct Solver {
    int n,k,h,t,d;
    std::vector<Color> tube,target;
    Result run(bool dilution) const {
        const int wells=n*(n/2);
        std::vector<Color> cache(wells);
        std::vector<unsigned char> occupied(wells);
        struct Recipe {Color color;int a,b;};
        std::vector<Recipe> recipes;
        for(int a=0;a<k;++a) for(int b=a+1;b<k;++b)
            recipes.push_back({mix(tube[a],tube[b]),a,b});
        Result result;
        result.ops.reserve(3*h);
        double cumulative_error=0;
        int total_poured=0,stock=0;
        for(int i=0;i<h;++i) {
            int empty=-1;
            for(int j=0;j<wells;++j) if(!occupied[j]) {empty=j;break;}
            assert(empty>=0);
            const Color& wanted=target[i];
            const int spare=wells-stock;
            const int left=h-i-1;
            const int their_turns=t-int(result.ops.size())-2*left;
            // The value of creating one spare gram decays as the collection
            // fills up or the remaining target list becomes short.
            const double value_stock=d*.65*
                std::min(1.,double(left)/(6*(stock+1)));
            Option best;
            auto consider=[&](Color color,int j,int a,int b,int used,bool keeps) {
                if(used+1>their_turns) return;
                const int stock_diff=int(keeps)-int(occupied[j]);
                const double priority=1e4*error(color,wanted)+d*used-value_stock*stock_diff;
                if(priority<best.priority) best={color,j,a,b,used,keeps,priority};
            };
            for(int a=0;a<k;++a) consider(tube[a],empty,a,-1,1,false);
            if(spare>=2) for(auto [color,a,b]:recipes)
                consider(color,empty,a,b,2,true);
            for(int j=0;j<wells;++j) if(occupied[j]) {
                consider(cache[j],j,-1,-1,0,false);
                if(dilution) for(int a=0;a<k;++a)
                    consider(mix(cache[j],tube[a]),j,a,-1,1,true);
            }
            assert(best.well>=0);
            if(best.tube>=0) result.ops.push_back({1,best.well,best.tube});
            if(best.second>=0) result.ops.push_back({1,best.well,best.second});
            result.ops.push_back({2,best.well,-1});
            stock+=int(best.keeps)-int(occupied[best.well]);
            occupied[best.well]=best.keeps;
            if(best.keeps) cache[best.well]=best.color;
            total_poured+=best.used;
            cumulative_error+=error(best.color,wanted);
        }
        assert(total_poured-h==stock && int(result.ops.size())<=t);
        result.score=1+1LL*d*(total_poured-h)+std::llround(1e4*cumulative_error);
        return result;
    }
#if defined(AHC048_RESERVOIR) || defined(AHC048_RESERVOIR_ONLY)
    Result run_reservoir() const {
        constexpr int capacity=3;
        const int wells=n*(n/capacity);
        Result result;
        result.capacity=capacity;
        std::vector<Color> stored(wells);
        std::vector<int> volume(wells);
        auto add=[](const Color& color,int mass,const Color& fresh) {
            Color next{};
            for(int i=0;i<3;++i) next[i]=(mass*color[i]+fresh[i])/(mass+1);
            return next;
        };
        struct Recipe {Color color;std::array<int,3> tube{};int grams=0;};
        std::vector<Recipe> recipes;
        for(int a=0;a<k;++a) {
            recipes.push_back({tube[a],{a,-1,-1},1});
            for(int b=a+1;b<k;++b) {
                const auto pair=add(tube[a],1,tube[b]);
                recipes.push_back({pair,{a,b,-1},2});
                for(int c=b;c<k;++c) recipes.push_back({add(pair,2,tube[c]),{a,b,c},3});
                if(b==a+1) continue;
                recipes.push_back({add(tube[a],2,tube[b]),{a,a,b},3});
            }
            if(a+1<k) recipes.push_back({add(tube[a],2,tube[a+1]),{a,a,a+1},3});
        }
        int total=0,poured=0,nonempty=0;
        double total_error=0;
        for(int i=0;i<h;++i) {
            const int left=h-i-1,min_action=t-int(result.ops.size())-2*left;
            const double store_value=d*.65*std::min(1.,double(left)/(6*(total+1)));
            double value=std::numeric_limits<double>::infinity();
            Recipe best;
            int empty=-1,where=-1;
            auto consider=[&](const Recipe& x,int j) {
                const double estimate=1e4*error(x.color,target[i])+
                    d*x.grams-store_value*(x.grams-1);
                if(estimate<value) value=estimate,best=x,where=j;
            };
            for(int j=0;j<wells;++j) {
                const int v=volume[j];
                if(v==0) {
                    if(empty<0) empty=j;
                    continue;
                }
                consider({stored[j],{-1,-1,-1},0},j);
                if(v==capacity || min_action<2) continue;
                for(int a=0;a<k;++a) {
                    const auto next=add(stored[j],v,tube[a]);
                    consider({next,{a,-1,-1},1},j);
                    if(v+2<=capacity && min_action>=3)
                        for(int b=a;b<k;++b) consider({add(next,v+1,tube[b]),{a,b,-1},2},j);
                }
            }
            assert(empty>=0);
            for(const auto& x:recipes)
                if(x.grams+1<=min_action && (x.grams==1 || wells-nonempty>=2))
                    consider(x,empty);
            assert(where>=0);
            for(int k=0;k<best.grams;++k) result.ops.push_back({1,where,best.tube[k]});
            result.ops.push_back({2,where,-1});
            nonempty-=volume[where]>0;
            volume[where]+=best.grams-1;
            nonempty+=volume[where]>0;
            stored[where]=best.color;
            total+=best.grams-1;
            poured+=best.grams;
            total_error+=error(best.color,target[i]);
        }
        assert(total==poured-h && int(result.ops.size())<=t);
        result.score=1+1LL*d*(poured-h)+std::llround(1e4*total_error);
        return result;
    }
#endif

};


#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <chrono>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace split_reserve {
using Color=std::array<double,3>;
using Clock=std::chrono::steady_clock;
constexpr int gram=1<<16;
constexpr int max_pours=4;

// This arithmetic is exact (the colors still use double). Set integer_only
// to permit only 1g+2g -> deliver 1g -> 1g+1g, or the same resulting masses.
inline int residual_each(int a,int b,bool integer_only) {
    if(a<=0||b<=0||a+b<gram)return -1;
    const int left=a+b-gram;
    if(left&1)return -1;
    if(integer_only && (left/2)%gram)return -1;
    return left/2;
}

inline double norm_squared(const Color& a,const Color& b) {
    const double x=a[0]-b[0],y=a[1]-b[1],z=a[2]-b[2];
    return (x*x+y*y)+z*z;
}
inline Color combine(const Color& a,const Color& b,int m,int n) {
    assert(m+n>0);
    return {(a[0]*m+b[0]*n)/(m+n),(a[1]*m+b[1]*n)/(m+n),
            (a[2]*m+b[2]*n)/(m+n)};
}

struct Recipe {
    Color sum{};
    std::array<int,max_pours> ids{};
    int index=0;
};
class Recipes {
    struct Tree {
        std::vector<Recipe> nodes;
        std::vector<unsigned char> dimension;
        void build(int begin,int end) {
            if(begin>=end)return;
            int split=0;
            Color lo=nodes[begin].sum,hi=lo;
            for(int j=begin+1;j<end;++j)for(int a=0;a<3;++a) {
                lo[a]=std::min(lo[a],nodes[j].sum[a]);hi[a]=std::max(hi[a],nodes[j].sum[a]);
            }
            for(int a=1;a<3;++a)if(hi[a]-lo[a]>hi[split]-lo[split])split=a;
            int middle=(begin+end)/2;
            std::nth_element(nodes.begin()+begin,nodes.begin()+middle,nodes.begin()+end,
                [&](const Recipe& a,const Recipe& b){
                    return std::pair(a.sum[split],a.index)<std::pair(b.sum[split],b.index);
                });
            dimension[middle]=split;
            build(begin,middle);build(middle+1,end);
        }
        void build() {
            dimension.resize(nodes.size());
            build(0,nodes.size());
        }
        void find(int a,int b,const Color& q,int& at,double& v) const {
            if(a>=b)return;
            int m=(a+b)/2;
            const auto& z=nodes[m];
            const double d=norm_squared(q,z.sum);
            if(d<v||(d==v && z.index<nodes[at].index))v=d,at=m;
            const double dd=q[dimension[m]]-z.sum[dimension[m]];
            if(dd<=0) {
                find(a,m,q,at,v);
                if(dd*dd<=v)find(m+1,b,q,at,v);
            } else {
                find(m+1,b,q,at,v);
                if(dd*dd<=v)find(a,m,q,at,v);
            }
        }
        const Recipe& nearest(const Color& q)const{
            double d=std::numeric_limits<double>::infinity();
            int at=0;
            find(0,nodes.size(),q,at,d);
            return nodes[at];
        }
    };
    std::array<Tree,max_pours+1> tree;
public:
    explicit Recipes(const std::vector<Color>& tubes) {
        Recipe p;p.ids.fill(-1);
        auto enumerate=[&](auto&& self,int size,int first) -> void {
            if(size>0) {
                p.index=tree[size].nodes.size();
                tree[size].nodes.push_back(p);
            }
            if(size==max_pours)return;
            for(int i=first;i<int(tubes.size());++i) {
                auto saved=p; p.ids[size]=i;
                for(int j=0;j<3;++j)p.sum[j]+=tubes[i][j];
                self(self,size+1,i);
                p=saved;
            }
        };
        enumerate(enumerate,0,0);
        for(int i=1;i<=max_pours;++i)tree[i].build();
    }
    const Recipe& get(int p,const Color& target) const {return tree[p].nearest(target);}
};

struct Action {int type,a,b=-1,tube=-1;}; // a,b are flat cell IDs, not well IDs.
struct Plan {
    std::vector<Action> events;
    int cells=3,pours=0,pairs=0,fractional=0,fract_fusions=0;
    double sum_error=0;
    long long absolute=0;
    int stage=-1;
};
struct Batch {
    int mass=0;
    Color color{};
};
struct Policy {int cap;double credit,speed;};

struct Engine {
    int n,h,T,D;
    const std::vector<Color>& tube;
    const std::vector<Color>& target;
    const Recipes recipes;
    Engine(int n_,int h_,int T_,int D_,const std::vector<Color>& a,const std::vector<Color>& b)
       :n(n_),h(h_),T(T_),D(D_),tube(a),target(b),recipes(a) {}

    std::optional<Plan> run(Policy p,int mode,Clock::time_point deadline)const {
        // mode: 0 static, 1 merge and split if integer, 2 dyadic fractional.
        struct Edge {int a,b,u,v;};
        const int cap=p.cap,bins=n/cap,wells=n*bins;
        std::vector<Batch> store(wells);
        std::vector<Edge> neighbor;
        auto cell=[&](int w){return (w/bins)*n+cap*(w%bins);};
        if(mode)for(int r=0;r<n;++r)for(int c=0;c<bins;++c) {
            const int i=r*bins+c;
            if(c+1<bins) neighbor.push_back({i,i+1,cell(i)+cap-1,cell(i+1)});
            if(r+1<n) neighbor.push_back({i,i+bins,cell(i),cell(i+bins)});
        }
        Plan answer;answer.cells=cap;answer.events.reserve(5*h);
        int total_units=0,filled=0;
        for(int i=0;i<h;++i) {
            if((i&15)==0&&Clock::now()>=deadline)return std::nullopt;
            const int left=h-i-1;
            const int now=T-int(answer.events.size())-2*left;
            const double used_credit=D*p.credit*std::min(1.,double(left)/(p.speed*(1.+double(total_units)/gram)));
            const auto& wanted=target[i];
            struct Pick {
                int a=-1,other=-1,pours=0,tail_mass=0;
                Color color{};
                std::array<int,max_pours> ingredients{};
                double obj=std::numeric_limits<double>::infinity(),error=0;
            } best;
            auto consider=[&](int a,int e,int q,int remain,const Color& recipe,const Recipe* ref) {
                const double diff=std::sqrt(norm_squared(wanted,recipe));
                const double objective=10000*diff+D*q-used_credit*(q-1);
                if(objective<best.obj) {
                    best.a=a;best.other=e;best.pours=q;best.tail_mass=remain;
                    best.color=recipe;best.obj=objective;best.error=diff;
                    if(ref)best.ingredients=ref->ids;
                }
            };
            // Same ordinary recipes and budget in all arms.
            auto pour=[&](int a,int count) {
                if(count<=0)return;
                const auto& before=store[a];
                const double old=double(before.mass)/gram,weight=old+count;
                Color wish{};
                for(int f=0;f<3;++f)wish[f]=wanted[f]*weight-before.color[f]*old;
                const auto& item=recipes.get(count,wish);
                Color c{};
                for(int j=0;j<3;++j)c[j]=(before.color[j]*old+item.sum[j])/weight;
                consider(a,-1,count,before.mass+(count-1)*gram,c,&item);
            };
            int empty=-1;
            for(int a=0;a<wells;++a) {
                const auto& b=store[a];
                if(!b.mass) {if(empty<0)empty=a;continue;}
                if(b.mass>=gram) consider(a,-1,0,b.mass-gram,b.color,nullptr);
                const int add=std::min({max_pours,cap-b.mass/gram-(b.mass%gram!=0),now-1});
                for(int q=1;q<=add;++q) pour(a,q);
            }
            assert(empty>=0);
            const int add=std::min({max_pours,cap,now-1,wells-filled>=2?max_pours:1});
            for(int q=1;q<=add;++q)pour(empty,q);
            if(mode && now>=3)for(int e=0;e<int(neighbor.size());++e) {
                const auto& edge=neighbor[e];
                const auto& a=store[edge.a];const auto& b=store[edge.b];
                const int v=residual_each(a.mass,b.mass,mode==1);
                if(v<0)continue;
                const auto c=combine(a.color,b.color,a.mass,b.mass);
                consider(edge.a,e,0,v,c,nullptr);
            }
            assert(best.a>=0);
            if(best.other>=0) {
                const auto& e=neighbor[best.other];
                auto& a=store[e.a];auto& b=store[e.b];
                filled-=(a.mass>0)+(b.mass>0);
                answer.fract_fusions+=a.mass%gram!=0||b.mass%gram!=0;
                a=b={best.tail_mass,best.color};
                filled+=2*(best.tail_mass>0);
                answer.events.push_back({4,e.u,e.v});
                answer.events.push_back({2,cell(best.a)});
                answer.events.push_back({4,e.u,e.v});
                ++answer.pairs;
                answer.fractional+=best.tail_mass%gram!=0;
            } else {
                const auto a=best.a;
                for(int j=0;j<best.pours;++j)
                    answer.events.push_back({1,cell(a),-1,best.ingredients[j]});
                answer.events.push_back({2,cell(a)});
                filled-=(store[a].mass>0);
                store[a]={best.tail_mass,best.color};
                filled+=best.tail_mass>0;
            }
            total_units+=(best.pours-1)*gram;
            answer.pours+=best.pours;
            answer.sum_error+=best.error;
        }
        assert(total_units==(answer.pours-h)*gram && int(answer.events.size())<=T);
        answer.absolute=1+1LL*D*(answer.pours-h)+std::llround(answer.sum_error*1e4);
        return answer;
    }
};
}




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

namespace terminal48 {
using namespace split_reserve;
constexpr double INF=1e50;
struct Stats {
    int windows=0,improved=0,window_rows=0,window_changes=0;
    int tail_rows=0,tail_cols=0,tail_changes=0,drop_attempts=0,drop_accepted=0,pours_removed=0;
    long long gain_windows=0,gain_tail=0,window_us=0,tail_us=0;
};
struct Slot {
    int well=-1,begin=-1,end=-1,mass=0,after_draw=-1,batch=0;
    Color color{};
};
struct Layout {
    int n,h,bin,w;
    std::vector<Slot> stages;
    std::vector<int> at,job,before,terminal;
    Layout(int n_,int h_,int cap):n(n_),h(h_),bin(n_/cap),w(cap){}
    int label(int cell)const{return (cell/n)*bin+(cell%n)/w;}
    int cell(int a)const{return (a/bin)*n+(a%bin)*w;}
};
bool collect(const Plan& p,Layout& t,const std::vector<Color>& tube) {
    for(const auto& a:p.events)if(a.type!=1&&a.type!=2)return false;
    const int nb=t.n*t.bin,nsteps=int(p.events.size());
    t.terminal.assign(nb,-1);
    std::vector<int> live(nb),last_draw(nb,-1),batch(nb);
    std::vector<Color> colors(nb);
    t.at.resize(t.h);
    int i=0;
    for(int q=0;q<nsteps;++q) {
        const auto& e=p.events[q];
        const int j=t.label(e.a);
        if(e.type==1) {
            if(t.terminal[j]>=0)t.stages[t.terminal[j]].end=q;
            colors[j]=combine(colors[j],tube[e.tube],live[j],1);
            ++batch[j];
            ++live[j];assert(live[j]<=t.w);
            t.terminal[j]=int(t.stages.size());
            t.stages.push_back({j,q,nsteps,live[j],last_draw[j],batch[j],colors[j]});
        } else {
            assert(i<t.h && live[j]>0 && t.terminal[j]>=0);
            --live[j];batch[j]=0;last_draw[j]=q;
            t.at[i++]=q;t.job.push_back(t.terminal[j]);
        }
    }
    assert(i==t.h);
    t.before=t.job;
    return true;
}
double difference(const Slot& w,const Color& q){
    return std::sqrt(norm_squared(w.color,q));
}
int64_t cost(int D,int pours,int H,double e){return 1+1LL*D*(pours-H)+std::llround(1e4*e);}
struct Matrix {
    int n,m;std::vector<double> c;
    bool sparse=false;
    std::vector<std::vector<int>> adj;
    void prepare(int mode=0){
        int arcs=0;for(double x:c)arcs+=x<INF/2;
        sparse=mode==2||(mode==0&&arcs*5<n*m*2);
        if(!sparse)return;
        adj.assign(n,{});
        for(int i=0;i<n;++i)for(int j=0;j<m;++j)if((*this)(i,j)<INF/2)
            adj[i].push_back(j+1);
    }
    Matrix(int n_,int m_):n(n_),m(m_),c(std::size_t(n)*m,INF){}
    double& operator()(int i,int j){return c[std::size_t(i)*m+j];}
    double operator()(int i,int j)const{return c[std::size_t(i)*m+j];}
};
struct Matching {
    // Column j (1-indexed) has row p[j]. Column zero is only a dummy.
    std::vector<int> p;
    std::vector<double> u,v;
    std::vector<unsigned char> dead;
    Matching(int n,int m):p(m+1),u(n+1),v(m+1),dead(m+1){}
    bool augment_sparse(int row,const Matrix& a,Clock::time_point stop){
        std::vector<double> lo(a.m+1,INF);
        std::vector<int> way(a.m+1),active,visited;
        std::vector<unsigned char> seen=dead;
        active.reserve(a.m);visited.reserve(a.m+1);
        p[0]=row;int j0=0,work=0;
        do{
            if((work++&7)==0&&Clock::now()>=stop)return false;
            seen[j0]=1;visited.push_back(j0);const int i=p[j0];
            const double* raw=a.c.data()+std::size_t(i-1)*a.m;
            for(int j:a.adj[i-1])if(!seen[j]){
                const double c=raw[j-1]-u[i]-v[j];
                if(c<lo[j]){
                    if(lo[j]>=INF/2)active.push_back(j);
                    lo[j]=c;way[j]=j0;
                }
            }
            double d=INF;int j1=0;
            for(int j:active)if(!seen[j]&&(lo[j]<d||(lo[j]==d&&j<j1)))d=lo[j],j1=j;
            if(j1==0||d>=INF/2)return false;
            for(int j:visited)u[p[j]]+=d,v[j]-=d;
            for(int j:active)if(!seen[j])lo[j]-=d;
            j0=j1;
        }while(p[j0]);
        do {int j1=way[j0];p[j0]=p[j1];j0=j1;}while(j0);
        return true;
    }
    bool augment(int row,const Matrix& a,Clock::time_point stop){
        if(a.sparse)return augment_sparse(row,a,stop);
        std::vector<double> lo(a.m+1,INF);
        std::vector<int> way(a.m+1);
        std::vector<unsigned char> seen=dead;
        p[0]=row;int j0=0,work=0;
        do {
            if((work++&7)==0 && Clock::now()>=stop)return false;
            seen[j0]=1;
            const int i=p[j0];
            int j1=0;double d=INF;
            const double* raw=a.c.data()+std::size_t(i-1)*a.m;
            for(int j=1;j<=a.m;++j)if(!seen[j]) {
                double c=raw[j-1]-u[i]-v[j];
                if(c<lo[j])lo[j]=c,way[j]=j0;
                if(lo[j]<d)d=lo[j],j1=j;
            }
            if(j1==0||d>=INF/2)return false;
            for(int j=0;j<=a.m;++j) {
                if(dead[j])continue;
                if(seen[j])u[p[j]]+=d,v[j]-=d;
                else lo[j]-=d;
            }
            j0=j1;
        } while(p[j0]);
        do {
            int j1=way[j0];p[j0]=p[j1];j0=j1;
        } while(j0);
        return true;
    }
    bool solve(const Matrix& a,Clock::time_point stop){
        if(a.n>a.m)return false;
        for(int i=1;i<=a.n;++i)if(!augment(i,a,stop))return false;
        return true;
    }
    std::vector<int> result(int n)const{
        std::vector<int> r(n,-1);
        for(int j=1;j<int(p.size());++j)if(!dead[j]&&p[j])r[p[j]-1]=j-1;
        return r;
    }
    double score(const Matrix& a)const{
        double e=0;for(int j=1;j<=a.m;++j)if(!dead[j]&&p[j])e+=a(p[j]-1,j-1);
        return e;
    }
    bool remove(const Matrix& a,const std::vector<int>& tokens,Clock::time_point stop){
        std::vector<int> lost;
        for(int j:tokens) {
            ++j;assert(!dead[j]);dead[j]=1;
            if(p[j])lost.push_back(p[j]),p[j]=0;
        }
        for(int i:lost)if(!augment(i,a,stop))return false;
        return true;
    }
};
bool allowed(const Layout& t,int pos,int epoch){
    const auto& e=t.stages[epoch];return e.begin<t.at[pos]&&t.at[pos]<e.end;
}
int windows(Layout& t,const std::vector<Color>& targets,int width,int passes,Clock::time_point stop,Stats& c){
    auto start=Clock::now();int total=0;
    for(int round=0;round<passes&&Clock::now()<stop;++round){
        for(int l=(round&1)?-width/2:0;l<t.h;l+=width){
            if(Clock::now()>=stop)break;
            const int a=std::max(0,l),b=std::min(t.h,l+width),m=b-a;
            if(m<=1)continue;
            Matrix s(m,m);double old=0.;
            for(int i=0;i<m;++i){
                for(int j=0;j<m;++j){
                    int label=t.job[a+j];
                    if(allowed(t,a+i,label))s(i,j)=difference(t.stages[label],targets[a+i]);
                }
                old+=s(i,i);
            }
            s.prepare();
            Matching h(m,m);
            if(!h.solve(s,stop))break;
            ++c.windows;c.window_rows+=m;
            if(h.score(s)+1e-11>=old)continue;
            std::vector<int> next=h.result(m),r(m);
            int gain=0;
            for(int i=0;i<m;++i){
                r[i]=t.job[a+next[i]];
                gain+=r[i]!=t.job[a+i];
            }
            std::copy(r.begin(),r.end(),t.job.begin()+a);
            ++c.improved;c.window_changes+=gain;total+=gain;
        }
    }
    c.window_us+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    return total;
}
double error(const Layout& t,const std::vector<Color>& target){
    double z=0;for(int i=0;i<t.h;++i)z+=difference(t.stages[t.job[i]],target[i]);return z;
}
Plan render(const Plan& base,const Layout& t,const std::vector<Color>& target,int D,const std::vector<unsigned char>& skip={}){
    Plan out=base;int i=0;
    out.events.clear();out.pours=0;
    if(!skip.empty())assert(skip.size()==t.terminal.size());
    for(int q=0;q<int(base.events.size());++q) {
        auto a=base.events[q];int w=t.label(a.a);
        if(a.type==1){
            if(!skip.empty()&&skip[w]&&q>t.stages[t.terminal[w]].after_draw)continue;
            ++out.pours;
        } else {
            const int epoch=t.job[i];
            assert(q==t.at[i]&&allowed(t,i,epoch));
            if(!skip.empty()&&skip[t.stages[epoch].well])assert(t.stages[epoch].end<int(base.events.size()));
            a.a=t.cell(t.stages[epoch].well);++i;
        }
        out.events.push_back(a);
    }
    assert(i==t.h&&out.pours>=t.h);
    out.sum_error=error(t,target);out.absolute=cost(D,out.pours,t.h,out.sum_error);
    return out;
}
std::vector<unsigned char> optimize_tail(Layout& t,const Plan& base,const std::vector<Color>& target,int D,
                         int mode,Clock::time_point stop,Stats& c){
    auto start=Clock::now();const int N=t.terminal.size(),tail_end=base.events.size();
    std::vector<int> rows,columns;
    double frozen_error=0;
    for(int i=0;i<t.h;++i)if(t.stages[t.job[i]].end==tail_end)rows.push_back(i);
       else frozen_error+=difference(t.stages[t.job[i]],target[i]);
    std::vector<std::vector<int>> bins(N);
    for(int e:t.terminal)if(e>=0){
        const auto& w=t.stages[e];
        for(int k=0;k<w.mass;++k){bins[w.well].push_back(columns.size());columns.push_back(e);}
    }
    const int n=rows.size(),m=columns.size();c.tail_rows=n;c.tail_cols=m;
    std::vector<unsigned char> skip(N);
    if(n<=0||n>m||Clock::now()>=stop)return skip;
    Matrix a(n,m);
    for(int i=0;i<n;++i){
        if((i&15)==0&&Clock::now()>=stop)return skip;
        for(int e:t.terminal)if(e>=0 && allowed(t,rows[i],e)){
            double x=difference(t.stages[e],target[rows[i]]);
            for(int j:bins[t.stages[e].well])a(i,j)=x;
        }
    }
    a.prepare();
    Matching h(n,m);
    if(!h.solve(a,stop))return skip;
    int removed=0;
    auto trim=[&](){
        for(int w=0;w<N;++w)if(!skip[w]&&!bins[w].empty()) {
            bool unused=true;
            for(int j:bins[w])if(h.p[j+1])unused=false;
            if(!unused)continue;
            if(mode<2)continue;
            skip[w]=1;
            removed+=t.stages[t.terminal[w]].batch;
            for(int j:bins[w])h.dead[j+1]=1;
        }
    };
    trim();
    if(mode>=2)for(int pass=0;pass<2&&Clock::now()<stop;++pass){
        std::vector<std::pair<double,int>> v;
        for(int w=0;w<N;++w)if(!skip[w]&&!bins[w].empty()){
            int q=0;for(int j:bins[w])q+=h.p[j+1]!=0;assert(q);
            const auto& x=t.stages[t.terminal[w]];
            v.push_back({-double(x.batch)/q,w});
        }
        std::sort(v.begin(),v.end());
        int picks=0;bool changed=false;
        for(auto [order,w]:v){
            if(skip[w])continue;
            if(Clock::now()>=stop||++picks>32)break;
            ++c.drop_attempts;
            Matching nu=h;
            if(!nu.remove(a,bins[w],stop))continue;
            const int take=t.stages[t.terminal[w]].batch;
            const int64_t old=cost(D,base.pours-removed,t.h,frozen_error+h.score(a));
            const int64_t upd=cost(D,base.pours-removed-take,t.h,frozen_error+nu.score(a));
            if(upd>=old)continue;
            h=std::move(nu);skip[w]=1;removed+=take;++c.drop_accepted;changed=true;
            trim();
        }
        if(!changed)break;
    }
    const auto r=h.result(n);
    for(int i=0;i<n;++i){
        assert(r[i]>=0&&a(i,r[i])<INF/2&&allowed(t,rows[i],columns[r[i]]));
        c.tail_changes+=t.job[rows[i]]!=columns[r[i]];
        t.job[rows[i]]=columns[r[i]];
    }
    c.pours_removed=removed;
    c.tail_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    return skip;
}
Plan finish(const Plan& p,int n,int H,int D,const std::vector<Color>& tube,const std::vector<Color>& target,
            int wmode,int tailmode,Clock::time_point work,Stats& stats){
    if(wmode==0&&tailmode==0)return p;
    Layout t(n,H,p.cells);
    if(!collect(p,t,tube))return p;
    Plan incumbent=p;
    if(wmode>0){
        const auto now=Clock::now();
        auto end=tailmode?now+(work-now)*45/100:work;
        int width=wmode==1?48:wmode==2?72:wmode==4?t.h:32;
        int passes=wmode==1?2:wmode==2?2:wmode==4?1:4;
        if(windows(t,target,width,passes,end,stats)){
            auto out=render(p,t,target,D);
            assert(out.absolute<=incumbent.absolute+1 && out.pours==p.pours);
            if(out.absolute<incumbent.absolute)incumbent=std::move(out);
        }
        stats.gain_windows=p.absolute-incumbent.absolute;
    }
    if(tailmode>0&&Clock::now()<work){
        auto skip=optimize_tail(t,p,target,D,tailmode,work,stats);
        if(stats.tail_changes||stats.pours_removed){
            auto out=render(p,t,target,D,skip);
            assert(out.pours==p.pours-stats.pours_removed);
            if(out.absolute<incumbent.absolute){
                stats.gain_tail=incumbent.absolute-out.absolute;
                incumbent=std::move(out);
            }
        }
    }
    return incumbent;
}
} // namespace terminal48
namespace refit48 {
using namespace split_reserve;
using terminal48::Layout;
struct Stat {int pours=0,parts=0,trials=0,changed=0,pairs=0,links=0;long long gain=0,us=0;};
struct Edge {int job;double weight;};
struct Model {
    std::vector<Color> made;
    std::vector<std::vector<Edge>> influence;
    std::vector<std::vector<int>> groups;
    explicit Model(int H,int N):made(H),influence(N){}
};
bool prepare(const Plan& p,int n,int H,const std::vector<Color>& pigment,Model& model,
                 Clock::time_point stop){
    for(const auto& a:p.events)if(a.type!=1&&a.type!=2)return false;
    Layout t(n,H,p.cells);const int N=t.bin*n;
    struct State {
        Color mix{};
        int mass=0;
        std::vector<std::pair<int,double>> members;
        std::vector<int> batch;
    };
    std::vector<State> v(N);int j=0;
    for(int i=0;i<int(p.events.size());++i){
        if((i&31)==0&&Clock::now()>=stop)return false;
        const auto& a=p.events[i];auto& w=v[t.label(a.a)];
        if(a.type==1){
            const double scale=double(w.mass)/(w.mass+1);
            int keep=0;
            for(auto [id,c]:w.members)if(c*scale>2e-12)w.members[keep++]={id,c*scale};
            w.members.resize(keep);w.members.push_back({i,1./(w.mass+1)});
            w.mix=combine(w.mix,pigment[a.tube],w.mass,1);++w.mass;w.batch.push_back(i);
        }else{
            assert(w.mass>0 && j<H);
            model.made[j]=w.mix;
            for(auto [id,c]:w.members)model.influence[id].push_back({j,c});
            if(!w.batch.empty()){model.groups.push_back(std::move(w.batch));w.batch.clear();}
            --w.mass;++j;
        }
    }
    assert(j==H);return true;
}
Color algebra(Color a,Color b){for(int d=0;d<3;++d)a[d]-=b[d];return a;}
Color sum(Color a,Color b){for(int d=0;d<3;++d)a[d]+=b[d];return a;}
double value(const std::vector<Edge>& v,const std::vector<Color>& residual,const Color& delta){
    double ans=0;
    for(auto [j,c]:v){
        double a=residual[j][0]+c*delta[0],b=residual[j][1]+c*delta[1],d=residual[j][2]+c*delta[2];
        ans+=std::sqrt(a*a+b*b+d*d);
    }
    return ans;
}
void apply(const std::vector<Edge>& v,std::vector<Color>& residual,const Color& delta){
    for(auto [j,c]:v)for(int k=0;k<3;++k)residual[j][k]+=c*delta[k];
}
Plan improve(const Plan& input,int n,int H,int D,const std::vector<Color>& tube,const std::vector<Color>& target,
             int mode,Clock::time_point stop,Stat& stat){
    const auto start=Clock::now();
    Model m(H,input.events.size());
    if(Clock::now()>=stop||!prepare(input,n,H,tube,m,stop))return input;
    for(int j=0;j<H;++j)m.made[j]=algebra(m.made[j],target[j]);
    std::vector<std::tuple<Color,int,int>> all_pairs;
    for(int i=0;i<int(tube.size());++i)for(int j=i;j<int(tube.size());++j)
        all_pairs.push_back({sum(tube[i],tube[j]),i,j});
    Plan out=input;bool finished=false;
    for(int pass=0;pass<3&&!finished;++pass){
        bool changed=false;
        const int w=m.groups.size();
        for(int k=0;k<w;++k){
            if((k&3)==0&&Clock::now()>=stop){finished=true;break;}
            const auto& group=m.groups[(pass&1)?k:w-1-k];
            const int g=group.size();
            ++stat.parts;
            auto attempt_single=[&](int i){
                const auto& v=m.influence[i];
                if(v.empty())return;
                auto& e=out.events[i];int prev=e.tube,best=prev;
                double a=value(v,m.made,{});
                for(int j=0;j<int(tube.size());++j)if(j!=prev){
                    double f=value(v,m.made,algebra(tube[j],tube[prev]));++stat.trials;
                    if(f+1e-12<a)a=f,best=j;
                }
                if(best==prev)return;
                apply(v,m.made,algebra(tube[best],tube[prev]));
                e.tube=best;changed=true;++stat.changed;
            };
            if(mode>=2&&g>=2&&pass<=1){
                for(int o=0;o+1<g;++o){
                    const int i=group[o],j=group[o+1];const auto& v=m.influence[i],&u=m.influence[j];
                    bool same=v.size()==u.size()&&!v.empty();
                    for(int z=0;z<int(v.size())&&same;++z)same=v[z].job==u[z].job&&std::abs(v[z].weight-u[z].weight)<1e-13;
                    if(!same)continue;
                    const int t=out.events[i].tube,s=out.events[j].tube;
                    const auto x=sum(tube[t],tube[s]);
                    double a=value(v,m.made,{});int b=t,c=s;Color delta{};
                    for(auto [q,ti,tj]:all_pairs) {
                        double f=value(v,m.made,algebra(q,x));++stat.trials;
                        if(f+1e-12<a)a=f,b=ti,c=tj,delta=algebra(q,x);
                    }
                    if(b==t&&c==s)continue;
                    apply(v,m.made,delta);out.events[i].tube=b;out.events[j].tube=c;
                    changed=true;++stat.pairs;
                }
            }
            for(int i:group)attempt_single(i);
        }
        if(!changed)break;
    }
    if(!stat.changed&&!stat.pairs)return input;
    Layout layout(n,H,out.cells);const bool ok=terminal48::collect(out,layout,tube);assert(ok);
    out.sum_error=terminal48::error(layout,target);out.absolute=terminal48::cost(D,out.pours,H,out.sum_error);
    stat.pours=input.pours;for(const auto& e:m.influence)stat.links+=e.size();
    stat.us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    if(out.absolute>=input.absolute)return input;
    stat.gain=input.absolute-out.absolute;
    return out;
}
} // namespace refit48
namespace remove48 {
using namespace split_reserve;
struct Stat {int tested=0,drops=0,W=0;long long gain=0,us=0;};
struct Event {int i,tube,desired;};
struct Outcome{bool ok;double error;int leftover;};
Outcome evaluate(const std::vector<Event>& events,int cap,const std::vector<Color>& tube,
                 const std::vector<Color>& target,const std::vector<unsigned char>& gone,int removed){
    int grams=0;Color c{};double e=0;
    for(auto [i,who,q]:events){
        if(gone[i]||i==removed)continue;
        if(q==-1){
            if(grams>=cap)return {false,e,grams};
            c=combine(c,tube[who],grams,1);++grams;
        } else {
            if(grams<=0)return {false,e,grams};
            --grams;e+=std::sqrt(norm_squared(c,target[q]));
        }
    }
    return {true,e,grams};
}
Plan prune(const Plan& original,int n,int H,int D,const std::vector<Color>& tube,
           const std::vector<Color>& target,Clock::time_point stop,Stat& stats){
    const auto start=Clock::now();
    terminal48::Layout layout(n,H,original.cells);
    std::vector<std::vector<Event>> well(n*layout.bin);
    std::vector<unsigned char> gone(original.events.size());
    int q=0;
    for(int i=0;i<int(original.events.size());++i){
        const auto a=original.events[i];if(a.type!=1&&a.type!=2)return original;
        well[layout.label(a.a)].push_back({i,a.tube,a.type==1?-1:q++});
    }
    assert(q==H);
    std::vector<Outcome> old;double sum=0.;
    for(const auto& t:well){
        Outcome z=evaluate(t,original.cells,tube,target,gone,-1);assert(z.ok);sum+=z.error;old.push_back(z);
    }
    int pours=original.pours;
    for(int w=0;w<int(well.size())&&Clock::now()<stop;++w){
        if(old[w].leftover<=0)continue;
        ++stats.W;const auto& x=well[w];
        while(old[w].leftover>0&&Clock::now()<stop){
            int live=0,last_dry=-1;
            for(int j=0;j<int(x.size());++j)if(!gone[x[j].i]){
                if(x[j].desired==-1)++live;
                else if(--live==0)last_dry=j;
            }
            int pick=-1;double err=old[w].error,after=0;
            auto best=terminal48::cost(D,pours,H,sum);
            for(int j=int(x.size())-1;j>last_dry;--j)if(x[j].desired==-1&&!gone[x[j].i]){
                if((stats.tested&15)==0&&Clock::now()>=stop)break;
                ++stats.tested;
                const auto t=evaluate(x,original.cells,tube,target,gone,x[j].i);assert(t.ok);
                auto v=terminal48::cost(D,pours-1,H,sum-old[w].error+t.error);
                if(v<best||(pick>=0&&v==best&&t.error<err)){
                    best=v;pick=x[j].i;err=t.error;after=t.leftover;
                }
            }
            if(pick<0)break;
            gone[pick]=1;--pours;++stats.drops;
            sum+=err-old[w].error;old[w]={true,err,int(after)};
        }
    }
    stats.us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    if(!stats.drops)return original;
    Plan out=original;out.events.clear();out.pours=pours;
    for(int i=0;i<int(original.events.size());++i)if(!gone[i])out.events.push_back(original.events[i]);
    terminal48::Layout result(n,H,out.cells);
    const bool ok=terminal48::collect(out,result,tube);assert(ok&&pours>=H);
    out.sum_error=terminal48::error(result,target);
    out.absolute=terminal48::cost(D,pours,H,out.sum_error);
    if(out.absolute>=original.absolute)return original;
    stats.gain=original.absolute-out.absolute;
    return out;
}
}

#ifndef AHC048_MS
#define AHC048_MS 2350
#endif
#ifndef AHC048_POST
#define AHC048_POST 115
#endif
namespace dose48 {
using namespace std;
#ifndef AHC048_MIRROR
#define AHC048_MIRROR 0
#endif
bool arrangement(int n,int bands){
    return AHC048_MIRROR?5*((bands+1)/2)<=n:3*bands<=n;
}
using C=array<double,3>;
using Clock=chrono::steady_clock;
struct Recipe {
    float x,y,z;
    uint64_t lo=0,hi=0;
    array<uint8_t,10> ids{};
    int serial=0;
    float get(int k)const{return k==0?x:(k==1?y:z);}
};
struct Tree {
    struct Node{int l,r,a=-1,b=-1;array<float,3> lo{},hi{};};
    vector<Node> node;
    vector<Recipe>& source;
    explicit Tree(vector<Recipe>& points):source(points){node.reserve(points.size()/5+3);build(0,points.size());}
    int build(int l,int r){
        const int index=node.size();Node u{l,r};
        for(int k=0;k<3;++k){u.lo[k]=FLT_MAX;u.hi[k]=-FLT_MAX;}
        for(int i=l;i<r;++i)for(int k=0;k<3;++k){u.lo[k]=min(u.lo[k],source[i].get(k));u.hi[k]=max(u.hi[k],source[i].get(k));}
        node.push_back(u);
        if(r-l>16){
            int k=0;for(int i=1;i<3;++i)if(u.hi[i]-u.lo[i]>u.hi[k]-u.lo[k])k=i;
            const int m=(l+r)/2;
            nth_element(source.begin()+l,source.begin()+m,source.begin()+r,[&](const Recipe& a,const Recipe& b){
                return a.get(k)<b.get(k)||(a.get(k)==b.get(k)&&a.serial<b.serial);
            });
            const int a=build(l,m),b=build(m,r);node[index].a=a;node[index].b=b;
        }
        return index;
    }
    float bound(const array<float,3>& p,int id)const{
        const auto& r=node[id];float z=0;
        for(int k=0;k<3;++k){
            float d=p[k]<r.lo[k]?r.lo[k]-p[k]:(p[k]>r.hi[k]?p[k]-r.hi[k]:0);
            z+=d*d;
        }
        return z;
    }
    void query(const array<float,3>& p,int id,uint64_t a,uint64_t b,uint64_t ga,uint64_t gb,double& e,int& best)const{
        const auto& u=node[id];
        if(u.a<0)for(int j=u.l;j<u.r;++j){
            const auto& r=source[j];
            const float x=r.x-p[0],y=r.y-p[1],z=r.z-p[2];const float d=x*x+y*y+z*z;
            if(d>e||(d==e&&(best<0||r.serial>=source[best].serial))||((a-r.lo)&ga)!=ga||((b-r.hi)&gb)!=gb)continue;
            e=d;best=j;
        }else{
            const float x=bound(p,u.a),y=bound(p,u.b);
            const int f=x<=y?u.a:u.b,g=x<=y?u.b:u.a;
            if(min(x,y)<=e)query(p,f,a,b,ga,gb,e,best);
            if(max(x,y)<=e)query(p,g,a,b,ga,gb,e,best);
        }
    }
};
struct Plate {
    int N=20,K,H,T,D,q,bands,per;
    vector<C> tube,target;
    vector<vector<int>> horiz,vert;
    vector<int> count,ready;
    vector<bool> awake;
    vector<array<int,5>> ops;
    vector<array<uint8_t,10>> recipes;
    int pours=0,used=0;
    int donor(int j)const{
        const int b=j/per;
        return AHC048_MIRROR?5*(b/2)+(b%2?4:0):3*b;
    }
    int valve(int j)const{
        const int b=j/per;
        return AHC048_MIRROR?5*(b/2)+(b%2?3:1):3*b+1;
    }
    int bus(int j)const{return AHC048_MIRROR?5*((j/per)/2)+2:3*(j/per)+2;}
    int left(int j)const{return 1+q*(j%per);}
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void serve(){ops.push_back({2,2,0,0,0});}
    void emit(){
        horiz.assign(N,vector<int>(N-1,1));vert.assign(N-1,vector<int>(N,1));
        for(int r=0;r<N-1;++r)vert[r][0]=0;
        for(int g=0;g<bands;++g){
            const int r=bus(g*per);
            fill(horiz[r].begin(),horiz[r].end(),0);
        }
        for(int j=0;j<K;++j)if(count[j]){
            ++used;
            const int r=donor(j),l=left(j);
            for(int d=0;d<q;++d){if(d)horiz[r][l+d-1]=0;vert[min(r,valve(j))][l+d]=0;}
        }
        ready.assign(K,q);awake.assign(K,false);
        vector<int> remaining=count;
        for(int t=0;t<H;++t){
            const auto r=recipes[t];
            if(r[0]==255){
                pour(2,0,r[1]);serve();continue;
            }
            vector<pair<int,int>> links;
            for(int j=0;j<q;++j){
                int k=r[j],v=valve(k),z=left(k);
                if(!awake[k]){
                    awake[k]=true;
                    pour(donor(k),z,k);pour(donor(k),z,k);
                    for(int i=0;i<q;++i)edge(donor(k),z+i,v,z+i);
                }
                assert(ready[k]>0);const int a=z+q-ready[k];--ready[k];--remaining[k];
                edge(v,a,bus(k),a);links.push_back({k,a});
            }
            serve();
            for(auto [k,x]:links)edge(valve(k),x,bus(k),x);
            int prev=-1;
            for(auto [k,x]:links)if(k!=prev){
                if(ready[k]==0){
                    if(remaining[k]>0){
                        const int r=donor(k),v=valve(k),z=left(k);
                        for(int j=0;j<q;++j)edge(r,z+j,v,z+j);
                        pour(r,z,k);
                        for(int j=0;j<q;++j)edge(r,z+j,v,z+j);
                    }
                    ready[k]=q;
                }
                prev=k;
            }
        }
    }
    long long solve(int z,Clock::time_point stop,bool use_kd=true){
        q=z;per=(N-1)/q;if(!per)return LLONG_MAX;
        bands=(K+per-1)/per;
        if(!arrangement(N,bands))return LLONG_MAX;
        long long combos=1;
        for(int i=1;i<=q;++i)combos=combos*(K+i-1)/i;
        if(combos>275000)return LLONG_MAX;
        const int dose_bound=(T-2*H-(3*q+3)*K)/(4*q);
        const int nd=min(H,max(0,dose_bound));
        if(nd<=0)return LLONG_MAX;
        vector<Recipe> bank;
        array<uint8_t,10> ids{};vector<int> alloc(K);
        const auto make=[&](auto&& self,int l,int at,C sum,uint64_t lo,uint64_t hi)->void{
            if(at==q){bank.push_back({float(sum[0]/q),float(sum[1]/q),float(sum[2]/q),lo,hi,ids,int(bank.size())});return;}
            for(int j=l;j<K;++j){
                ids[at]=uint8_t(j);
                C a=sum;for(int m=0;m<3;++m)a[m]+=tube[j][m];
                self(self,j,at+1,a,lo+(j<12?(1ULL<<(5*j)):0),hi+(j>=12?(1ULL<<(5*(j-12))):0));
            }
        };
        make(make,0,0,C{},0,0);
        if(Clock::now()>=stop)return LLONG_MAX;
        optional<Tree> tree;
        if(use_kd)tree.emplace(bank);
        double err=0.;
        auto norm=[](C a,C b){double s=0.;for(int j=0;j<3;++j)s+=(a[j]-b[j])*(a[j]-b[j]);return s;};
        vector<int> single(H);vector<double> sd(H);vector<pair<double,int>> difficult;
        for(int i=0;i<H;++i){
            sd[i]=DBL_MAX;for(int j=0;j<K;++j){double v=norm(tube[j],target[i]);if(v<sd[i])sd[i]=v,single[i]=j;}
            difficult.emplace_back(-sd[i],i);
        }
        sort(difficult.begin(),difficult.end());vector<unsigned char> dose(H);
        for(int i=0;i<nd;++i)dose[difficult[i].second]=1;
        ready.assign(K,q);count.assign(K,0);recipes.clear();
        // Generate the lane guard instead of relying on a literal width.
        uint64_t ga=0,gb=0;
        for(int j=0;j<K;++j)if(j<12)ga|=1ULL<<(5*j+4);else gb|=1ULL<<(5*(j-12)+4);
        for(int i=0;i<H;++i){
            if(!(i&15)&&Clock::now()>=stop)return LLONG_MAX;
            double e=sd[i];int best=-1;
            if(dose[i]){
                uint64_t av0=ga,av1=gb;
                for(int j=0;j<K;++j)if(j<12)av0|=uint64_t(ready[j])<<(5*j);else av1|=uint64_t(ready[j])<<(5*(j-12));
                const float x=target[i][0],y=target[i][1],z=target[i][2];
                int j=-1;
                if(tree)tree->query({x,y,z},0,av0,av1,ga,gb,e,best);
                else for(const auto& r:bank){
                    ++j;
                    float dx=r.x-x,dy=r.y-y,dz=r.z-z;
                    float dd=dx*dx+dy*dy+dz*dz;
                    if(dd>=e||((av0-r.lo)&ga)!=ga||((av1-r.hi)&gb)!=gb)continue;
                    e=dd;best=j;
                }
            }
            if(best<0){
                array<uint8_t,10> a{};a[0]=255;a[1]=single[i];recipes.push_back(a);err+=sqrt(sd[i]);
            }else{
                const auto& a=bank[best].ids;recipes.push_back(a);C result{};
                for(int j=0;j<q;++j){
                    int k=a[j];--ready[k];++count[k];
                    for(int m=0;m<3;++m)result[m]+=tube[k][m]/q;
                }
                for(int j=0;j<q;++j)if(!ready[a[j]])ready[a[j]]=q;
                err+=sqrt(norm(result,target[i]));
            }
        }
        emit();assert(int(ops.size())<=T);
        return 1+1LL*D*(pours-H)+llround(1e4*err);
    }
    void print()const{
        for(const auto& z:horiz)for(int j=0;j<int(z.size());++j)cout<<z[j]<<(j+1==int(z.size())?'\n':' ');
        for(const auto& z:vert)for(int j=0;j<int(z.size());++j)cout<<z[j]<<(j+1==int(z.size())?'\n':' ');
        for(auto [op,r,c,k,d]:ops){cout<<op<<' '<<r<<' '<<c;if(op==1)cout<<' '<<k;if(op==4)cout<<' '<<k<<' '<<d;cout<<'\n';}
    }
};

pair<long long,Plate> plan(Plate source,Clock::time_point stop){
    vector<pair<double,int>> schedule;
    for(int q=2;q<=10;++q){
        int per=(source.N-1)/q;
        if(!per||!dose48::arrangement(source.N,(source.K+per-1)/per))continue;
        int slots=max(0,min(source.H,(source.T-2*source.H-(3*q+3)*source.K)/(4*q)));
        if(slots<source.H*3/5)continue;
        // Favor finer resolution if enough deliveries can fit. Try only
        // measurable, turn-feasible options, not a formula for adoption.
        schedule.emplace_back(-double(slots*slots)*q/(source.H*source.H),q);
    }
    sort(schedule.begin(),schedule.end());
    long long score=LLONG_MAX;Plate best;
    for(auto [priority,q]:schedule){
        if(Clock::now()>=stop)break;
        auto p=source;auto x=p.solve(q,stop);
        if(x<score)score=x,best=std::move(p);
    }
    return {score,std::move(best)};
}

}
// https://github.com/tokotoko7777/ahc-workspace
#include <cassert>
#include <cstdint>

namespace ahc {
/// Counters for lazily refilled batches of identical capacity.
/// A successful draw cannot span a batch boundary. "ready" includes the next
/// full batch if there is no partial batch, even if it has not been filled yet.
struct BatchUsage {
    std::uint64_t fills, depleted, ready;
};
constexpr BatchUsage batch_usage(std::uint64_t capacity,std::uint64_t units_used) {
    assert(capacity);
    const auto m=units_used/capacity,r=units_used%capacity;
    return {m+std::uint64_t(r!=0),m,capacity-r};
}
struct BatchDrawDelta {
    bool allowed=false, new_batch=false, depleted=false;
};
constexpr BatchDrawDelta batch_draw(std::uint64_t capacity,std::uint64_t units_used,std::uint64_t take) {
    assert(capacity);
    const auto r=units_used%capacity, ready=capacity-r;
    if(!take||take>ready)return {};
    return {true,r==0,take==ready};
}
} // namespace ahc
// A contiguous pure-dose lane next to an always empty collector after each serving.
// Uses the original Plate geometry interface, and leaves recipes unchanged.
namespace strip48 {
using namespace std;
struct Size {
    int ops=0, pours=0, mixed=0;
    vector<int> units, occurs;
};
template<class Plate> Size size_of(const Plate& p,bool direct,bool moving=false) {
    assert(!moving||direct);
    Size s;
    s.units.assign(p.K,0);s.occurs.assign(p.K,0);
    vector<int> last(p.K,-1);
    for(int t=0;t<p.H;++t){
        const auto& r=p.recipes[t];
        if(r[0]==255) continue;
        ++s.mixed;
        for(int j=0;j<p.q;++j){
            int k=r[j];assert(0<=k&&k<p.K);
            ++s.units[k];s.occurs[k]+=(last[k]!=t);last[k]=t;
        }
    }
    s.pours=p.H-s.mixed;s.ops=2*(p.H-s.mixed)+s.mixed;
    for(int k=0;k<p.K;++k){
        int u=s.units[k],n=s.occurs[k];
        if(u){
            const auto summary=ahc::batch_usage(p.q,u);
            const int cycles=summary.fills,exhausted=summary.depleted;
            s.pours+=cycles+!direct;
            s.ops+=moving?2*n-exhausted+2*cycles-1:4*n-exhausted+(direct?0:2*cycles);
        }
    }
    return s;
}
template<class Plate> void emit(Plate& p, const Size& b, bool direct, bool compact=false) {
    assert(!compact||direct);
    const auto row=[&](int k){int g=k/p.per;return compact?3*(g/2)+((g&1)?2:0):p.valve(k);};
    const auto highway=[&](int k){int g=k/p.per;return compact?3*(g/2)+1:p.bus(k);};
    p.horiz.assign(p.N,vector<int>(p.N-1,1));p.vert.assign(p.N-1,vector<int>(p.N,1));
    for(int r=0;r+1<p.N;++r)p.vert[r][0]=0; // common path
    for(int band=0;band<p.bands;++band){
        const int r=highway(band*p.per);
        assert(r<p.N&&row(band*p.per)<p.N);
        fill(p.horiz[r].begin(),p.horiz[r].end(),0);
    }
    p.ops.clear();p.ops.reserve(b.ops);p.pours=p.used=0;p.count=b.units;
    p.ready.assign(p.K,p.q);p.awake.assign(p.K,false);
    for(int k=0;k<p.K;++k)if(b.units[k]){
        ++p.used;
        int donor=p.donor(k),v=row(k),l=p.left(k),r=l+p.q-1;
        assert(1<=l&&r<p.N);
        for(int c=l;c<r;++c)p.horiz[v][c]=0;
        if(!direct){
            for(int c=l;c<r;++c)p.horiz[donor][c]=0;
            // Exactly one reserve/strip edge; all strip/collector edges closed.
            p.vert[min(donor,v)][r]=0;
        }
    }
    vector<int> remaining=b.units;
    vector<int> used_now(p.K);
    vector<array<int,3>> links;links.reserve(p.q);
    vector<int> used_tubes;used_tubes.reserve(p.q);
    for(int t=0;t<p.H;++t){
        const auto& r=p.recipes[t];
        if(r[0]==255){
            p.pour(2,0,r[1]);p.serve();continue;
        }
        used_tubes.clear();
        for(int j=0;j<p.q;++j){
            int k=r[j];
            if(!used_now[k]++)used_tubes.push_back(k);
        }
        links.clear();
        for(int k:used_tubes){
            int d=p.donor(k),v=row(k),l=p.left(k),bus=highway(k),right=l+p.q-1;
            int first=right+1-p.ready[k],last=first+used_now[k]-1;
            assert(l<=first&&last<=right);
            if(!p.awake[k]){
                assert(first==l);
                p.awake[k]=true;
                if(direct)p.pour(v,l,k);
                else {p.pour(d,l,k);p.pour(d,l,k);p.edge(d,right,v,right);}
            }
            if(last<right)p.edge(v,last,v,last+1); // disconnect selected k cells before opening bus
            p.edge(v,first,bus,first);
            links.push_back({k,first,last});
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        p.serve();
        for(auto [k,first,last]:links)p.edge(row(k),first,highway(k),first);
        for(auto [k,first,last]:links){
            int d=p.donor(k),v=row(k),l=p.left(k),right=l+p.q-1;
            if(first>l)p.edge(v,first-1,v,first); // connect two empty intervals
            if(!p.ready[k]){
                if(remaining[k]>0){
                    if(direct)p.pour(v,l,k);
                    else {p.edge(d,right,v,right);p.pour(d,l,k);p.edge(d,right,v,right);}
                }
                p.ready[k]=p.q;
            }
        }
    }
    assert(p.pours==b.pours&&int(p.ops.size())==b.ops);
}

// Same connected strip but keep the prefix open to the collector.
// Move its sole closed seam (or the initial fixed outlet) forward, never
// closing/opening around every serving. Refill only after a complete serving.
template<class Plate> void emit_moving(Plate& p,const Size& s,bool compact) {
    const auto row=[&](int k){int g=k/p.per;return compact?3*(g/2)+((g&1)?2:0):p.valve(k);};
    const auto highway=[&](int k){int g=k/p.per;return compact?3*(g/2)+1:p.bus(k);};
    p.horiz.assign(p.N,vector<int>(p.N-1,1));p.vert.assign(p.N-1,vector<int>(p.N,1));
    for(int r=0;r+1<p.N;++r)p.vert[r][0]=0;
    for(int band=0;band<p.bands;++band){
        const int r=highway(band*p.per);
        assert(r<p.N&&row(band*p.per)<p.N);
        fill(p.horiz[r].begin(),p.horiz[r].end(),0);
    }
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;p.count=s.units;
    p.ready.assign(p.K,p.q);p.awake.assign(p.K,false);
    for(int k=0;k<p.K;++k)if(s.units[k]){
        ++p.used;
        const int v=row(k),l=p.left(k),r=l+p.q-1;
        assert(1<=l&&r<p.N);
        for(int c=l;c<r;++c)p.horiz[v][c]=0;
    }
    vector<int> remaining=s.units,used_now(p.K);
    vector<int> chosen;chosen.reserve(p.q);
    for(int t=0;t<p.H;++t){
        const auto& recipe=p.recipes[t];
        if(recipe[0]==255){
            p.pour(2,0,recipe[1]);p.serve();continue;
        }
        chosen.clear();
        for(int j=0;j<p.q;++j){int k=recipe[j];if(!used_now[k]++)chosen.push_back(k);}
        for(int k:chosen){
            const int v=row(k),l=p.left(k),right=l+p.q-1;
            const int first=right+1-p.ready[k],last=first+used_now[k]-1;
            assert(l<=first&&last<=right);
            if(!p.awake[k]){
                // This strip was never connected to the collector.
                assert(first==l);
                p.awake[k]=true;p.pour(v,l,k);
            }
            if(last<right)p.edge(v,last,v,last+1); // isolate still-live suffix before opening
            if(first==l)p.edge(v,l,highway(k),l); // the opening for a newly full strip
            else p.edge(v,first-1,v,first); // earlier spent part can stay on the collector
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        p.serve();
        // All open prefixes and the collector are dry now (never refill halfway through taking a recipe).
        for(int k:chosen)if(!p.ready[k]&&remaining[k]>0){
            const int v=row(k),l=p.left(k);
            p.edge(v,l,highway(k),l);p.pour(v,l,k);p.ready[k]=p.q;
        }
    }
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops);
}
} // namespace strip48
#include <fstream>
#include <memory>
#include <ctime>
namespace residue48 {
using namespace std;
using dose48::Plate;
using dose48::C;
struct Budget{
    int need=0,ops=0,active=0,first=0,refills=0;
};
static int ceil_by(int u,int q){return (u+q-1)/q;}
static Budget budget(const vector<int>& amounts,int q,int h,int mixed){
    Budget out;out.need=h-mixed;out.ops=2*(h-mixed)+(2*q+1)*mixed;
    for(int v:amounts)if(v){
        const int ref=ceil_by(v,q)-1;
        out.need+=2+ref;out.ops+=q+2+(2*q+1)*ref;++out.active;out.first+=2;out.refills+=ref;
    }
    return out;
}
static int channel_turns(int v,int q){
    return v>0?q+2+(2*q+1)*(ceil_by(v,q)-1):0;
}
static int channel_pours(int v,int q){
    return v>0?ceil_by(v,q)+1:0;
}
static double dist(const C& a,const C& b){
    double d=0.;
    for(int j=0;j<3;++j){const double v=a[j]-b[j];d+=v*v;}
    return sqrt(d);
}
struct Check {
    vector<int> amounts;
    vector<double> error;
    int mixed=0;
    double E=0.;
    Budget b;
    long long score=0;
};
static Check inspect(const Plate& p){
    assert(int(p.recipes.size())==p.H&&p.q>=2&&p.q<=10);
    Check a;a.amounts.assign(p.K,0);a.error.resize(p.H);
    for(int i=0;i<p.H;++i){
        auto r=p.recipes[i];C x{};
        if(r[0]==255){assert(r[1]<p.K);x=p.tube[r[1]];}
        else{
            ++a.mixed;
            vector<int> t(p.K);
            for(int j=0;j<p.q;++j){
                assert(r[j]<p.K);
                ++t[r[j]];
                for(int k=0;k<3;++k)x[k]+=p.tube[r[j]][k]/p.q;
            }
            for(int k=0;k<p.K;++k){
                const int ready=p.q-a.amounts[k]%p.q;
                assert(t[k]<=ready);
                a.amounts[k]+=t[k];
            }
        }
        a.error[i]=dist(x,p.target[i]);a.E+=a.error[i];
    }
    a.b=budget(a.amounts,p.q,p.H,a.mixed);
    assert(a.b.need>=p.H&&a.b.ops<=p.T);
    a.score=1+1LL*p.D*(a.b.need-p.H)+llround(1e4*a.E);
    return a;
}
struct Term{int at,s,old_a;array<double,11> e;};
struct Trace{uint8_t from=255,x=255;};
struct Cache {
    struct Step {std::array<uint8_t,11> next{};uint8_t first=0,last=0;};
    const int q;std::vector<Step> list;
    explicit Cache(int Q):q(Q),list(Q*(Q+1)*(4*Q)) {
        for(int mod=0;mod<q;++mod)for(int s=0;s<=q;++s)for(int at=0;at<4*q;++at){
            const int flags=at/q,ra=at%q,rb=(mod+q-ra)%q;
            auto& b=list[(mod*(q+1)+s)*(4*q)+at];
            b.first=max(0,s-(q-rb));b.last=min(s,q-ra)+1;
            if(b.first>b.last)b.first=b.last;
            for(int x=b.first;x<b.last;++x){
                const int y=s-x,flag=flags|(x>0?1:0)|(y>0?2:0);
                b.next[x]=(ra+x)%q+flag*q;
            }
        }
    }
    const Step* begin(int mod,int s)const{return &list[(mod*(q+1)+s)*(4*q)];}
};
static const Cache& transitions(int q){
    static std::array<std::unique_ptr<const Cache>,11> caches;
    if(!caches[q])caches[q]=std::make_unique<const Cache>(q);
    return *caches[q];
}
struct Pick {
    vector<Term> terms;
    vector<int> take;
    long long cost=LLONG_MAX;
    double error=DBL_MAX;
    int pours=0,ops=0,arcs=0,merged=0,pruned_lanes=0,terminal=0,bound_reject=0;
};
static Pick optimize(const Plate& p,const Check& base,int a,int b,bool errors_only=false,bool speed=false,bool cutoff=false){
    Pick out;const int q=p.q;
    double inert=0;
    int sum=0;
    for(int i=0;i<p.H;++i){
        const auto& old=p.recipes[i];
        if(old[0]==255){inert+=base.error[i];continue;}
        int s=0,old_a=0;C other{};
        for(int j=0;j<q;++j){
            const int v=old[j];
            if(v==a||v==b){++s;old_a+=v==a;}
            else if(!speed)for(int k=0;k<3;++k)other[k]+=p.tube[v][k]/q;
        }
        if(!s){inert+=base.error[i];continue;}
        if(speed)for(int j=0;j<q;++j){
            const int v=old[j];if(v==a||v==b)continue;
            for(int k=0;k<3;++k)other[k]+=p.tube[v][k]/q;
        }
        Term now{i,s,old_a,{}};
        for(int x=0;x<=s;++x){
            C c=other;
            for(int k=0;k<3;++k)c[k]+=(p.tube[a][k]*x+p.tube[b][k]*(s-x))/q;
            now.e[x]=dist(c,p.target[i]);
        }
        out.terms.push_back(now);sum+=s;
    }
    if(out.terms.empty()){
        out.cost=base.score;out.error=base.E;out.ops=base.b.ops;out.pours=base.b.need;
        return out;
    }
    const int past_pours=base.b.need-channel_pours(base.amounts[a],q)-channel_pours(base.amounts[b],q);
    const int past_ops=base.b.ops-channel_turns(base.amounts[a],q)-channel_turns(base.amounts[b],q);
    cutoff &= !errors_only;
    const int m=out.terms.size();
    vector<array<double,3>> suffix;
    vector<array<uint16_t,2>> safe;
    const double other_price=1+1LL*p.D*(past_pours+ceil_by(sum,q)-p.H);
    if(cutoff){
        suffix.resize(m+1);
        safe.resize(m+1);
        safe[m][0]=safe[m][1]=(1U<<q)-1;
        for(int i=m;i--;){
            const auto& t=out.terms[i];
            double minerr=DBL_MAX;
            for(int x=0;x<=t.s;++x)minerr=min(minerr,t.e[x]);
            suffix[i][0]=suffix[i+1][0]+minerr;
            suffix[i][1]=suffix[i+1][1]+t.e[t.s];
            suffix[i][2]=suffix[i+1][2]+t.e[0];
            for(int v=0;v<2;++v)for(int r=0;r<q;++r){
                if(r+t.s>q)continue;
                if((safe[i+1][v]>>((r+t.s)%q))&1)
                    safe[i][v]|=1U<<r;
            }
        }
    }
    constexpr int capacity=40;
    array<double,capacity> current,next;
    vector<array<Trace,capacity>> history(out.terms.size());
    current.fill(DBL_MAX);current[0]=0;
    int total=0;
    const Cache* cache=speed?&transitions(q):nullptr;
    for(int layer=0;layer<int(out.terms.size());++layer){
        const auto& term=out.terms[layer];
        next.fill(DBL_MAX);
        const auto canBeat=[&](int at){
            if(!cutoff)return true;
            const int flags=at/q,ra=at%q;
            double lb=suffix[layer][0]*1e4+2*p.D;
            // A one-color suffix has fixed choices. Check whether staying
            // with one active color until the end is physically possible.
            if(!(flags&2)&&((safe[layer][0]>>ra)&1))
                lb=min(lb,suffix[layer][1]*1e4+p.D);
            if(!(flags&1)){
                const int rb=(total%q+q-ra)%q;
                if((safe[layer][1]>>rb)&1)
                    lb=min(lb,suffix[layer][2]*1e4+p.D);
            }
            const double lower=other_price+lb+(inert+current[at])*1e4;
            const bool ok=lower<=base.score+.50001;
            out.bound_reject+=!ok;
            return ok;
        };
        if(cache){
            const auto table=cache->begin(total%q,term.s);
            for(int at=0;at<4*q;++at)if(current[at]!=DBL_MAX&&canBeat(at)){
                const auto& step=table[at];
                out.pruned_lanes+=term.s+1-(step.last-step.first);
                for(int x=step.first;x<step.last;++x){
                    const auto dest=step.next[x];const double value=current[at]+term.e[x];
                    out.merged+=next[dest]!=DBL_MAX;++out.arcs;
                    if(value>=next[dest])continue;
                    next[dest]=value;history[layer][dest]={uint8_t(at),uint8_t(x)};
                }
            }
        }else for(int at=0;at<4*q;++at)if(current[at]!=DBL_MAX&&canBeat(at)){
            const int flags=at/q,ra=at%q,rb=(total%q+q-ra)%q;
            for(int x=0;x<=term.s;++x){
                const int y=term.s-x;
                if(x>q-ra||y>q-rb){++out.pruned_lanes;continue;}
                const int mask=flags|(x>0?1:0)|(y>0?2:0);
                const int there=(ra+x)%q+mask*q;
                const double value=current[at]+term.e[x];
                out.merged+=next[there]!=DBL_MAX;
                ++out.arcs;
                if(value>=next[there])continue;
                next[there]=value;history[layer][there]={uint8_t(at),uint8_t(x)};
            }
        }
        current=next;total+=term.s;
    }
    assert(total==sum);
    int last=-1;
    for(int t=0;t<4*q;++t)if(current[t]!=DBL_MAX){
        const int ra=t%q,rb=(total%q+q-ra)%q,flag=t/q;
        const int ca=(q-ra)%q,cb=(q-rb)%q;
        const int active=popcount(unsigned(flag));
        assert((total+ca+cb)%q==0);
        const int ceil_sum=(total+ca+cb)/q;
        const int extra=ceil_sum-active;
        assert(extra>=0);
        const int op=past_ops+(q+2)*active+(2*q+1)*extra;
        if(op>p.T)continue;
        const int pours=past_pours+active+ceil_sum;
        const double err=inert+current[t];
        const long long cost=1+1LL*p.D*(pours-p.H)+llround(1e4*err);
        ++out.terminal;
        const bool merit=last==-1||(errors_only?
               tuple{err,cost,op}<tuple{out.error,out.cost,out.ops}:
               tuple{cost,op,err}<tuple{out.cost,out.ops,out.error});
        if(merit){last=t;out.ops=op;out.pours=pours;out.cost=cost;out.error=err;}
    }
    assert(last>=0&&(!errors_only?out.cost<=base.score:out.error<=base.E+1e-10));
    out.take.resize(out.terms.size());
    for(int i=int(out.terms.size())-1;i>=0;--i){
        auto t=history[i][last];assert(t.from!=255&&t.x<=out.terms[i].s);
        out.take[i]=t.x;last=t.from;
    }
    assert(last==0);
    return out;
}
static void apply(Plate& p,const Pick&pck,int a,int b){
    for(int i=0;i<int(pck.terms.size());++i){
        const auto& t=pck.terms[i];
        const auto take=pck.take[i];
        if(t.old_a==take)continue;
        auto& r=p.recipes[t.at];
        int s=0;
        for(int j=0;j<p.q;++j)if(r[j]!=a&&r[j]!=b)r[s++]=r[j];
        for(int j=0;j<take;++j)r[s++]=uint8_t(a);
        for(int j=0;j<t.s-take;++j)r[s++]=uint8_t(b);
        assert(s==p.q);
        sort(r.begin(),r.begin()+p.q);
    }
}
struct Metric {
    int pairs=0, accepted=0, actions=0, paidSaved=0,maxDelta=0, errors_go_up=0;
    long long arcs=0, merged=0, rejected=0, floor_rejected=0;
};
static Check polish(Plate& p,bool errors_only,Metric&m,bool fast=false,bool bound=false,dose48::Clock::time_point stop=dose48::Clock::time_point::max()){
    auto now=inspect(p);
    vector<tuple<int,double,int,int>> pairs;
    for(int a=0;a<p.K;++a)for(int b=a+1;b<p.K;++b){
        if(now.amounts[a]+now.amounts[b]==0)continue;
        int r=(p.q-now.amounts[a]%p.q)%p.q+(p.q-now.amounts[b]%p.q)%p.q;
        pairs.emplace_back(-r,dist(p.tube[a],p.tube[b]),a,b);
    }
    sort(pairs.begin(),pairs.end());
    for(auto [_,d,a,b]:pairs){
        if(dose48::Clock::now()>=stop)break;
        ++m.pairs;
        auto best=optimize(p,now,a,b,errors_only,fast,bound);
        m.arcs+=best.arcs;m.merged+=best.merged;m.rejected+=best.pruned_lanes;m.floor_rejected+=best.bound_reject;
        if(tuple{best.cost,best.ops}>=tuple{now.score,now.b.ops})continue;
        int touches=0;for(int i=0;i<int(best.take.size());++i)touches+=best.terms[i].old_a!=best.take[i];
        if(!touches)continue;
        apply(p,best,a,b);
        auto next=inspect(p);
        assert(next.b.ops==best.ops&&next.b.need==best.pours&&abs(next.E-best.error)<1e-9);
        assert(next.score==best.cost&&next.score<=now.score);
        m.actions+=touches;m.paidSaved+=now.b.need-next.b.need;
        m.errors_go_up+=next.E>now.E+1e-12; ++m.accepted;
        now=move(next);
    }
    p.ops.clear();p.pours=0;p.used=0;p.count=now.amounts;
    p.emit();
    assert(p.pours==now.b.need&&int(p.ops.size())==now.b.ops&&p.used==now.b.active);
    return now;
}
static void emit(const Plate& p,const Check& c,const string& out,const string& arm){
    ofstream file(out+"."+arm+".out");assert(file);
    auto* old=cout.rdbuf(file.rdbuf());p.print();cout.rdbuf(old);
    cout<<setprecision(12)<<"result "<<arm<<' '<<c.score<<' '<<c.b.need<<' '<<c.b.ops<<' '<<c.b.active<<' '<<c.mixed<<' '<<c.E<<'\n';
}
}

#ifndef AHC048_ARM
#define AHC048_ARM 17
#endif
#ifndef AHC048_UNIT
#include <bit>
static void trace_add(uint64_t& h,uint64_t v) {
    h^=v+0x9e3779b97f4a7c15ULL+((h<<6)|(h>>58));h*=0x100000001b3ULL;
}
static uint64_t trace_plan(const split_reserve::Plan& p){
    uint64_t x=0x21e2ba9321842ULL;
    trace_add(x,p.cells);trace_add(x,p.pours);trace_add(x,p.absolute);
    for(auto [op,a,b,k]:p.events){
        trace_add(x,unsigned(op));trace_add(x,unsigned(a));trace_add(x,unsigned(b));trace_add(x,unsigned(k));
    }
    return x;
}
static void print_integer(std::ostream& out,int n,const split_reserve::Plan& p) {
    const int bin=n/p.cells;
    for(int i=0;i<n;++i)for(int j=0;j<n-1;++j)
        out<<((j+1)%p.cells==0||j+1>=p.cells*bin)<<(j+2==n?'\n':' ');
    for(int i=0;i<n-1;++i)for(int j=0;j<n;++j)
        out<<1<<(j+1==n?'\n':' ');
    for(auto [op,a,b,k]:p.events) {
        out<<op<<' '<<a/n<<' '<<a%n;
        if(op==1)out<<' '<<k;
        if(op==4)out<<' '<<b/n<<' '<<b%n;
        out<<'\n';
    }
}
// Four fixed pigment types; official generator uses integer coordinates / 100000.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>

namespace tetra48 {
using I=std::int64_t;
using V=std::array<I,3>;
using W=std::array<int,4>;
inline constexpr I INF=std::numeric_limits<I>::max();
struct Input { int q; W cap; std::array<V,4> tube; V goal; };
struct Answer {
    I error=INF;W weight{};
    friend bool operator==(const Answer&,const Answer&)=default;
    bool feasible()const{return error<INF;}
};
struct Count { std::uint64_t pairs=0, evaluations=0, flat=0, boundaries=0, bisectors=0; };
inline I dot(const V& a,const V& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline V sub(const V& a,const V& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V addmul(const V& a,const V& b,I t){return {a[0]+b[0]*t,a[1]+b[1]*t,a[2]+b[2]*t};}
inline V scale(const V& a,I t){return {a[0]*t,a[1]*t,a[2]*t};}
inline I error(const Input& p,const W& w){
    const V d=scale(p.goal,-p.q);
    const V r=addmul(addmul(addmul(addmul(d,p.tube[0],w[0]),p.tube[1],w[1]),p.tube[2],w[2]),p.tube[3],w[3]);
    return dot(r,r);
}
inline bool legal(const Input& p,const W& u){
    int total=0;
    for(int i=0;i<4;++i){if(u[i]<0||u[i]>p.cap[i])return false;total+=u[i];}
    return p.q==total;
}
inline bool feasible_instance(const Input& p){
    assert(1<=p.q&&p.q<=120);
    for(int i:p.cap)assert(0<=i&&i<=p.q);
    for(const auto& c:p.tube)for(auto z:c)assert(0<=z&&z<=1'000'000);
    for(auto z:p.goal)assert(0<=z&&z<=1'000'000);
    return p.cap[0]+p.cap[1]+p.cap[2]+p.cap[3]>=p.q;
}
/// Independent enumeration in the exact legacy sorted-token order.
/// Same mixture-color/distance ties choose the sorted tube-index string that is first.
inline Answer exhaustive(const Input& p,Count* c=nullptr){
    if(!feasible_instance(p))return {};
    Answer r;
    for(int a=p.cap[0];a>=0;--a)
        for(int b=std::min(p.q-a,p.cap[1]);b>=0;--b)
            for(int x=std::min(p.q-a-b,p.cap[2]);x>=0;--x){
                const int y=p.q-a-b-x;
                if(y>p.cap[3])break;
                const W w={a,b,x,y};const I e=error(p,w);
                if(c)++c->evaluations;
                if(e<r.error){r.error=e;r.weight=w;}
            }
    return r;
}
/// Number of feasible outer pairs for this choice of enumerated coordinates.
/// It uses a closed-form count and does not enumerate the other two.
inline I pair_volume(int q,int a,int b,int other){
    const auto unbounded=[](I x)->I{return x<0?0:(x+1)*(x+2)/2;};
    const auto count=[&](I x)->I{
        return unbounded(x)-unbounded(x-a-1)-unbounded(x-b-1)+unbounded(x-a-b-2);
    };
    return count(q)-count(q-other-1);
}
inline std::array<int,4> order(const Input& p,bool adaptive){
    std::array<int,4> choice{0,1,2,3};
    if(!adaptive)return choice;
    I smallest=INF;
    for(int i=0;i<4;++i)for(int j=i+1;j<4;++j){
        const auto v=pair_volume(p.q,p.cap[i],p.cap[j],p.cap[0]+p.cap[1]+p.cap[2]+p.cap[3]-p.cap[i]-p.cap[j]);
        if(v<smallest){
            smallest=v;choice[0]=i;choice[1]=j;
            for(int x=0,id=2;x<4;++x)if(x!=i&&x!=j)choice[id++]=x;
        }
    }
    return choice;
}
/// Fix the first two counts; minimize the one remaining integer coordinate.
/// The optimized arm selects exactly one representative of any tie.
template<bool Adaptive,bool OneEval>
inline Answer nearest(const Input& p,Count* c=nullptr){
    if(!feasible_instance(p))return {};
    auto [i,j,k,l]=order(p,Adaptive);assert(k<l);
    const auto a=sub(p.tube[i],p.tube[l]),b=sub(p.tube[j],p.tube[l]),u=sub(p.tube[k],p.tube[l]);
    const auto r=scale(sub(p.tube[l],p.goal),p.q);
    const I A=dot(u,u),db=dot(b,u);
    const int cap0=p.cap[i],cap1=p.cap[j],cap2=p.cap[k],cap3=p.cap[l];
    const int lo=std::max(0,p.q-cap1-cap2-cap3),hi=cap0;
    Answer res;
    for(int x=lo;x<=hi;++x){
        const int total=p.q-x,bl=std::max(0,total-cap2-cap3),bh=std::min(total,cap1);
        const auto dx=addmul(r,a,x);
        auto d=addmul(dx,b,bl);I n=-dot(d,u);
        for(int y=bl;y<=bh;++y,d=addmul(d,b,1),n-=db){
            if(c)++c->pairs;
            const int left=std::max(0,total-y-cap3),right=std::min(total-y,cap2);
            auto offer=[&](int step){
                const auto residual=addmul(d,u,step);
                const I z=dot(residual,residual);
                W w{};w[i]=x;w[j]=y;w[k]=step;w[l]=total-y-step;
                if(c)++c->evaluations;
                if(z<res.error||(z==res.error&&w>res.weight))res={z,w};
            };
            if(A==0){if(c)++c->flat;offer(right);continue;}
            if(n<=I(left)*A){if(c)++c->boundaries;offer(left);continue;}
            if(n>=I(right)*A){if(c)++c->boundaries;offer(right);continue;}
            // Inside the integer interval, n >= 0 and exact floor division is safe.
            const int below=int(n/A);
            const auto mod=n-I(below)*A;
            if(c&&mod*2==A)++c->bisectors;
            if constexpr(OneEval){offer(below+int(mod*2>=A));}
            else{offer(below);if(mod)offer(below+1);}
        }
    }
    return res;
}
} // namespace tetra48


namespace pathdose48 {
using namespace std;
struct Layout {
    int n=0,spine=0;
    vector<vector<int>> paths;
};
/// Independent colored paths, joined only through a port at the first cell.
/// Every other grid adjacency may remain a wall, even on folded paths.
static Layout path_layout(int n,int k,int q,int spine) {
    assert(0<=spine&&spine<n&&q>0);
    Layout b{n,spine,{}};
    for(auto [dir,w]:array<pair<int,int>,2>{{{-1,spine},{1,n-1-spine}}}){
        if(!w)continue;
        const int height=(q+w-1)/w;
        for(int r=0;r+height<=n&&int(b.paths.size())<k;r+=height){
            vector<int> p;p.reserve(q);
            for(int a=0;a<q;++a){
                const int dr=a/w,j=a%w;
                const int col=spine+dir*(1+((dr&1)?w-1-j:j));
                p.push_back((r+dr)*n+col);
            }
            b.paths.push_back(move(p));
        }
    }
    return b;
}
static Layout choose_layout(int n,int k,int q) {
    Layout a{n,0,{}};
    for(int c=0;c<n;++c){
        auto b=path_layout(n,k,q,c);
        if(b.paths.size()>a.paths.size())a=move(b);
        if(int(a.paths.size())==k)break;
    }
    return a;
}
template<class Plate>
void emit(Plate& p,const strip48::Size& s,const Layout& g){
    const int n=p.N,q=p.q;
    assert(g.n==p.N&&int(g.paths.size())==p.K);
    p.horiz.assign(n,vector<int>(n-1,1));p.vert.assign(n-1,vector<int>(n,1));
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;p.count=s.units;
    p.ready.assign(p.K,q);p.awake.assign(p.K,false);
    for(int r=0;r+1<n;++r)p.vert[r][g.spine]=0;
    const auto open=[&](int a,int b){
        int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        (r==x?p.horiz[r][min(c,y)]:p.vert[min(r,x)][c])=0;
    };
    const auto edge=[&](int a,int b){
        int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        p.edge(r,c,x,y);
    };
    const auto inlet=[&](int a){return a/n*n+g.spine;};
    const auto pour_in=[&](int a,int k){p.pour(a/n,a%n,k);};
    const auto serve=[&](){p.ops.push_back({2,0,g.spine,0,0});};
    vector<bool> all(n*n,false);
    for(int k=0;k<p.K;++k)if(s.units[k]){
        ++p.used;
        const auto& row=g.paths[k];
        assert(int(row.size())==q&&abs(row[0]%n-g.spine)==1);
        for(int j=0;j<q;++j){
            int u=row[j];assert(u>=0&&u<n*n&&u%n!=g.spine&&!all[u]);all[u]=true;
            if(j)open(row[j-1],u);
        }
    }
    vector<int> remaining=s.units,used_now(p.K),chosen;chosen.reserve(min(q,p.K));
    for(int t=0;t<p.H;++t){
        const auto& recipe=p.recipes[t];
        if(recipe[0]==255){p.pour(0,g.spine,recipe[1]);serve();continue;}
        chosen.clear();
        for(int j=0;j<q;++j){int k=recipe[j];if(!used_now[k]++)chosen.push_back(k);}
        for(int k:chosen){
            const auto& row=g.paths[k];
            const int first=q-p.ready[k],last=first+used_now[k]-1;
            assert(0<=first&&last<q);
            if(!p.awake[k]){
                assert(first==0);p.awake[k]=true;
                pour_in(row[0],k);
            }
            if(last+1<q)edge(row[last],row[last+1]);
            edge(first?row[first-1]:inlet(row[0]),row[first]);
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        serve();
        for(int k:chosen)if(!p.ready[k]&&remaining[k]>0){
            const int a=g.paths[k][0];edge(a,inlet(a));pour_in(a,k);p.ready[k]=q;
        }
    }
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops);
}
} // namespace pathdose48

// https://github.com/tokotoko7777/ahc-workspace

namespace path_cross48 {
using namespace std;
struct Request {
    int pure=-1;
    vector<int> k;
};
struct Size {
    vector<int> units;
    int ops=0,pours=0,mixed=0,isolated=0,positive=0,wraps=0,chunks=0,
        depletions=0,leftover=0,detaches=0,cuts=0,opens=0;
};
static Size size_of(int q,int K,const vector<Request>& req){
    assert(q>0&&K>0);
    Size a;a.units.assign(K,0);
    for(const auto& r:req){
        if(r.pure>=0){
            assert(r.pure<K&&all_of(r.k.begin(),r.k.end(),[](int z){return z==0;}));++a.pours;continue;
        }
        assert(int(r.k.size())==K&&accumulate(r.k.begin(),r.k.end(),0)==q);
        ++a.mixed;
        for(int c=0;c<K;++c)if(r.k[c]){
            assert(0<r.k[c]&&r.k[c]<=q);
            ++a.positive;
            a.wraps+=r.k[c]>q-a.units[c]%q;
            a.units[c]+=r.k[c];
        }
    }
    for(int c=0;c<K;++c)if(a.units[c]){
        ++a.isolated;
        const auto b=ahc::batch_usage(q,a.units[c]);
        a.pours+=int(b.fills);a.depletions+=int(b.depleted);
        a.leftover+=q*int(b.fills)-a.units[c];a.detaches+=int(b.fills)-1;
    }
    a.chunks=a.positive+a.wraps;
    a.opens=a.chunks;a.cuts=a.chunks-a.depletions;
    a.ops=int(req.size())+a.pours+a.opens+a.cuts+a.detaches;
    assert(a.leftover==q*(a.pours-int(req.size())));
    return a;
}
template<class Plate>
void emit(Plate& p,const Size& s,const pathdose48::Layout& layout,const vector<Request>& requests){
    const int n=p.N,q=p.q,K=p.K;
    assert(layout.n==n&&int(layout.paths.size())==2*K&&int(requests.size())==p.H&&s.ops<=p.T);
    p.horiz.assign(n,vector<int>(n-1,1));p.vert.assign(n-1,vector<int>(n,1));
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;
    for(int r=0;r+1<n;++r)p.vert[r][layout.spine]=0;
    const auto open=[&](int a,int b){
        const int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        (r==x?p.horiz[r][min(c,y)]:p.vert[min(r,x)][c])=0;
    };
    const auto edge=[&](int a,int b){
        const int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        p.edge(r,c,x,y);
    };
    const auto inlet=[&](int a){return a/n*n+layout.spine;};
    vector<bool> cells(n*n,false),active(2*K,false),pending(2*K,false);
    for(int b=0;b<2*K;++b)if(s.units[b/2]){
        ++p.used;
        const auto& lane=layout.paths[b];
        assert(int(lane.size())==q&&abs(lane[0]%n-layout.spine)==1);
        for(int j=0;j<q;++j){
            const int u=lane[j];
            assert(0<=u&&u<n*n&&u%n!=layout.spine&&!cells[u]);cells[u]=true;
            if(j)open(lane[j-1],u);
        }
    }
    vector<int> ready(2*K),side(K),remaining=s.units,exhausted;
    int wraps=0,detach=0,openings=0,cuts=0;
    for(const auto& r:requests){
        assert(exhausted.empty());
        if(r.pure>=0){
            p.pour(0,layout.spine,r.pure);p.ops.push_back({2,0,layout.spine,0,0});continue;
        }
        for(int c=0;c<K;++c)if(r.k[c]){
            int k=r.k[c],chunks=0;
            while(k){
                ++chunks;
                const int index=2*c+side[c];
                auto& z=ready[index];const auto& lane=layout.paths[index];
                assert(!pending[index]);
                if(!z){
                    assert(!active[index]);z=q;
                    p.pour(lane[0]/n,lane[0]%n,c);
                }
                const int first=q-z,take=min(z,k),last=first+take-1;
                assert(0<=first&&first<=last&&last<q&&active[index]==(first>0));
                if(last+1<q)edge(lane[last],lane[last+1]),++cuts;
                edge(first?lane[first-1]:inlet(lane[0]),lane[first]);++openings;
                active[index]=true;k-=take;z-=take;remaining[c]-=take;
                assert(remaining[c]>=0);
                if(!z){
                    side[c]^=1;
                    if(remaining[c]){exhausted.push_back(index);pending[index]=true;}
                }
            }
            assert(chunks==1||chunks==2);wraps+=chunks==2;
        }
        p.ops.push_back({2,0,layout.spine,0,0});
        for(int index:exhausted){
            // Before serving this lane is *not dry*: its former prefix shares the mix.
            // It is safe to detach only now.
            assert(ready[index]==0&&active[index]&&pending[index]);
            const int v=layout.paths[index][0];
            edge(v,inlet(v));++detach;active[index]=pending[index]=false;
        }
        exhausted.clear();
    }
    assert(all_of(remaining.begin(),remaining.end(),[](int x){return x==0;}));
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops&&wraps==s.wraps&&detach==s.detaches&&openings==s.opens&&cuts==s.cuts);
}
} // namespace path_cross48

namespace k4dual48 {
using namespace std;
using tetra48::I;using tetra48::V;
using Clock=chrono::steady_clock;
struct Plan{
    int N=20,K=4,H=1000,T=0,D=0,q=19,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void print(ostream& out)const{
        for(const auto& v:horiz)for(int i=0;i<int(v.size());++i)out<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(const auto& v:vert)for(int i=0;i<int(v.size());++i)out<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(auto [op,r,c,y,x]:ops){
            out<<op<<' '<<r<<' '<<c;
            if(op==1)out<<' '<<y;
            if(op==4)out<<' '<<y<<' '<<x;
            out<<'\n';
        }
    }
};
struct Pick{
    long long score=LLONG_MAX,us=0;
    int done=0,wraps=0,walls=0;
    Plan p;
};
struct Build{
    bool eligible=false;
    Pick q19,q38;
    long long prep_us=0,total_us=0;
};
static long long usec(Clock::time_point t,Clock::time_point e) {
    return chrono::duration_cast<chrono::microseconds>(e-t).count();
}
constexpr int sufficient(int h,int k){
    // U chunks <= (K+1)m; the terminal phase term 2b-g-a <= K.
    return 2*h+2*(k+1)*h+k;
}
template<class Solver>
Build construct(const Solver& s,Clock::time_point start,bool force){
    Build b;
    if(s.k!=4||s.t<sufficient(s.h,s.k))return b;
    const auto begin=Clock::now();
    b.eligible=true;
    assert(s.n==20&&s.h==1000);
    vector<V> goals(s.h);
    array<V,4> tube;
    const auto cv=[](const auto& x){
        return V{llround(x[0]*100000),llround(x[1]*100000),llround(x[2]*100000)};
    };
    for(int c=0;c<4;++c)tube[c]=cv(s.tube[c]);
    for(int i=0;i<s.h;++i)goals[i]=cv(s.target[i]);
    vector<pair<I,int>> direct(s.h,{LLONG_MAX,0});
    for(int i=0;i<s.h;++i)
        for(int c=0;c<4;++c){
            const auto r=tetra48::sub(tube[c],goals[i]);
            const auto e=tetra48::dot(r,r);
            if(e<direct[i].first)direct[i]={e,c};
        }
    const auto prepared=Clock::now();b.prep_us=usec(begin,prepared);
    const auto plan=[&](int q,Clock::time_point cutoff){
        const auto now=Clock::now();Pick ans;
        vector<path_cross48::Request> w;w.reserve(s.h);
        long double err=0;
        for(int i=0;i<s.h;++i){
            if(!(i&15)&&!force&&Clock::now()+chrono::milliseconds(4)>=cutoff)break;
            const auto a=tetra48::nearest<true,true>({q,{q,q,q,q},tube,goals[i]});
            assert(a.feasible()&&a.error<=direct[i].first*q*q);
            const bool improved=a.error<direct[i].first*q*q;
            if(improved)w.push_back({-1,{a.weight.begin(),a.weight.end()}});
            else w.push_back({direct[i].second,vector<int>(4,0)});
            err+=sqrtl(a.error);
        }
        ans.done=int(w.size());
        if(ans.done==s.h&&(force||Clock::now()+chrono::milliseconds(2)<cutoff)){
            auto& p=ans.p;
            p.N=s.n;p.K=s.k;p.H=s.h;p.T=s.t;p.D=s.d;p.q=q;
            const auto g=pathdose48::choose_layout(p.N,2*p.K,p.q);
            assert(int(g.paths.size())==2*p.K);
            const auto z=path_cross48::size_of(p.q,p.K,w);
            assert(z.ops<=sufficient(p.H,p.K)&&z.ops<=p.T);
            path_cross48::emit(p,z,g,w);
            ans.walls=z.ops-p.H-z.pours;ans.wraps=z.wraps;
            if(force||Clock::now()<=cutoff)
                ans.score=1+I(p.D)*(z.pours-p.H)+llround(1e4L*err/(q*1e5L));
        }
        ans.us=usec(now,Clock::now());return ans;
    };
    b.q19=plan(19,start+chrono::milliseconds(29));
    b.q38=plan(38,start+chrono::milliseconds(80));
    b.total_us=usec(begin,Clock::now());return b;
}
} // namespace k4dual48

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>

namespace exact5grid {
using I=long long;
using B=__int128_t;
using V=std::array<I,3>;
using T=std::array<V,5>;
using W=std::array<int,5>;
struct Ans{
    I err=std::numeric_limits<I>::max();
    W w{};
    friend bool operator==(const Ans&,const Ans&)=default;
};
struct Counts{
    uint64_t pairs=0,plane_drop=0,plane_zero=0,plane_saved=0,inner=0,interval_tests=0,interval_empty=0,interval_saved=0,seeded=0;
    Counts& operator+=(const Counts& a) {
        pairs+=a.pairs; plane_drop+=a.plane_drop; plane_zero+=a.plane_zero; plane_saved+=a.plane_saved;
        inner+=a.inner; interval_tests+=a.interval_tests; interval_empty+=a.interval_empty; interval_saved+=a.interval_saved; seeded+=a.seeded;
        return *this;
    }
};
inline I dot(const V& a,const V& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline B dotB(const V& a,const V& b){return B(a[0])*b[0]+B(a[1])*b[1]+B(a[2])*b[2];}
inline V sub(const V& a,const V& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V mul(const V& a,I z){return {a[0]*z,a[1]*z,a[2]*z};}
inline V addmul(const V& a,const V& b,I z){return {a[0]+b[0]*z,a[1]+b[1]*z,a[2]+b[2]*z};}
inline V cross(const V& a,const V& b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline void offer(Ans& r,I err,const W& w){if(err<r.err||(err==r.err&&w>r.w))r={err,w};}
inline I score(const T& t,const V& g,int q,const W& w){
    V r=mul(g,-q);
    int s=0;
    for(int i=0;i<5;++i){assert(w[i]>=0);r=addmul(r,t[i],w[i]);s+=w[i];}
    assert(s==q);return dot(r,r);
}
struct Pairing {
    int i,j,k,l,m; // outer i,j; z=k; exact one-dimensional coordinate l, complement m; l<m.
    V a,b,c,u,n,cu;
    I A,ad,bd,DC;
    B norm,cz;
    long double priority;
};
inline Pairing prep(const T& t,int i,int j) {
    std::array<int,3> other{};for(int x=0,h=0;x<5;++x)if(x!=i&&x!=j)other[h++]=x;
    auto [k,l,m]=other;
    V a=sub(t[i],t[m]),b=sub(t[j],t[m]),c=sub(t[k],t[m]),u=sub(t[l],t[m]),n=cross(c,u),cu=n;
    const I ad=dot(n,a),bd=dot(n,b);
    const B norm=dotB(n,n);
    long double p=norm>0?(static_cast<long double>(ad)*ad+static_cast<long double>(bd)*bd-static_cast<long double>(ad)*bd)/static_cast<long double>(norm):-1;
    return {i,j,k,l,m,a,b,c,u,n,cu,dot(u,u),ad,bd,dot(c,u),norm,dotB(cu,cu),p};
}
struct Bank {
    T tubes;
    Pairing fixed,adaptive;
    explicit Bank(T t):tubes(t),fixed(prep(t,0,1)),adaptive(fixed) {
        for(int i=0;i<5;++i)for(int j=i+1;j<5;++j){
            const auto x=prep(t,i,j);
            if(x.priority>adaptive.priority)adaptive=x;
        }
    }
};
inline Ans init(const Bank& t,const V& g,int q) {
    Ans r;
    for(int i=0;i<5;++i){
        W w{};w[i]=q;const V d=mul(sub(t.tubes[i],g),q);offer(r,dot(d,d),w);
    }
    return r;
}
template<class X>
inline int round_clamp(X n,X d,int max) {
    assert(d>0&&max>=0);
    if(n<=0)return 0;
    if(n>=d*max)return max;
    return int(n/d+(2*(n%d)>=d));
}
// Arm0 plain; 1 exact plane fixed outer indices; 2 exact plane adaptive;
// 3 arm2 + q/2 warm incumbent; 4 arm3 + independent, exact line-distance interval at q38.
template<int Arm,bool Track=false>
Ans exact(const Bank& t,const V& g,int q,Counts& z,const Ans* warm=nullptr){
    static_assert(0<=Arm&&Arm<=4);
    assert(1<=q&&q<=38);
    const Pairing& h=Arm<=1?t.fixed:t.adaptive;
    const V d=mul(sub(t.tubes[h.m],g),q);
    I nd=dot(h.n,d),d0=dot(d,h.u);
    Ans best=init(t,g,q);
    if constexpr(Arm>=3)if(warm){
        assert(q%2==0&&warm->err!=std::numeric_limits<I>::max());
        W w=warm->w;for(int& s:w)s*=2;
        const I e=4*warm->err;
        assert(score(t.tubes,g,q,w)==e);
        if constexpr(Track)z.seeded+=e<best.err;
        offer(best,e,w);
    }
    const I ud_a=dot(h.a,h.u),ud_b=dot(h.b,h.u);
    for(int x=0;x<=q;++x,nd+=h.ad,d0+=ud_a){
        const V ax=addmul(d,h.a,x);
        I dy=nd,ey=d0;
        for(int y=0;y<=q-x;++y,dy+=h.bd,ey+=ud_b){
            const int m=q-x-y;
            if constexpr(Track){++z.pairs;z.plane_zero+=h.norm==0;}
            if constexpr(Arm>=1){
                // If n=0 the inequality is false and no subtree is removed.
                if(h.norm>0&&B(dy)*dy>B(best.err)*h.norm){
                    if constexpr(Track){++z.plane_drop;z.plane_saved+=m+1;}
                    continue;
                }
            }
            const V dr=addmul(ax,h.b,y);
            int lo=0,hi=m;
            if constexpr(Arm==4)if(q==38&&m>=8&&h.A>0&&h.cz>0) {
                // For integer z, minimize the continuous distance along in-plane u.
                // It is a convex quadratic in z. The exact sublevel set is an interval.
                if constexpr(Track)++z.interval_tests;
                const V cr=cross(dr,h.u);
                const B c=dotB(cr,cr), b=dotB(cr,h.cu), limit=B(best.err)*h.A;
                const auto F=[&](int u){return (h.cz*u+2*b)*u+c;};
                const int mid=round_clamp(-b,h.cz,m);
                if(F(mid)>limit){
                    if constexpr(Track){++z.interval_empty;z.interval_saved+=m+1;}
                    continue;
                }
                if(F(lo)>limit){
                    int a=lo,b=mid;while(b-a>1){const int j=(a+b)/2;if(F(j)<=limit)b=j;else a=j;}lo=b;
                }
                if(F(hi)>limit){
                    int a=mid,b=hi;while(b-a>1){const int j=(a+b)/2;if(F(j)<=limit)a=j;else b=j;}hi=a;
                }
                if constexpr(Track)z.interval_saved+=m+1-(hi-lo+1);
            }
            auto r=addmul(dr,h.c,lo);
            I numerator=-ey-I(lo)*h.DC;
            for(int z0=lo;z0<=hi;++z0,r=addmul(r,h.c,1),numerator-=h.DC){
                if constexpr(Track)++z.inner;
                const int rem=m-z0;
                int w=h.A==0?rem:round_clamp(numerator,h.A,rem);
                const auto f=addmul(r,h.u,w);
                const I e=dot(f,f);
                W ww{};ww[h.i]=x;ww[h.j]=y;ww[h.k]=z0;ww[h.l]=w;ww[h.m]=rem-w;
                offer(best,e,ww);
            }
        }
    }
    assert(score(t.tubes,g,q,best.w)==best.err);
    return best;
}
inline Ans exhaustive(const T& t,const V& g,int q){
    Ans r;
    for(int a=0;a<=q;++a)for(int b=0;b<=q-a;++b)
        for(int c=0;c<=q-a-b;++c)for(int d=0;d<=q-a-b-c;++d){
            W w{a,b,c,d,q-a-b-c-d};offer(r,score(t,g,q,w),w);
        }
    return r;
}
} // namespace exact5grid

namespace k5pilot48 {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int H5=1000;
constexpr int K5=5;
constexpr int LIMIT=k4dual48::sufficient(H5,K5);
static_assert(LIMIT==14005);
struct Pick {
    long long score=LLONG_MAX,us=0;
    int done=0,ops=0,wraps=0;
    uint64_t hash=14695981039346656037ULL;
    k4dual48::Plan p;
};
struct Both {Pick q19,q38;long long us=0;};
inline uint64_t accumulate_hash(uint64_t x,const exact5grid::Ans& a) {
    x=(x^uint64_t(a.err))*1099511628211ULL;
    for(int w:a.w)x=(x^uint64_t(w))*1099511628211ULL;
    return x;
}
template<class Solver>
Both build(const Solver& s,Clock::time_point start,bool force) {
    assert(s.k==K5&&s.n==20&&s.h==H5&&s.t>=LIMIT);
    const auto tb=Clock::now();
    exact5grid::T t{};
    vector<exact5grid::V> goals(s.h);
    for(int i=0;i<5;++i)for(int c=0;c<3;++c)t[i][c]=llround(100000*s.tube[i][c]);
    for(int i=0;i<s.h;++i)for(int c=0;c<3;++c)goals[i][c]=llround(100000*s.target[i][c]);
    exact5grid::Bank bank(t);
    vector<exact5grid::Ans> warm;warm.reserve(s.h);
    const auto plan=[&](int q,Clock::time_point cut) {
        const auto st=Clock::now();Pick ans;
        vector<path_cross48::Request> w;w.reserve(s.h);
        long double err=0.;
        exact5grid::Counts counts;
        for(int i=0;i<s.h;++i) {
            if(!force&&!(i&7)&&Clock::now()+chrono::milliseconds(5)>=cut)break;
            exact5grid::Ans a;
            if(q==19){a=exact5grid::exact<2>(bank,goals[i],q,counts);warm.push_back(a);}
            else a=exact5grid::exact<4>(bank,goals[i],q,counts,int(warm.size())==s.h?&warm[i]:nullptr);
            ans.hash=accumulate_hash(ans.hash,a);
            const int n=count_if(a.w.begin(),a.w.end(),[](int x){return x>0;});
            if(n==1)w.push_back({int(find(a.w.begin(),a.w.end(),q)-a.w.begin()),vector<int>(5,0)});
            else w.push_back({-1,{a.w.begin(),a.w.end()}});
            err+=sqrtl(a.err)/(q*1e5L);
        }
        ans.done=int(w.size());
        if(ans.done==s.h&&(force||Clock::now()+chrono::milliseconds(3)<cut)) {
            auto& p=ans.p;p.N=s.n;p.K=s.k;p.H=s.h;p.T=s.t;p.D=s.d;p.q=q;
            const auto g=pathdose48::choose_layout(s.n,2*s.k,q);
            assert(int(g.paths.size())==2*s.k);
            const auto z=path_cross48::size_of(q,s.k,w);
            assert(z.ops<=LIMIT&&z.ops<=s.t&&z.pours<=s.h+4);
            path_cross48::emit(p,z,g,w);
            ans.ops=z.ops;ans.wraps=z.wraps;
            if(force||Clock::now()<=cut)
                ans.score=1+1LL*s.d*(z.pours-s.h)+llround(1e4L*err);
        }
        ans.us=k4dual48::usec(st,Clock::now());return ans;
    };
    Both b;
    b.q19=plan(19,start+chrono::milliseconds(100));
    b.q38=plan(38,start+chrono::milliseconds(160));
    b.us=k4dual48::usec(tb,Clock::now());
    return b;
}
static bool select(Both& b,int arm,long long old) {
    assert(arm>=1&&arm<=3);
    const auto& a=b.q19;const auto& d=b.q38;
    const auto& p=(arm==3&&d.score<a.score)?d:a;
    const bool ok=arm!=1&&p.score<old;
    cerr<<"K5PILOT arm "<<arm<<" old "<<old<<" q19 "<<a.score<<" q38 "<<d.score
        <<" n19 "<<a.done<<" n38 "<<d.done<<" w19 "<<a.hash<<" w38 "<<d.hash
        <<" ops19 "<<a.ops<<" ops38 "<<d.ops<<" pours19 "<<a.p.pours<<" pours38 "<<d.p.pours
        <<" wraps19 "<<a.wraps<<" wraps38 "<<d.wraps<<" us19 "<<a.us<<" us38 "<<d.us<<" build_us "<<b.us
        <<" chosen "<<(ok?p.p.q:0)<<" actual "<<(ok?p.score:old)<<'\n';
    if(ok)p.p.print(cout);
    return ok;
}
} // namespace k5pilot48

#include <bits/stdc++.h>
namespace k6 {
using namespace std;
using I=int64_t;using J=__int128_t;
using V=array<I,3>;using W=array<int,6>;using T=array<V,6>;
struct Ans{I e=numeric_limits<I>::max();W w{}; friend bool operator==(Ans,Ans)=default;};
struct PlaneLog {uint64_t outer=0,slab=0,slab_kept=0,root=0,z=0,line=0,line_eval=0,points=0;};
struct TreeLog {uint64_t boxes=0,cut=0,points=0;};
inline V minusv(V a,V b){for(int d=0;d<3;++d)a[d]-=b[d];return a;}
inline V madd(V a,V b,I w){for(int d=0;d<3;++d)a[d]+=w*b[d];return a;}
inline V mul(V a,I x){for(auto& y:a)y*=x;return a;}
inline I dot(V a,V b){I c=0;for(int i=0;i<3;++i)c+=a[i]*b[i];return c;}
inline J dotJ(V a,V b){J c=0;for(int i=0;i<3;++i)c+=J(a[i])*b[i];return c;}
inline V cross(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline I err(V r){return dot(r,r);}
inline void offer(Ans& a,I e,W w){if(e<a.e||(e==a.e&&w>a.w))a={e,w};}
inline Ans initial(const T& t,V g,int q){
    Ans a;
    for(int i=0;i<6;++i){W w{};w[i]=q;offer(a,err(mul(minusv(t[i],g),q)),w);}
    return a;
}
inline I check(const T& t,V g,int q,W w){
    V d=mul(g,-q);int n=0;
    for(int i=0;i<6;++i){assert(w[i]>=0);n+=w[i];d=madd(d,t[i],w[i]);}
    assert(n==q);return err(d);
}
template<class Z>int round_clamp(Z n,Z d,int m){
    assert(d>0&&m>=0);
    if(n<=0)return 0;
    if(n>=d*m)return m;
    return int(n/d+(2*(n%d)>=d));
}
inline I floordiv(I n,I d){assert(d>0);return n/d-(n%d<0);}
inline I ceildiv(I n,I d){return -floordiv(-n,d);}
inline I floor_sqrt(J x){
    assert(x>=0);I m=I(sqrtl(static_cast<long double>(x)));
    while(J(m)*m>x)--m;
    while(J(m+1)*(m+1)<=x)++m;
    return m;
}
struct Axis{
    int ia,ib,iz,il,iu,im;
    V a,b,z,l,u,n,ln; // Outer ia,ib,iz, inner il,iu,im; iu < im for last tie.
    I na,nb,nz,uu,lu;
    J nn,LL;
};
inline Axis prepare_plane(const T& t){
    long double peak=-1., secondary=-1.;
    Axis out{};
    for(int i=0;i<6;++i)for(int j=i+1;j<6;++j)for(int k=j+1;k<6;++k){
        array<int,3> in={i,j,k},other{};
        for(int h=0,z=0;h<6;++h)if(h!=i&&h!=j&&h!=k)other[z++]=h;
        for(int ii=0;ii<3;++ii){
            int l=in[ii],u=in[(ii+1)%3],m=in[(ii+2)%3];if(u>m)swap(u,m);
            const V vl=minusv(t[l],t[m]),vu=minusv(t[u],t[m]),n=cross(vl,vu);
            const J nn=dotJ(n,n);const I uu=dot(vu,vu);
            for(int zz=0;zz<3;++zz){
                int z=other[zz],a=other[(zz+1)%3],b=other[(zz+2)%3];if(a>b)swap(a,b);
                const V va=minusv(t[a],t[m]),vb=minusv(t[b],t[m]),vz=minusv(t[z],t[m]);
                const I na=dot(n,va),nb=dot(n,vb),nz=dot(n,vz);
                const long double p=nn>0?static_cast<long double>(nz)*nz/static_cast<long double>(nn):0.L;
                const long double s=static_cast<long double>(nn)+uu;
                if(p>peak||(p==peak&&s>secondary)){
                    peak=p;secondary=s;out={a,b,z,l,u,m,va,vb,vz,vl,vu,n,n,na,nb,nz,uu,dot(vl,vu),nn,nn};
                }
            }
        }
    }
    return out;
}
inline uint64_t charge(const PlaneLog& l){return l.outer+l.z+l.line_eval+l.points;}
template<class Continue>
optional<Ans> plane_guarded(const T& t,const Axis& h,V g,int q,PlaneLog& log,Continue keep){
    if(!keep(log))return nullopt;
    assert(1<=q&&q<=30);
    auto best=initial(t,g,q);
    const V d=mul(minusv(t[h.im],g),q);
    I plane_best=-1,width=0;
    const I nd=dot(h.n,d);
    for(int x=0;x<=q;++x){
        const V dx=madd(d,h.a,x);const I n0=nd+h.na*x;
        for(int y=0;y<=q-x;++y){
            if(!(log.outer&15U)&&!keep(log))return nullopt;
            ++log.outer;
            const int r=q-x-y;
            int lo=0,hi=r;
            if(h.nn){
                ++log.slab;
                if(plane_best!=best.e){plane_best=best.e;width=floor_sqrt(J(plane_best)*h.nn);++log.root;}
                I c=n0+h.nb*y,s=h.nz;
                if(s<0){c=-c;s=-s;}
                if(!s){
                    if(c< -width||c>width)continue;
                }else{
                    const I a=max<I>(0,ceildiv(-width-c,s)),b=min<I>(r,floordiv(width-c,s));
                    if(a>b)continue;
                    lo=int(a);hi=int(b);
                }
            }
            log.slab_kept+=hi-lo+1;
            const V dy=madd(dx,h.b,y);
            V dz=madd(dy,h.z,lo);
            for(int z=lo;z<=hi;++z,dz=madd(dz,h.z,1)){
                ++log.z;
                const int left=r-z;
                int a=0,b=left;
                if(h.uu){
                    ++log.line;
                    const V cr=cross(dz,h.u);
                    const J f0=dotJ(cr,cr),f1=dotJ(cr,h.ln),limit=J(best.e)*h.uu;
                    auto F=[&](int v){++log.line_eval;return (h.LL*v+2*f1)*v+f0;};
                    if(h.LL==0){if(F(0)>limit)continue;}
                    else{
                        const int c=round_clamp(-f1,h.LL,left);
                        if(F(c)>limit)continue;
                        if(a<c&&F(a)>limit){int x0=a,x1=c;while(x1-x0>1){int k=(x0+x1)/2;if(F(k)<=limit)x1=k;else x0=k;}a=x1;}
                        if(c<b&&F(b)>limit){int x0=c,x1=b;while(x1-x0>1){int k=(x0+x1)/2;if(F(k)<=limit)x0=k;else x1=k;}b=x0;}
                    }
                }
                auto dl=madd(dz,h.l,a);I num=-dot(dl,h.u);
                for(int l=a;l<=b;++l,dl=madd(dl,h.l,1),num-=h.lu){
                    ++log.points;
                    const int L=left-l;
                    const int u=h.uu?round_clamp(num,h.uu,L):L;
                    const V v=madd(dl,h.u,u);
                    W w{};w[h.ia]=x;w[h.ib]=y;w[h.iz]=z;w[h.il]=l;w[h.iu]=u;w[h.im]=L-u;
                    offer(best,err(v),w);
                }
            }
        }
    }
    if(!keep(log))return nullopt;
    assert(best.e==check(t,g,q,best.w));
    return best;
}
} // namespace k6

// q30 older legitimate primary exact kernel/body: AHC048 K6 research.
// No other mode calls this namespace's construction function.
namespace k6pilot48 {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int Q=30,K=6,N=20,H=1000;
constexpr int LIMIT=k4dual48::sufficient(H,K);
static_assert(LIMIT==16006);
inline bool eligible(int n,int k,int h,int t){return n==N&&k==K&&h==H&&t>=LIMIT;}

// For a nonconstant collinear tube set use endpoints only if the orthogonal
// projection of the goal is outside that segment (including its endpoints).
// Achieving a scalar endpoint can only use its duplicate tubes; all of the
// dose goes to the earliest label to preserve the original lexicographic tie.
struct Endpoints {
    k6::V anchor{},direction{};
    k6::I low=0,high=0;
    int first_low=0,first_high=0;
    bool line=true,point=true;
    explicit Endpoints(const k6::T& t):anchor(t[0]){
        for(int i=1;i<K;++i)if(t[i]!=anchor){direction=k6::minusv(t[i],anchor);point=false;break;}
        if(point)return;
        for(int i=0;i<K;++i){
            const auto v=k6::minusv(t[i],anchor);
            if(k6::cross(direction,v)!=k6::V{}){line=false;return;}
            const auto q=k6::dot(v,direction);
            if(q<low){low=q;first_low=i;}
            if(q>high){high=q;first_high=i;}
        }
    }
    int pure(k6::V g)const{
        if(!line)return -1;
        if(point)return 0;
        const auto a=k6::dot(k6::minusv(g,anchor),direction);
        return a<=low?first_low:a>=high?first_high:-1;
    }
};
struct Pick {
    long long score=LLONG_MAX;
    int done=0,operations=0,pours=0,wraps=0,shortcuts=0,spine=-1;
    uint64_t polls=0;
    string_view stop="before-plan";
    uint64_t hash=14695981039346656037ULL;
    k6::PlaneLog work;
    k4dual48::Plan plan;
    vector<k6::W> trace;
};
inline uint64_t fingerprint(uint64_t r,const k6::Ans& a){
    r=(r^uint64_t(a.e))*1099511628211ULL;
    for(int c:a.w)r=(r^uint64_t(c))*1099511628211ULL;
    return r;
}
template<class Solver>
Pick build(const Solver& s,Clock::time_point cut,bool force,bool trace,
           uint64_t node_limit=numeric_limits<uint64_t>::max()){
    assert(eligible(s.n,s.k,s.h,s.t));
    Pick z;
    const auto soon=[&](int margin){
        return !force&&Clock::now()+chrono::milliseconds(margin)>=cut;
    };
    if(soon(4)){z.stop="deadline-before-plan";return z;}
    const auto keep=[&](const k6::PlaneLog& log) {
        ++z.polls;
        if(k6::charge(log)>node_limit){z.stop="counter-cap";return false;}
        if(soon(4)){z.stop="deadline-during-plane";return false;}
        return true;
    };
    k6::T tubes{};
    const auto convert=[](const auto& x){
        k6::V v{};for(int j=0;j<3;++j){v[j]=llround(x[j]*100000);assert(0<=v[j]&&v[j]<=100000);}
        return v;
    };
    for(int c=0;c<K;++c)tubes[c]=convert(s.tube[c]);
    const Endpoints special(tubes);
    const auto geom=k6::prepare_plane(tubes);
    vector<path_cross48::Request> recipe;recipe.reserve(H);
    if(trace)z.trace.reserve(H);
    long double err=0.L;
    for(int i=0;i<H;++i){
        if(soon(4)){z.stop="deadline-before-target";break;}
        auto g=convert(s.target[i]);
        k6::Ans a;
        if(const int c=special.pure(g);c>=0){
            a.w[c]=Q;a.e=k6::err(k6::mul(k6::minusv(tubes[c],g),Q));++z.shortcuts;
        }else{
            auto exact=k6::plane_guarded(tubes,geom,g,Q,z.work,keep);
            if(!exact)break;
            a=*exact;
        }
        z.hash=fingerprint(z.hash,a);
        if(trace)z.trace.push_back(a.w);
        const auto pure=find(a.w.begin(),a.w.end(),Q);
        if(pure!=a.w.end())recipe.push_back({int(pure-a.w.begin()),vector<int>(K,0)});
        else recipe.push_back({-1,{a.w.begin(),a.w.end()}});
        err+=sqrtl(a.e)/(Q*1e5L);
    }
    z.done=int(recipe.size());
    if(z.done!=H)return z;
    if(soon(3)){z.stop="deadline-before-render";return z;}
    const auto layout=pathdose48::path_layout(N,2*K,Q,3);
    if(int(layout.paths.size())!=2*K)return z;
    const auto stat=path_cross48::size_of(Q,K,recipe);
    if(stat.ops>LIMIT||stat.ops>s.t||stat.pours>H+5)return z;
    auto& p=z.plan;
    p.N=N;p.K=K;p.H=H;p.T=s.t;p.D=s.d;p.q=Q;
    path_cross48::emit(p,stat,layout,recipe);
    z.operations=stat.ops;z.pours=stat.pours;z.wraps=stat.wraps;z.spine=layout.spine;
    if(!soon(0)){
        z.score=1+1LL*s.d*(stat.pours-H)+llround(1e4L*err);z.stop="complete";
    }else z.stop="deadline-after-render";
    return z;
}
inline bool select(const Pick& a,int arm,long long old,const string& prefix){
    assert(arm==1||arm==2);
    assert(!arm||old<LLONG_MAX); // existing legal fallback, even if this candidate is partial
    const bool complete=a.score<LLONG_MAX;
    if(complete&&!prefix.empty()){
        ofstream os(prefix+".k6.out");assert(os);a.plan.print(os);
        ofstream rx(prefix+".k6.dose");assert(rx&&a.trace.size()==H);
        rx<<H<<' '<<Q<<'\n';
        for(auto w:a.trace){for(int c=0;c<K;++c)rx<<w[c]<<(c+1==K?'\n':' ');}
    }
    const bool chosen=arm==2&&complete&&a.score<old;
    cerr<<"K6PILOT arm "<<arm<<" old "<<old<<" ready "<<complete<<" score "<<a.score
        <<" done "<<a.done<<" hash "<<a.hash<<" ops "<<a.operations<<" pours "<<a.pours
        <<" wraps "<<a.wraps<<" shortcuts "<<a.shortcuts<<" spine "<<a.spine
        <<" outer "<<a.work.outer<<" line "<<a.work.line_eval<<" leaf "<<a.work.points
        <<" charge "<<k6::charge(a.work)<<" polls "<<a.polls<<" stop "<<a.stop<<" chosen "<<(chosen?Q:0)<<" actual "<<(chosen?a.score:old)<<'\n';
    if(chosen)a.plan.print(cout);
    return chosen;
}
} // namespace k6pilot48


// AHC048 q16 pool. Independent of old solver components; append before main.
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <string_view>
#include <utility>
#include <vector>

namespace q16medium48 {
using Clock=std::chrono::steady_clock;
using I=std::int64_t;
using U=std::uint64_t;
using X=__uint128_t;
using P=std::array<int,3>;
constexpr int N=20,Q=16,CAP=23,HK=1000;
constexpr I INF=std::numeric_limits<I>::max();
constexpr int LOW=14000,HIGH=24000;
constexpr auto SLICE=std::chrono::milliseconds(100),MARGIN=std::chrono::milliseconds(80);
static_assert(20+23*16==388 && 10*HK+2*(20-1)==10038);

inline bool eligible(int n,int k,int h,int t) {
    return n==N && 15<=k && k<=20 && h==HK && LOW<=t && t<HIGH;
}
inline Clock::time_point stop_at(Clock::time_point global,Clock::time_point now) {
    return std::min(global-MARGIN,now+SLICE);
}
struct Stop{const char* why;};
constexpr inline void need(bool pred,const char* why){if(!pred)throw Stop{why};}
struct Watch {
    Clock::time_point cut;
    bool live;
    U limit=std::numeric_limits<U>::max(),charge=0,polls=0;
#ifdef AHC048_Q16_MORTON_QA
    std::string_view qa_phase{};
    unsigned qa_skip=0;
#endif
    constexpr void poll(const char* w) {
        ++polls;
#ifdef AHC048_Q16_MORTON_QA
        if(qa_phase==w && qa_skip--==0)throw Stop{w};
#endif
        if(charge>=limit || (live && Clock::now()>=cut))throw Stop{w};
    }
    constexpr void tick(const char* w) {
        if((++charge&4095)==0)poll(w);
    }
};
constexpr U HS=14695981039346656037ULL;
constexpr inline void mix(U& h,U a){h=(h^a)*1099511628211ULL;}

struct Recipe {
    P p{};
    std::array<std::uint8_t,6> term{};
    std::uint8_t n=0;
    constexpr int col(int i)const{return term[2*i];}
    constexpr int w(int i)const{return term[2*i+1];}
};
constexpr inline bool tie_less(const Recipe& a,const Recipe& b){
    return a.n!=b.n?a.n<b.n:a.term<b.term;
}
constexpr inline Recipe make_recipe(const std::vector<P>& tube,std::initializer_list<std::pair<int,int>> a){
    Recipe r;int last=-1,sum=0;
    for(auto [c,w]:a){
        need(r.n<3 && last<c && c<int(tube.size()) && 0<w && w<=Q,"recipe");
        const int j=2*r.n++;r.term[j]=c;r.term[j+1]=w;sum+=w;last=c;
        for(int i=0;i<3;++i)r.p[i]+=w*tube[c][i];
    }
    need(sum==Q,"recipe-volume");return r;
}
constexpr std::size_t points(int k){return k+15*k*(k-1)/2+105*k*(k-1)*(k-2)/6;}

struct Node{int l=0,r=0,a=-1,b=-1;P lo{},hi{};};
struct KD {
    std::vector<Recipe> items;
    std::vector<Node> node;
    Watch& ran;
    int root=-1;
    std::size_t mesh=0;
    constexpr KD(const std::vector<P>& tube,Watch& w):ran(w) {
        const int k=tube.size();items.reserve(points(k));
        auto add=[&](std::initializer_list<std::pair<int,int>> ts) {
            ran.tick("deadline-recipes");
            items.push_back(make_recipe(tube,ts));
        };
        for(int i=0;i<k;++i)add({{i,Q}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int z=j+1;z<k;++z)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{z,Q-a-b}});
        mesh=items.size();need(mesh==points(k),"mesh-count");
        ran.poll("deadline-before-sort");
        std::sort(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b) {
            ran.tick("deadline-sort");
            return a.p!=b.p?a.p<b.p:tie_less(a,b);
        });
        items.erase(std::unique(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-dedup");
            return a.p==b.p;
        }),items.end());
        ran.poll("deadline-before-tree");
        node.reserve(items.size()/6+3);
        root=build(0,static_cast<int>(items.size()));
        ran.poll("deadline-after-tree");
    }
    constexpr int build(int l,int r){
        need(l<r,"tree-empty");
        Node n{l,r,-1,-1,items[l].p,items[l].p};
        for(int x=l+1;x<r;++x){
            ran.tick("deadline-tree-bounds");
            for(int j=0;j<3;++j){
                n.lo[j]=std::min(n.lo[j],items[x].p[j]);n.hi[j]=std::max(n.hi[j],items[x].p[j]);
            }
        }
        const int id=node.size();node.push_back(n);
        if(r-l<=24)return id;
        int axis=0;
        for(int j=1;j<3;++j)if(n.hi[j]-n.lo[j]>n.hi[axis]-n.lo[axis])axis=j;
        const int m=l+(r-l)/2;
        std::nth_element(items.begin()+l,items.begin()+m,items.begin()+r,[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-tree-partition");
            return a.p[axis]!=b.p[axis]?a.p[axis]<b.p[axis]:a.p<b.p;
        });
        const int a=build(l,m),b=build(m,r);
        node[id].a=a;node[id].b=b;return id;
    }
    static constexpr I dist(const P& a,const P& b){
        I z=0;for(int j=0;j<3;++j){const I d=I(a[j])-b[j];z+=d*d;}return z;
    }
    constexpr I bound(int i,const P& x)const{
        const auto& n=node[i];P p{};
        for(int j=0;j<3;++j)p[j]=std::clamp(x[j],n.lo[j],n.hi[j]);
        return dist(x,p);
    }
    constexpr void offer(int i,int& best,I& d,const P& x)const{
        const I z=dist(x,items[i].p);
        if(z<d||(z==d&&(best<0||tie_less(items[i],items[best]))))d=z,best=i;
    }
    constexpr void search(int i,I b,const P& x,int& best,I& d)const {
        if(b>d)return; // A tie can change the material path, so ties are not pruned.
        ran.tick("deadline-query");
        auto& n=node[i];
        if(n.a<0){
            for(int j=n.l;j<n.r;++j){ran.tick("deadline-query-leaf");offer(j,best,d,x);}
            return;
        }
        int a=n.a,c=n.b;I aa=bound(a,x),cc=bound(c,x);
        if(aa>cc){std::swap(aa,cc);std::swap(a,c);}
        search(a,aa,x,best,d);search(c,cc,x,best,d);
    }
    constexpr Recipe closest(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;search(root,bound(root,x),x,i,d);
        need(i>=0,"query-empty");return items[i];
    }
    constexpr Recipe scan(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;
        for(int j=0;j<int(items.size());++j)offer(j,i,d,x);
        need(i>=0,"scan-empty");return items[i];
    }
};

// Insert in q16medium48 immediately after KD. The old bank is retained as a fixed oracle.
using Rank=std::uint32_t;
constexpr Rank RMAX=std::numeric_limits<Rank>::max();
constexpr int GRID_BITS=5, GRID_LEAVES=1<<(3*GRID_BITS), BLOCK_POINTS=32;
constexpr std::array<int,GRID_BITS+1> GOFF{0,1,9,73,585,4681};
constexpr int GNODES=GOFF.back()+GRID_LEAVES;
constexpr Rank pack_rank(const Recipe& r){
    Rank x=Rank(r.n)<<30;
    for(int i=0;i<2*r.n;++i)x|=Rank(r.term[i])<<(25-5*i);
    return x;
}
constexpr Recipe recover(P p,Rank rank){
    Recipe r;r.p=p;r.n=rank>>30;
    for(int i=0;i<2*r.n;++i)r.term[i]=(rank>>(25-5*i))&31;
    return r;
}
constexpr auto Morton5=[]{
    std::array<std::uint16_t,32> x{};
    for(int i=0;i<32;++i)for(int j=0;j<GRID_BITS;++j)x[i]|=((i>>j)&1)<<(3*j);
    return x;
}();
struct GridStats{
    U initialized=0,recipes=0,prefix=0,scatter=0,merges=0,tiles=0,tile_build_points=0;
    U occupied=0,max_leaf=0,box_tests=0,tree_visits=0,leaves=0,tiles_tested=0,tiles_pruned=0;
    U equal_prunes=0,point_offers=0,coincident=0;
};
struct GP{P p;Rank rank;};
struct GBox{P lo,hi;Rank low;};
struct GNode{GBox b;std::uint8_t children;};
struct GLeaf{int count,from,next,tile_start,tile_count;};
static_assert(sizeof(GP)==16&&GNODES==37449&&GRID_LEAVES==32768);
constexpr void gbox_add(GBox& b,P lo,P hi,Rank rank){
    if(b.low==RMAX){b={lo,hi,rank};return;}
    for(int j=0;j<3;++j){
        b.lo[j]=std::min(b.lo[j],lo[j]);b.hi[j]=std::max(b.hi[j],hi[j]);
    }
    b.low=std::min(b.low,rank);
}
struct CountedGrid{
    using Bound=std::pair<I,Rank>;
    struct Best{I error=INF;Rank rank=RMAX;P point{};Bound tuple()const{return {error,rank};}};
    const std::vector<P>& raw;
    Watch& watch;
    GridStats& s;
    std::unique_ptr<GP[]> points;
    std::unique_ptr<GNode[]> index;
    std::unique_ptr<GLeaf[]> leaf;
    std::vector<GBox> tiles;
    P base{},shift{};
    std::size_t mesh=0;

    // The common charge remains a logical watchdog tick, not a wall-time claim.
    // Each counted phase also has its own work counters.
    void step(const char* phase){
        if((++watch.charge&255)==0)watch.poll(phase);
    }
    int cell(const P& p)const{
        std::array<int,3> a{};
        for(int j=0;j<3;++j){
            const int d=p[j]-base[j];
            need(d>=0,"grid-axis");
            a[j]=d>>shift[j];
            need(a[j]<32,"grid-range");
        }
        return Morton5[a[0]]|(Morton5[a[1]]<<1)|(Morton5[a[2]]<<2);
    }
    GNode& at(int lev,int k){return index[GOFF[lev]+k];}
    const GNode& at(int lev,int k)const{return index[GOFF[lev]+k];}

    CountedGrid(const std::vector<P>& c,Watch& w,GridStats& stats):raw(c),watch(w),s(stats){
        watch.poll("deadline-grid-init");
        const int K=c.size();need(1<=K&&K<=20,"grid-K");
        mesh=q16medium48::points(K);
        P hi=c[0];base=c[0];
        for(const P& a:c)for(int j=0;j<3;++j){
            need(0<=a[j]&&a[j]<=100000,"grid-tube-range");
            base[j]=std::min(base[j],a[j]);hi[j]=std::max(hi[j],a[j]);
        }
        for(int j=0;j<3;++j){
            shift[j]=std::max(0,static_cast<int>(std::bit_width(unsigned((hi[j]-base[j])*Q)))-GRID_BITS);
            base[j]*=Q;
        }
        // Trivial arrays are deliberately uninitialized. Large zero-fill is not a single poll gap.
        index=std::make_unique_for_overwrite<GNode[]>(GNODES);
        leaf=std::make_unique_for_overwrite<GLeaf[]>(GRID_LEAVES);
        auto tmp=std::make_unique_for_overwrite<GP[]>(mesh);
        auto ids=std::make_unique_for_overwrite<std::uint16_t[]>(mesh);
        watch.poll("deadline-grid-init");
        for(int i=0;i<GNODES;++i){
            index[i].b.low=RMAX;index[i].children=0;++s.initialized;step("deadline-grid-init");
        }
        for(int i=0;i<GRID_LEAVES;++i){
            leaf[i]={0,0,0,0,0};++s.initialized;step("deadline-grid-init");
        }
        std::size_t n=0;
        auto add=[&](std::initializer_list<std::pair<int,int>> w0){
            const Recipe r=make_recipe(c,w0);
            const Rank key=pack_rank(r);const int q=cell(r.p);
            need(n<mesh,"grid-mesh-add");
            tmp[n]={r.p,key};ids[n++]=q;++leaf[q].count;
            gbox_add(at(GRID_BITS,q).b,r.p,r.p,key);
            ++s.recipes;step("deadline-grid-count");
        };
        for(int i=0;i<K;++i)add({{i,Q}});
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j)for(int k=j+1;k<K;++k)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{k,Q-a-b}});
        need(n==mesh,"grid-mesh");
        int start=0;
        for(int i=0;i<GRID_LEAVES;++i){
            auto& x=leaf[i];x.from=x.next=start;start+=x.count;
            s.occupied+=x.count>0;s.max_leaf=std::max(s.max_leaf,U(x.count));
            ++s.prefix;step("deadline-grid-prefix");
        }
        need(start==int(mesh),"grid-prefix");
        points=std::make_unique_for_overwrite<GP[]>(mesh);
        watch.poll("deadline-grid-scatter");
        for(std::size_t i=0;i<mesh;++i){
            auto& x=leaf[ids[i]];
            need(x.next<x.from+x.count,"grid-scatter-index");
            points[x.next++]=tmp[i];++s.scatter;step("deadline-grid-scatter");
        }
        tmp.reset();ids.reset();
        // Fixed small boxes inside a dense leaf; no sorting, resplitting, or approximate budget.
        tiles.reserve(mesh/16+1);
        for(int i=0;i<GRID_LEAVES;++i){
            step("deadline-grid-tile-build");
            auto& x=leaf[i];const auto& b=at(GRID_BITS,i).b;
            need(x.next==x.from+x.count,"grid-scatter-complete");
            if(x.count<=BLOCK_POINTS||b.lo==b.hi)continue;
            x.tile_start=tiles.size();
            const int end=x.from+x.count;
            for(int k=x.from;k<end;k+=BLOCK_POINTS){
                GBox z{{},{},RMAX};
                const int after=std::min(k+BLOCK_POINTS,end);
                for(int j=k;j<after;++j){
                    const auto& p=points[j];gbox_add(z,p.p,p.p,p.rank);
                    ++s.tile_build_points;step("deadline-grid-tile-build");
                }
                tiles.push_back(z);++x.tile_count;++s.tiles;
            }
        }
        for(int lev=GRID_BITS-1;lev>=0;--lev)
            for(int i=0,nchild=1<<(3*(lev+1));i<nchild;++i){
                step("deadline-grid-parent");
                const auto& c0=at(lev+1,i);
                if(c0.b.low==RMAX)continue;
                auto& p=at(lev,i>>3);p.children|=std::uint8_t(1U<<(i&7));
                gbox_add(p.b,c0.b.lo,c0.b.hi,c0.b.low);
                ++s.merges;
            }
        need(at(0,0).b.low!=RMAX,"grid-root");
        watch.poll("deadline-grid-after-build");
    }
    Bound bound(const GBox& b,const P& target){
        ++s.box_tests;step("deadline-grid-query");
        P p{};for(int j=0;j<3;++j)p[j]=std::clamp(target[j],b.lo[j],b.hi[j]);
        return {KD::dist(p,target),b.low};
    }
    bool prune(Bound v,const Best& b){
        if(v<b.tuple())return false;
        s.equal_prunes+=v.first==b.error;return true;
    }
    void offer(P p,Rank k,const P& q,Best& best){
        ++s.point_offers;step("deadline-grid-query");
        const I d=KD::dist(p,q);
        if(Bound{d,k}<best.tuple())best={d,k,p};
    }
    void iterate(int from,int end,const P& t,Best& a){
        for(int j=from;j<end;++j)offer(points[j].p,points[j].rank,t,a);
    }
    void visit(int lev,int i,Bound lo,const P& q,Best& b){
#ifdef AHC048_Q16_MORTON_QA
        if(watch.qa_phase==std::string_view("qa-grid-descend"))watch.poll("qa-grid-descend");
#endif
        ++s.tree_visits;step("deadline-grid-query");
        if(prune(lo,b))return;
        const auto& z=at(lev,i);
        if(z.b.lo==z.b.hi){
            ++s.coincident;offer(z.b.lo,z.b.low,q,b);return;
        }
        if(lev==GRID_BITS){
            ++s.leaves;
            const auto& x=leaf[i];const int end=x.from+x.count;
            if(x.tile_count==0){iterate(x.from,end,q,b);return;}
            for(int j=0;j<x.tile_count;++j){
                ++s.tiles_tested;
                const auto& y=tiles[x.tile_start+j];
                const auto z0=bound(y,q);
                if(prune(z0,b)){++s.tiles_pruned;continue;}
                if(y.lo==y.hi){++s.coincident;offer(y.lo,y.low,q,b);}
                else{
                    const int n=x.from+BLOCK_POINTS*j;
                    iterate(n,std::min(n+BLOCK_POINTS,end),q,b);
                }
            }
            return;
        }
        std::array<std::pair<Bound,int>,8> near{};
        int used=0;
        for(unsigned m=z.children;m;m&=m-1){
            const int j=(i<<3)|std::countr_zero(m);
            const auto v=bound(at(lev+1,j).b,q);
            if(prune(v,b))continue;
            int p=used++;
            while(p>0&&v<near[p-1].first){near[p]=near[p-1];--p;}
            near[p]={v,j};
        }
        for(int k=0;k<used;++k){
            // Remaining boxes are no better in the full lower-bound key order.
            if(prune(near[k].first,b))break;
            visit(lev+1,near[k].second,near[k].first,q,b);
        }
    }
    Recipe closest(P q){
        for(int& x:q)x*=Q;
        Best b;
        for(int c=0;c<int(raw.size());++c){
            P p=raw[c];for(int& x:p)x*=Q;
            const Rank k=(1U<<30)|(Rank(c)<<25)|(Rank(Q)<<20);
            offer(p,k,q,b);
        }
        visit(0,0,bound(at(0,0).b,q),q,b);
        need(b.rank!=RMAX,"grid-query-empty");
        return recover(b.point,b.rank);
    }
    Recipe scan(P q)const{
        for(int& x:q)x*=Q;
        Best b;
        for(std::size_t i=0;i<mesh;++i){
            const auto& p=points[i];const I d=KD::dist(p.p,q);
            if(Bound{d,p.rank}<b.tuple())b={d,p.rank,p.p};
        }
        need(b.rank!=RMAX,"grid-scan-empty");return recover(b.point,b.rank);
    }
};

using Cell=std::uint16_t;
constexpr Cell id(int r,int c){return r*N+c;}
constexpr int r_of(Cell x){return x/N;}
constexpr int c_of(Cell x){return x%N;}
constexpr bool adjacent(Cell a,Cell b) {
    return (r_of(a)==r_of(b)&&(a+1==b||b+1==a))||(c_of(a)==c_of(b)&&(a+N==b||b+N==a));
}
struct Geometry{
    std::array<Cell,N> bus{};
    std::array<std::array<Cell,Q>,CAP> rail{};
};
constexpr Geometry make_geometry(){
    Geometry g{};
    for(int r=0;r<N;++r)g.bus[r]=id(r,3);
    for(int band=0;band<3;++band)for(int j=0;j<Q;++j){
        const int a=j/3,b=j%3;
        g.rail[band][j]=id(6*band+a,a%2?b:2-b);
    }
    for(int r=0;r<N;++r)for(int j=0;j<Q;++j)g.rail[3+r][j]=id(r,4+j);
    return g;
}
constexpr auto G=make_geometry();
constexpr bool verify_geo(){
    std::array<bool,N*N> seen{};int used=0;
    for(Cell a:G.bus){if(seen[a])return false;seen[a]=true;++used;}
    for(int i=1;i<N;++i)if(!adjacent(G.bus[i-1],G.bus[i]))return false;
    for(auto r:G.rail){
        if(!adjacent(r[0],G.bus[r_of(r[0])]))return false;
        for(int j=0;j<Q;++j){
            if(seen[r[j]]||(j&&!adjacent(r[j-1],r[j])))return false;
            seen[r[j]]=true;++used;
        }
    }
    return used==388;
}
static_assert(verify_geo());

struct Op{std::uint8_t type;Cell a,b;};
struct Board{
    std::array<std::array<std::uint8_t,N-1>,N> v{};
    std::array<std::array<std::uint8_t,N>,N-1> h{};
    std::vector<Op> ops;
    constexpr void fill(){
        for(auto& a:v)a.fill(1);
        for(auto& a:h)a.fill(1);
    }
    constexpr void clear(Cell a,Cell b){
        need(adjacent(a,b),"wall-edge");
        if(r_of(a)==r_of(b))v[r_of(a)][std::min(c_of(a),c_of(b))]=0;
        else h[std::min(r_of(a),r_of(b))][c_of(a)]=0;
    }
    constexpr void add(Cell x,int c){ops.push_back({1,x,Cell(c)});}
    constexpr void serve(){ops.push_back({2,G.bus[0],0});}
    constexpr void flip(Cell a,Cell b){
        need(adjacent(a,b),"operation-edge");ops.push_back({4,a,b});
    }
    constexpr U hash()const{
        U z=HS;
        for(auto& x:v)for(auto b:x)mix(z,b);
        for(auto& x:h)for(auto b:x)mix(z,b);
        for(auto o:ops){mix(z,o.type);mix(z,o.a);mix(z,o.b);}
        return z;
    }
    void print(std::ostream& out)const{
        auto walls=[&](const auto& a){
            for(const auto& r:a)for(std::size_t i=0;i<r.size();++i)
                out<<int(r[i])<<(i+1==r.size()?'\n':' ');
        };
        walls(v);walls(h);
        for(auto [t,a,b]:ops) {
            out<<int(t)<<' '<<r_of(a)<<' '<<c_of(a);
            if(t==1)out<<' '<<b;
            if(t==4)out<<' '<<r_of(b)<<' '<<c_of(b);
            out<<'\n';
        }
    }
};

struct Ledger{
    int P=0,B=0,V=0,Vmix=0,H=0,T=0,K=0,R=0,C=0,F=0,O=0,left=0,pure=0;
};
constexpr inline Ledger accounts(int K,int T,const std::vector<Recipe>& tape,Watch& watch){
    Ledger z{};z.H=tape.size();z.T=T;z.K=K;
    std::array<int,20> rem{};
    int live=0;
    for(const auto& a:tape){
        watch.tick("deadline-accounts");
        if(a.n==1){++z.pure;continue;}
        need(a.n==2||a.n==3,"support");
        int pending=0,total=0;
        for(int j=0;j<a.n;++j) {
            const int k=a.col(j),w=a.w(j);
            need(k<K&&0<w&&w<Q&&(j==0||a.col(j-1)<k),"mixed-term");
            total+=w;
            pending+=w>rem[k];
        }
        need(total==Q,"mixed-volume");
        z.P=std::max(z.P,live+pending);
        z.Vmix+=pending;
        for(int j=0;j<a.n;++j) {
            const int k=a.col(j),w=a.w(j),s=rem[k];
            z.C+=1+int(0<s&&s<w);
            z.F+=0<s&&s<=w;
            rem[k]=(s+Q-w)%Q;
            live+=int(rem[k]>0)-int(s>0);
        }
    }
    for(int r:rem)z.left+=r;
    z.V=z.Vmix+z.pure;
    need(z.left==Q*(z.V-z.H)&&z.Vmix==z.F+live,"material-account");
    need(0<=z.P&&z.P<=std::min(CAP,K+3),"peak");
    const int base=z.H+z.V+2*z.C-z.F;
    need(T>=base,"base-T-unavailable");
    z.B=std::max(z.P,z.Vmix-(T-base));
    need(z.B<=CAP,"body-capacity-unavailable");
    z.R=std::max(0,z.Vmix-z.B);z.O=base+z.R;
    need(z.O<=T&&(z.H!=HK||z.O<=10038),"operation-bound");
    if(z.H==HK&&T>=LOW)need(z.B==z.P,"large-T-expected-min-body");
    return z;
}

constexpr inline Board emit(const std::vector<Recipe>& tape,const Ledger& z,Watch& watch){
    Board b;b.fill();b.ops.reserve(z.O);
    for(int j=1;j<N;++j)b.clear(G.bus[j-1],G.bus[j]);
    for(int l=0;l<z.B;++l)for(int j=1;j<Q;++j)b.clear(G.rail[l][j-1],G.rail[l][j]);
    std::array<int,20> color_rail{};color_rail.fill(-1);
    std::array<int,CAP> offset{};
    std::uint32_t free=(1u<<z.B)-1,virgin=free;
    constexpr Cell bus=G.bus[0];
    int peak=0,pours=0,ret=0,chunks=0,wallcuts=0,full=0,step=0;
    for(const auto& a:tape){
        if((step++&15)==0)watch.poll("deadline-render");
        if(a.n==1){
            need(a.col(0)<z.K&&a.w(0)==Q,"pure-dose");
            b.add(bus,a.col(0));++pours;b.serve();continue;
        }
        std::array<int,3> pending{-1,-1,-1};
        for(int j=0;j<a.n;++j){
            const int k=a.col(j),old=color_rail[k],want=a.w(j);
            const int ready=old<0?0:Q-offset[old];
            if(want<=ready)continue;
            need(free!=0,"render-capacity");
            const auto newborn=free&virgin;
            const int l=std::countr_zero(newborn?newborn:free);
            const auto bit=std::uint32_t(1)<<l;
            free^=bit;pending[j]=l;
            const Cell x=G.rail[l][0];
            if(newborn)virgin^=bit;
            else{
                need(offset[l]==Q,"refill-is-not-dry");
                b.flip(G.bus[r_of(x)],x);++ret;
            }
            offset[l]=0;b.add(x,k);++pours;
        }
        peak=std::max(peak,z.B-std::popcount(free));
        std::uint32_t release=0;
        for(int j=0;j<a.n;++j){
            const int k=a.col(j);
            int want=a.w(j);
            while(want){
                if(color_rail[k]<0){
                    need(pending[j]>=0,"missing-pending-dose");
                    color_rail[k]=std::exchange(pending[j],-1);
                }
                const int l=color_rail[k],s=offset[l],use=std::min(Q-s,want),e=s+use;
                need(use>0&&e<=Q,"dose-position");
                const auto& r=G.rail[l];
                if(e<Q){b.flip(r[e-1],r[e]);++wallcuts;}
                b.flip(s?r[s-1]:G.bus[r_of(r[0])],r[s]);++chunks;
                offset[l]=e;want-=use;
                if(e==Q){
                    color_rail[k]=-1;const auto bit=1u<<l;
                    need(!(release&bit)&&!(free&bit),"double-release");
                    release|=bit;++full;
                }
            }
            need(pending[j]<0,"unused-pending-dose");
        }
        b.serve();
        free|=release; // Do not reuse any cross-color second lane before this serve.
    }
    int left=0;for(int c:color_rail)if(c>=0)left+=Q-offset[c];
    need(left==z.left&&peak==z.P&&pours==z.V&&ret==z.R&&chunks==z.C&&
         wallcuts==z.C-z.F&&full==z.F&&int(b.ops.size())==z.O,"physical-account");
    watch.poll("deadline-after-render");return b;
}

struct Round {
    static constexpr U S=100000000ULL,DEN=10ULL*Q*S;
    U low=0,high=0;
    constexpr void add(I squared){
        need(squared>=0,"negative-square");
        const X a=X(squared)*S*S;
        U k=0;
        if consteval {
            for(int i=63;i>=0;--i){
                const U v=k|(U(1)<<i);
                if(X(v)*v<=a)k=v;
            }
        } else {
            k=static_cast<U>(std::sqrt(static_cast<long double>(a)));
        }
        while(X(k)*k>a)--k;
        while(X(k+1)*(k+1)<=a)++k;
        low+=k;high+=k+(X(k)*k!=a);
    }
    // If one root is not an exact integer at this scale, the sum is strictly below high.
    constexpr std::pair<I,I> bounds()const{
        return {static_cast<I>((2*low+DEN)/(2*DEN)),
                static_cast<I>((2*high+DEN-(low<high))/(2*DEN))};
    }
};
static_assert(2ULL*HK*(3ULL*Q*100000*Round::S)+Round::DEN < std::numeric_limits<U>::max());
struct Pick{
    bool ready=false;
    int done=0;
    I cost=INF,lo=INF,hi=INF;
    U mesh=0,unique=0,charge=0,polls=0,rhash=HS,bhash=0;
    const char* stop="before-plan";
    GridStats grid{};
    Ledger stock{};
    Board board{};
};
constexpr inline void check_tape(const std::vector<Recipe>& t,const std::vector<P>& goal,Round& e,U& hash,Watch& w){
    need(t.size()==goal.size()&&t.size()<=HK,"tape-length");
    for(std::size_t i=0;i<t.size();++i){
        if((i&31)==0)w.poll("deadline-round");
        P p=goal[i];for(int& v:p)v*=Q;
        e.add(KD::dist(t[i].p,p));
        const auto& a=t[i];mix(hash,a.n);
        for(int j=0;j<a.n;++j){mix(hash,a.col(j));mix(hash,a.w(j));}
    }
}
constexpr inline void finish(Pick& z,int k,int T,int D,const std::vector<P>& goal,
                   const std::vector<Recipe>& t,Watch& w){
    Round r;
    check_tape(t,goal,r,z.rhash,w);
    z.stock=accounts(k,T,t,w);
    w.poll("deadline-before-render");
    auto b=emit(t,z.stock,w);
    const auto [a,c]=r.bounds();
    const I base=1+I(D)*(z.stock.V-z.stock.H);
    z.lo=base+a;z.hi=base+c;
    need(a==c,"score-rounding-ambiguous");
    z.bhash=b.hash();
    w.poll("deadline-final");
    z.board=std::move(b);z.cost=z.lo;z.ready=true;z.stop="complete";
}
inline Pick solve(int K,int T,int D,const std::vector<P>& tube,const std::vector<P>& goal,
                  Watch& watch,std::vector<Recipe>* save_tape=nullptr,int brute_first=0){
    Pick z;
    try{
        watch.poll("deadline-before-plan");
        need(K==int(tube.size())&&1<=K&&K<=20&&!goal.empty()&&goal.size()<=HK,"case-shape");
        std::vector<Recipe> tape;tape.reserve(goal.size());
        {
            CountedGrid kd(tube,watch,z.grid);z.mesh=kd.mesh;
            for(const auto& goal:goal){
                if((z.done&15)==0)watch.poll("deadline-target");
                const auto x=kd.closest(goal);
                if(z.done<brute_first){
                    const auto y=kd.scan(goal);
                    need(x.p==y.p&&x.term==y.term&&x.n==y.n,"KD-versus-scan");
                }
                tape.push_back(x);++z.done;
            }
        }
        finish(z,K,T,D,goal,tape,watch);
        if(save_tape&&z.ready)*save_tape=std::move(tape);
    }catch(const Stop& e){z.stop=e.why;}
    catch(const std::bad_alloc&){z.stop="allocation";}
    z.charge=watch.charge;z.polls=watch.polls;
    return z;
}
template<class Solver>
Pick bounded(const Solver& s,Clock::time_point cut,bool fixed){
    const auto cv=[](const auto& a){
        P x{};
        for(int j=0;j<3;++j)x[j]=std::llround(a[j]*100000);
        return x;
    };
    Pick empty;
    if(!fixed && Clock::now()+std::chrono::milliseconds(3)>=cut){
        empty.stop="deadline-no-slot";return empty;
    }
    try{
        std::vector<P> tube,target;tube.reserve(s.k);target.reserve(s.h);
        for(const auto& x:s.tube)tube.push_back(cv(x));
        for(const auto& x:s.target)target.push_back(cv(x));
        Watch guard{cut,!fixed};
        return solve(s.k,s.t,s.d,tube,target,guard);
    }catch(const std::bad_alloc&){empty.stop="allocation-input";return empty;}
}
constexpr inline bool choose(const Pick& a,int arm,I old){
    return arm==2&&a.ready&&a.cost<old;
}
inline bool select(const Pick& a,int arm,I old,std::ostream& out,std::ostream& diag){
    const bool take=choose(a,arm,old);
    diag<<"Q16MEDIUM arm "<<arm<<" ready "<<a.ready<<" done "<<a.done
        <<" stop "<<a.stop<<" mesh "<<a.mesh<<" unique "<<a.unique<<" charge "<<a.charge<<" polls "<<a.polls
        <<" P "<<a.stock.P<<" B "<<a.stock.B<<" V "<<a.stock.V<<" O "<<a.stock.O<<" left "<<a.stock.left
        <<" score "<<a.cost<<" lower "<<a.lo<<" upper "<<a.hi<<" recipe "<<a.rhash<<" output "<<a.bhash
        <<" grid_init "<<a.grid.initialized<<" grid_count "<<a.grid.recipes
        <<" grid_prefix "<<a.grid.prefix<<" grid_scatter "<<a.grid.scatter
        <<" grid_merge "<<a.grid.merges<<" grid_tile "<<a.grid.tiles<<" grid_tile_points "<<a.grid.tile_build_points
        <<" grid_occupied "<<a.grid.occupied<<" grid_max_leaf "<<a.grid.max_leaf
        <<" grid_box "<<a.grid.box_tests<<" grid_visit "<<a.grid.tree_visits<<" grid_leaves "<<a.grid.leaves
        <<" grid_tile_test "<<a.grid.tiles_tested<<" grid_tile_pruned "<<a.grid.tiles_pruned
        <<" grid_point "<<a.grid.point_offers<<" grid_equal_pruned "<<a.grid.equal_prunes
        <<" grid_coincident "<<a.grid.coincident
        <<" old "<<old<<" chosen "<<take<<" actual "<<(take?a.cost:old)<<'\n';
    if(take)a.board.print(out);
    return take;
}
} // namespace q16medium48

static void print_fraction(std::ostream& out,const dose48::Plate& p){
    auto* dst=std::cout.rdbuf(out.rdbuf());p.print();std::cout.rdbuf(dst);
}
int main(int argc,char**argv) {
    using namespace split_reserve;
    assert(argc>=1&&argc<=4);
    const int work=argc>=3?atoi(argv[2]):0;
    assert(work>=0);
    const auto prefix=argc==4?std::string(argv[3]):std::string{};
    const std::string requested=argc==1?"q16-portfolio":argv[1];
    const int q16arm=requested=="q16-shadow"?1:requested=="q16-portfolio"?2:0;
    const int k6arm=requested=="k6-shadow"?1:(requested=="k6-portfolio"||q16arm)?2:0;
    const int k5arm=requested=="k5-shadow"?1:requested=="k5-q19"?2:(requested=="k5-portfolio"||k6arm)?3:0;
    const std::string choice=k5arm?"dual-portfolio":requested;
    const int dual=choice=="dual-shadow"?1:choice=="dual19"?2:choice=="dual-portfolio"?3:choice=="dual-probe19"?4:choice=="dual-probe38"?5:0;
    const std::string mode=dual?"render":choice;
    assert(mode=="old"||mode=="shadow"||mode=="render");
    const auto start=Clock::now();
    const auto timed_end=work?Clock::time_point::max():start+std::chrono::milliseconds(2400);
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Solver s;
    if(!(std::cin>>s.n>>s.k>>s.h>>s.t>>s.d))return 1;
    s.tube.resize(s.k);s.target.resize(s.h);
    for(auto& c:s.tube)for(auto& u:c)std::cin>>u;
    for(auto& c:s.target)for(auto& u:c)std::cin>>u;
    std::optional<k4dual48::Build> cross4;
    if(dual){
        cross4=k4dual48::construct(s,start,bool(work));
        if(dual>=4){
            const auto& q=dual==4?cross4->q19:cross4->q38;
            assert(q.score<LLONG_MAX);
            q.p.print(std::cout);std::cerr<<"K4DUALPROBE "<<q.score<<'\n';return 0;
        }
    }
    std::optional<k5pilot48::Both> k5candidate;
    if(k5arm&&s.k==5&&s.t>=k5pilot48::LIMIT)
        k5candidate.emplace(k5pilot48::build(s,start,bool(work)));
    std::optional<k6pilot48::Pick> k6candidate;
    if(k6arm&&k6pilot48::eligible(s.n,s.k,s.h,s.t))
        k6candidate.emplace(k6pilot48::build(s,start+std::chrono::milliseconds(160),bool(work),!prefix.empty()));
    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;
    dose48::Plate dose;
    int legacy_us=0,draw_us=0;
    if(s.k>=8&&s.t>=16000){
        const auto before=Clock::now();
        dose48::Plate request;
        request.N=s.n;request.K=s.k;request.H=s.h;request.T=s.t;request.D=s.d;
        request.tube=s.tube;request.target=s.target;
        auto got=dose48::plan(std::move(request),work?Clock::time_point::max():start+std::chrono::milliseconds(255));
        dose_score=got.first;
        if(dose_score<LLONG_MAX)dose=std::move(got.second);
        legacy_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-before).count();
    }
    const bool prepared=dose_score<LLONG_MAX;
    const long long dose_before=dose_score;
    std::optional<dose48::Plate> repaired;
    int saved=0;
    if(prepared&&mode!="old"){
        const auto before=Clock::now();
        auto q=dose;
        const auto b=strip48::size_of(q,true,true);
        assert(b.ops<=int(q.ops.size())&&b.pours<=q.pours);
        saved=q.pours-b.pours;
        proposed=dose_score-1LL*s.d*saved;
        strip48::emit_moving(q,b,true);
        repaired=std::move(q);
        draw_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-before).count();
    }
    const int trials=repaired?1:0,spent_us=draw_us;
    const auto deadline=timed_end;
    auto old=s.run(false);
    auto relax=s.run(true);
    if(relax.score<old.score)old=std::move(relax);
    auto reservoir=s.run_reservoir();
    if(reservoir.score<old.score)old=std::move(reservoir);
    auto base=old.score;
    Plan best;
    best.absolute=old.score;best.cells=old.capacity;best.stage=0;
    for(auto [op,w,k]:old.ops) {
        best.events.push_back({op,(w/(s.n/old.capacity))*s.n+(w%(s.n/old.capacity))*old.capacity,-1,k});
        best.pours+=op==1;
    }
    best.sum_error=double(old.score-1-1LL*s.d*(best.pours-s.h))/1e4;
    int done=0,mixed=0,called=0,new_mixed=0,warm_count=0;
    uint64_t candidate_trace=0x516562175a620ULL;
    const char* stop="finite-policy-limit";
    TailStats tail;
    long long before_finisher=best.absolute;
    long long warm=base;
    constexpr int arm=AHC048_ARM;
    terminal48::Stats terminal;refit48::Stat refit;remove48::Stat removal;
    constexpr int reserve=arm==6||arm==10?30:arm>6?AHC048_POST:0;
    const auto schedule_end=deadline-std::chrono::milliseconds(reserve);
    std::optional<q16medium48::Pick> q16candidate;
    // All three original greedy candidates above have already produced a legal fallback.
    if(q16arm&&q16medium48::eligible(s.n,s.k,s.h,s.t)){
        const auto cut=work?Clock::time_point::max():q16medium48::stop_at(deadline,Clock::now());
        q16candidate.emplace(q16medium48::bounded(s,cut,bool(work)));
    }
    if(arm) {
        const Engine palette(s.n,s.h,s.t,s.d,s.tube,s.target);
        auto measure=[&](Policy p,int mode,int tier,bool compare) {
            if(Clock::now()>=schedule_end){stop="deadline-before-policy";return false;}
            trace_add(candidate_trace,unsigned(p.cap));
            trace_add(candidate_trace,std::bit_cast<uint64_t>(p.credit));
            trace_add(candidate_trace,std::bit_cast<uint64_t>(p.speed));
            trace_add(candidate_trace,unsigned(mode));
            auto attempt=palette.run(p,mode,schedule_end);
            ++called;
            if(!attempt){trace_add(candidate_trace,0);stop="deadline-interrupted-policy";return false;}
            trace_add(candidate_trace,work?trace_plan(*attempt):uint64_t(attempt->absolute));
            ++done;if(mode)++mixed;
            if(!compare||attempt->absolute<best.absolute){
                if(mode&&attempt->absolute<best.absolute)++new_mixed;
                best=std::move(*attempt);
                best.stage=tier;
            }
            return true;
        };
        if(arm<=3) {
            measure({3,.65,6.},arm-1,arm,false);
        } else {
            // A good complete common palette is always protected before using
            // equal residual wall time for extra capacities and cost policies.
            for(int cap:{3,4,5,6,7,2}) {
                for(double lambda:{.65,.95,.35}) {
                    if(!measure({cap,lambda,6.},0,10,true))break;
                }
            }
            warm=best.absolute;warm_count=done;
            constexpr std::array<int,6> caps{4,6,3,5,7,2};
            for(int p=0;p<(work?work:(arm>=7?780:300));++p) {
                const int k=p/6;
                const int code=(37*k+11)%101;
                const Policy policy{caps[p%6],.20+.011*code,double(3+(k%6)*2)};
                if(!measure(policy,arm==5?2:0,arm==5?20:11,true))break;
            }
        }
    }
    before_finisher=best.absolute;
    if constexpr(arm>=16){
        constexpr int recipe=arm==16?2:arm==18?1:2;
        const auto now=Clock::now();
        const auto cap=deadline-std::chrono::milliseconds(arm==16?20:55);
        best=refit48::improve(best,s.n,s.h,s.d,s.tube,s.target,recipe,cap,refit);
        before_finisher=best.absolute;
    }
    if constexpr(arm>=19){
        const auto stop=deadline-std::chrono::milliseconds(arm==19?21:55);
        best=remove48::prune(best,s.n,s.h,s.d,s.tube,s.target,stop,removal);
        before_finisher=best.absolute;
    }
    if constexpr(arm>=7&&arm!=10&&arm!=16&&arm!=19){
        constexpr int win=arm==7||arm==11?0:arm==12?2:arm==13?3:arm==14||arm==15?4:1;
        constexpr int tailmode=arm==8||arm==14?0:arm==11?1:2;
        constexpr int merges=arm==11?0:21;
        best=terminal48::finish(best,s.n,s.h,s.d,s.tube,s.target,win,tailmode,
                       deadline-std::chrono::milliseconds(merges),terminal);
        before_finisher=best.absolute;
    }
    if(arm>=6 && arm!=11 && Clock::now()<deadline)
        best=finish_sealed_tails(best,s.n,s.h,s.t,s.d,s.tube,s.target,deadline,&tail);
#ifdef AHC048_TERMINAL_STATS
    std::cerr<<"TERMINAL "<<terminal.windows<<' '<<terminal.improved<<' '<<terminal.window_rows<<' '
         <<terminal.window_changes<<' '<<terminal.tail_rows<<' '<<terminal.tail_cols<<' '<<terminal.tail_changes<<' '
         <<terminal.drop_attempts<<' '<<terminal.drop_accepted<<' '<<terminal.pours_removed<<' '
         <<terminal.gain_windows<<' '<<terminal.gain_tail<<' '<<terminal.window_us<<' '<<terminal.tail_us<<'\n';
#endif
#ifdef AHC048_TERMINAL_STATS
    std::cerr<<"DROP "<<removal.tested<<' '<<removal.drops<<' '<<removal.W<<' '<<removal.gain<<' '<<removal.us<<'\n';
    std::cerr<<"REFIT "<<refit.pours<<' '<<refit.parts<<' '<<refit.trials<<' '<<refit.changed<<' '
             <<refit.pairs<<' '<<refit.links<<' '<<refit.gain<<' '<<refit.us<<'\n';
#endif
    const long long common=std::min(dose_score,best.absolute);
    const int common_pours=dose_score<best.absolute?dose.pours:best.pours;
    const bool selected=mode=="render"&&repaired&&proposed<common;
    std::cerr<<"TRACE048 fixed "<<work<<" warmed "<<warm_count<<" called "<<called<<" completed "<<done
        <<" candidate_hash "<<candidate_trace<<" integer_hash "<<trace_plan(best)
        <<" incumbent "<<best.absolute<<" finalist_events "<<best.events.size()
        <<" form "<<best.stage<<" stop "<<stop<<" dose_ready "<<(dose_before<LLONG_MAX)
        <<" suffix "<<tail.links<<" reassign "<<terminal.window_changes<<" refit "<<refit.changed<<'\n';
    std::cerr<<"RENDER048 legacy "<<prepared<<" moving "<<bool(repaired)
        <<" legacy_ops "<<(prepared?int(dose.ops.size()):-1)
        <<" moving_ops "<<(repaired?int(repaired->ops.size()):-1)
        <<" legacy_pours "<<(prepared?dose.pours:-1)<<" moving_pours "<<(repaired?repaired->pours:-1)
        <<" legacy_us "<<legacy_us<<" draw_us "<<draw_us
        <<" final_q "<<(selected?repaired->q:dose_score<best.absolute?dose.q:0)<<'\n';
    if(!prefix.empty()){
        if(prepared){std::ofstream a(prefix+".legacy.out");assert(a);print_fraction(a,dose);}
        if(repaired){std::ofstream a(prefix+".moving.out");assert(a);print_fraction(a,*repaired);}
        std::ofstream i(prefix+".integer.out");assert(i);print_integer(i,s.n,best);
        std::ofstream j(prefix+".common.out");assert(j);
        if(dose_score<best.absolute)print_fraction(j,dose);
        else print_integer(j,s.n,best);
    }
    if(selected){dose_score=proposed;dose=std::move(*repaired);}
    std::cerr<<"RUN048 dose "<<dose_before<<" integer "<<best.absolute<<" proposed "<<proposed
        <<" pairs "<<trials<<" saved "<<saved<<" selected "<<selected<<" common "<<common<<" common_pours "<<common_pours
        <<" spent_us "<<spent_us<<" actual "
        <<std::min(dose_score,best.absolute)<<" use_fraction "<<(dose_score<best.absolute)<<'\n';
    if(cross4){
        const auto& b=*cross4;
        const auto& c=(dual==3&&b.q38.score<b.q19.score)?b.q38:b.q19;
        const auto base=std::min(dose_score,best.absolute);
        const bool select=dual>=2&&c.score<base;
        std::cerr<<"K4DUAL arm "<<dual<<" old "<<base<<" applicable "<<b.eligible
          <<" q19 "<<b.q19.score<<" q38 "<<b.q38.score<<" q19_done "<<b.q19.done<<" q38_done "<<b.q38.done
          <<" q19_us "<<b.q19.us<<" q38_us "<<b.q38.us<<" prep_us "<<b.prep_us<<" build_us "<<b.total_us
          <<" chosen "<<(select?c.p.q:0)<<" selected_walls "<<(select?c.walls:0)
          <<" selected_wraps "<<(select?c.wraps:0)<<" selected_pours "<<(select?c.p.pours:0)
          <<" total_wall_us "<<k4dual48::usec(start,Clock::now())<<'\n';
        if(select){c.p.print(std::cout);return 0;}
    }
    if(k5candidate&&k5pilot48::select(*k5candidate,k5arm,std::min(dose_score,best.absolute)))return 0;
    if(k6candidate&&k6pilot48::select(*k6candidate,k6arm,std::min(dose_score,best.absolute),prefix))return 0;
    if(q16candidate&&q16medium48::select(*q16candidate,q16arm,std::min(dose_score,best.absolute),std::cout,std::cerr))return 0;
    if(dose_score<best.absolute){
        dose.print();
#ifdef AHC048_DIAGNOSTIC
        std::cerr<<"FRACTION "<<dose.q<<' '<<dose.used<<' '<<dose.pours<<' '<<dose_score<<' '<<best.absolute<<'\n';
#endif
        return 0;
    }
    print_integer(std::cout,s.n,best);
#ifdef AHC048_DIAGNOSTIC
    std::cerr<<"PAINT "<<best.absolute<<' '<<base<<' '<<warm<<' '<<done<<' '<<mixed<<' '
             <<called<<' '<<new_mixed<<' '<<best.stage<<' '<<best.cells<<' '
             <<best.pours<<' '<<best.pairs<<' '<<best.fractional<<' '<<best.fract_fusions<<' '
             <<tail.links<<' '<<before_finisher<<' '<<tail.candidates<<' '<<tail.positions<<'\n';
#endif
}
#endif
