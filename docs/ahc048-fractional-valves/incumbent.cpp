#pragma GCC optimize("O3")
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

#ifndef AHC048_ARM
#define AHC048_ARM 6
#endif
#ifndef AHC048_UNIT
int main() {
    using namespace split_reserve;
    const auto deadline=Clock::now()+std::chrono::milliseconds(2350);
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Solver s;
    if(!(std::cin>>s.n>>s.k>>s.h>>s.t>>s.d))return 1;
    s.tube.resize(s.k);s.target.resize(s.h);
    for(auto& c:s.tube)for(auto& u:c)std::cin>>u;
    for(auto& c:s.target)for(auto& u:c)std::cin>>u;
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
    int done=0,mixed=0,called=0,new_mixed=0;
    TailStats tail;
    long long before_finisher=best.absolute;
    long long warm=base;
    constexpr int arm=AHC048_ARM;
    const auto schedule_end=deadline-std::chrono::milliseconds(arm==6?30:0);
    if(arm) {
        const Engine palette(s.n,s.h,s.t,s.d,s.tube,s.target);
        auto measure=[&](Policy p,int mode,int tier,bool compare) {
            if(Clock::now()>=schedule_end)return false;
            auto attempt=palette.run(p,mode,schedule_end);
            ++called;
            if(!attempt)return false;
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
            warm=best.absolute;
            constexpr std::array<int,6> caps{4,6,3,5,7,2};
            for(int p=0;p<300;++p) {
                const int k=p/6;
                const int code=(37*k+11)%101;
                const Policy policy{caps[p%6],.20+.011*code,double(3+(k%6)*2)};
                if(!measure(policy,arm==5?2:0,arm==5?20:11,true))break;
            }
        }
    }
    before_finisher=best.absolute;
    if(arm==6 && Clock::now()<deadline)
        best=finish_sealed_tails(best,s.n,s.h,s.t,s.d,s.tube,s.target,deadline,&tail);
    const int bin=s.n/best.cells;
    for(int i=0;i<s.n;++i)for(int j=0;j<s.n-1;++j)
        std::cout<<((j+1)%best.cells==0||j+1>=best.cells*bin)<<(j+2==s.n?'\n':' ');
    for(int i=0;i<s.n-1;++i)for(int j=0;j<s.n;++j)
        std::cout<<1<<(j+1==s.n?'\n':' ');
    for(auto [op,a,b,k]:best.events) {
        std::cout<<op<<' '<<a/s.n<<' '<<a%s.n;
        if(op==1)std::cout<<' '<<k;
        if(op==4)std::cout<<' '<<b/s.n<<' '<<b%s.n;
        std::cout<<'\n';
    }
#ifdef AHC048_DIAGNOSTIC
    std::cerr<<"PAINT "<<best.absolute<<' '<<base<<' '<<warm<<' '<<done<<' '<<mixed<<' '
             <<called<<' '<<new_mixed<<' '<<best.stage<<' '<<best.cells<<' '
             <<best.pours<<' '<<best.pairs<<' '<<best.fractional<<' '<<best.fract_fusions<<' '
             <<tail.links<<' '<<before_finisher<<' '<<tail.candidates<<' '<<tail.positions<<'\n';
#endif
}
#endif
