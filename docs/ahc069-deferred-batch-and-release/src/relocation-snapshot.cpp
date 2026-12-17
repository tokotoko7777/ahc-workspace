#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#define main ahc069_incumbent_main
#include "incumbent.cpp"
#undef main
#include "../library/small-disjoint-assignment.hpp"

namespace relocation {
struct P{Region reg;int top=50,bot=-1;std::array<U,50> row{};int contact=0;};
struct Stats{int old_calls=0,considered=0,cap=0,sites=0,two=0,three=0,greedy_only=0,joint_only=0;
             std::uint64_t cells_scan=0,branch=0;};

bool overlay(const P& a,const P& b){
    for(int y=std::max(a.top,b.top);y<=std::min(a.bot,b.bot);++y)
        if(a.row[y]&b.row[y])return true;
    return false;
}
P build(Pro& p,const Region& r,int c){
    P ans;ans.reg=r;ans.contact=c;
    for(int x:p.cells(r)){
        const int u=x/50,v=x%50;
        ans.row[u]|=U(1)<<v;ans.top=std::min(ans.top,u);ans.bot=std::max(ans.bot,u);
    }
    return ans;
}
using Lists=std::array<std::vector<P>,4>;
static bool free_region(const Pro& p,const Region& r){
    const auto& row=p.blocked[r.orientation];
    const U main=Park::bits(r.w)<<r.col,tail=Park::bits(r.tail)<<(r.col+(r.right?r.w-r.tail:0));
    const int special=r.top?r.row:r.row+r.h-1;
    for(int y=r.row;y<r.row+r.h;++y)if(row[y]&(y==special?tail:main))return false;
    return true;
}

std::vector<P> pick(Pro& p,int group,Stats& s){
    const auto& g=p.groups[group];const int period=g.worst;
    p.valid_regions(g.size);
    struct Short{Region r;int val;};
    std::array<std::vector<Short>,25> area;
    for(const Region& r:p.grass[g.size]){
        if(r.length>period)continue;
        ++s.cells_scan;
        if(!free_region(p,r))continue;
        const int x=r.row+r.h/2,y=r.col+r.w/2;
        const int box=(r.orientation?y:x)/10*5+(r.orientation?x:y)/10;
        assert(0<=box&&box<25);
        auto& item=area[box];
        const int score=p.compact_contact(r);
        if(item.size()==3&&item.back().val>score)continue;
        const auto last=std::find_if(item.begin(),item.end(),[&](const Short& z){
            const int a=z.r.orientation?z.r.col:z.r.row,b=z.r.orientation?z.r.row:z.r.col;
            const int c=r.orientation?r.col:r.row,d=r.orientation?r.row:r.col;
            return abs(a-c)+abs(b-d)<3;
        });
        if(last!=item.end()){
            if(last->val>=score)continue;
            item.erase(last);
        }
        const auto loc=std::find_if(item.begin(),item.end(),[&](const Short& a){return a.val<score;});
        item.insert(loc,{r,score});
        if(item.size()>3)item.pop_back();
    }
    // Preserve at least one physical anchor per 10×10 prior bucket before
    // giving its runner-up places to the same area. Deduplicate exact cells
    // after transforming every rotated rectangle into physical row masks.
    std::vector<P> ans;
    for(int j=0;j<3&&ans.size()<36;++j){
        std::vector<Short> layer;
        for(auto& a:area)if(j<int(a.size()))layer.push_back(a[j]);
        std::stable_sort(layer.begin(),layer.end(),[](const auto& a,const auto& b){return a.val>b.val;});
        for(auto a:layer){
            P v=build(p,a.r,a.val);
            if(std::any_of(ans.begin(),ans.end(),[&](const auto& z){return z.row==v.row;}))continue;
            ans.push_back(std::move(v));
            if(ans.size()>=36)break;
        }
    }
    return ans;
}
static bool greedy(const Lists& x,int n){
    std::array<int,4> z{0,1,2,3};
    std::array<int,4> put{};
    do{
        for(int alt=0;alt<std::min<int>(2,x[z[0]].size());++alt){
            put[0]=alt;
            int i=1;
            for(;i<n;++i){
                int k=0;
                for(;k<int(x[z[i]].size());++k){
                    bool ok=true;
                    for(int j=0;j<i;++j)if(overlay(x[z[j]][put[j]],x[z[i]][k])){ok=false;break;}
                    if(ok)break;
                }
                if(k==int(x[z[i]].size()))break;
                put[i]=k;
            }
            if(i==n)return true;
        }
    }while(std::next_permutation(z.begin(),z.begin()+n));
    return false;
}
static small_disjoint::Verdict<4> joint(const Lists& x,int n){
    std::array<std::vector<small_disjoint::Option<4>>,4> y;
    for(int j=0;j<n;++j)y[j].resize(x[j].size());
    for(int j=0;j<n;++j)for(int k=j+1;k<n;++k){
        for(int a=0;a<int(x[j].size());++a)for(int b=0;b<int(x[k].size());++b)
            if(overlay(x[j][a],x[k][b])){
                y[j][a].conflicts[k]|=1ULL<<b;y[k][b].conflicts[j]|=1ULL<<a;
            }
    }
    return small_disjoint::solve<4>(y,n,18000,true);
}

std::vector<Pro::SetTrial> shortlist(Pro& p,int id,int now){
    auto& g=p.groups[id];p.valid_regions(g.size);
    const int allowed=std::min(90,11+g.size*2/3);
    auto jumps=p.row_jumps();
    std::vector<Pro::SetTrial> top;
    long long fee[128]{};
    for(const auto& q:p.grass[g.size]){
        std::array<int,4> ids{-1,-1,-1,-1};
        int n=p.distinct_owners(q,3,allowed,jumps,ids);
        if(n<=0)continue;
        if(!fee[q.length])fee[q.length]=p.exact(g,q.length);
        long long z=fee[q.length];
        for(int a=0;a<n;++a){
             const int j=ids[a];
             if(p.groups[j].end<=now+30||p.milli_cost[j]>=g.value/2){z=0;break;}
             z-=p.milli_cost[j];
        }
        if(z<=0)continue;
        Pro::SetTrial o{q,ids,uint8_t(n),z};
        auto cmp=[](const auto& a,const auto& b){return std::pair{a.bound,-a.n}>std::pair{b.bound,-b.n};};
        if(top.size()==15&&!cmp(o,top.back()))continue;
        auto s=std::find_if(top.begin(),top.end(),[&](const auto& p){
            const int px=p.p.orientation?p.p.col:p.p.row,py=p.p.orientation?p.p.row:p.p.col;
            const int qx=q.orientation?q.col:q.row,qy=q.orientation?q.row:q.col;
            return p.who==ids&&std::abs(px-qx)+std::abs(py-qy)<7;
        });
        if(s!=top.end()){if(!cmp(o,*s))continue;top.erase(s);}
        top.insert(std::lower_bound(top.begin(),top.end(),o,cmp),o);
        if(top.size()>15)top.pop_back();
    }
    return top;
}

static std::array<long long,3> run(Pro& p,int id,int now,Stats& stat){
    auto choices=shortlist(p,id,now);
    Result old;
    for(const auto& r:choices)if(r.bound>old.profit){
        ++stat.old_calls;p.try_many(id,r,old,Clock::time_point::max(),1);
    }
    long long choice_g=old.profit,choice_e=old.profit;
    for(const auto& r:choices){
        // One-group branch remains the same for both arms. The only changed
        // question is how two or three original chosen blockers are rehomed.
        if(r.n<2||r.bound<=std::min(choice_g,choice_e))continue;
        ++stat.considered;stat.two+=r.n==2;stat.three+=r.n==3;
        auto arrive=p.cells(r.p);
        for(int i=0;i<r.n;++i)p.occupy(p.groups[r.who[i]].cells,-1);
        p.occupy(arrive,id);
        Lists lists;
        for(int i=0;i<r.n;++i){
            lists[i]=pick(p,r.who[i],stat);stat.sites+=lists[i].size();
        }
        const bool had=greedy(lists,r.n);
        const auto witness=joint(lists,r.n);
        stat.branch+=witness.calls;
        if(!witness.found&&!witness.complete)++stat.cap;
        if(had)choice_g=std::max(choice_g,r.bound);
        if(witness.found){
            choice_e=std::max(choice_e,r.bound);
            std::array<U,50> taken{};
            for(int k=0;k<r.n;++k){
                const auto w=lists[k].at(witness.chosen[k]);
                const auto& a=p.groups[r.who[k]];
                auto c=p.cells(w.reg);
                assert(int(c.size())==a.size&&w.reg.length<=a.worst&&free_region(p,w.reg));
                for(int y=w.top;y<=w.bot;++y){assert(!(taken[y]&w.row[y]));taken[y]|=w.row[y];}
                assert(p.exact(a,a.worst)==p.exact(a,std::max(a.worst,w.reg.length)));
            }
        }
        stat.greedy_only+=had&&!witness.found;stat.joint_only+=witness.found&&!had;
        p.occupy(arrive,-1);
        for(int i=0;i<r.n;++i)p.occupy(p.groups[r.who[i]].cells,r.who[i]);
    }
    return {old.profit,choice_g,choice_e};
}
}
int main(){
    using namespace relocation;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Pro p;
    if(!p.ready())return 1;
    int id,now,end,size,value,old_a,old_n,k;long long orig;
    if(!(std::cin>>id>>now>>end>>size>>value>>old_a>>old_n>>orig>>k))return 1;
    p.groups[id]={end,size,value,0,{}};
    for(int m=0;m<k;++m){
        int u,t,s,v,l;std::cin>>u>>t>>s>>v>>l;
        assert(0<=u&&u<id&&t>now&&l>0);
        auto& g=p.groups[u];g={t,s,v,l,{}};
        p.milli_cost[u]=std::max(1LL,(p.r1000*1LL*v+500)/1000);
        for(int j=0;j<s;++j){
            int a,b;std::cin>>a>>b;assert(0<=a&&a<50&&0<=b&&b<50);
            assert(!(p.blocked[0][a]>>b&1U));g.cells.push_back(a*50+b);
            p.occupy(std::vector<int>{a*50+b},u);
        }
    }
    if(p.free<size||p.find(size).length){std::cout<<"SKIP\n";return 0;}
    const auto old=p.owner;const auto occ=p.blocked;
    const int free=p.free;
    Stats s;
    auto r=run(p,id,now,s);
    assert(p.owner==old&&p.blocked==occ&&p.free==free);
    std::cout<<old_a<<' '<<old_n<<' '<<orig<<' '<<r[0]<<' '<<r[1]<<' '<<r[2]
      <<' '<<s.old_calls<<' '<<s.considered<<' '<<s.sites<<' '<<s.cells_scan<<' '<<s.branch
      <<' '<<s.cap<<' '<<s.two<<' '<<s.three<<' '<<s.greedy_only<<' '<<s.joint_only<<'\n';
}
