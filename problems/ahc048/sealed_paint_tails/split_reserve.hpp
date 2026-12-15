#pragma once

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
