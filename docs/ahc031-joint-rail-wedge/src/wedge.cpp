#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#define main ahc031_incumbent_main
#include "incumbent.cpp"
#undef main
#include "../library/window-wall-transition.hpp"
#include "../library/rail-subset-shortage.hpp"
namespace wedge31 {
using Raw=vector<vector<Box>>;
using Rail=railspatch31::Rail;
using V=vector<int>;
using Pair=array<V,2>;
using Key=array<int,5>;  // left, old split, right, top, height
constexpr int budget=24;
constexpr int day_cap=5;
constexpr int window_cap=8;
constexpr int dense=12000;
struct From{Rail a,b;};
struct Day{
    vector<Box> old;
    templates31::Walls walls;
    map<Key,From> patch;
};
struct Scene {vector<Day> days;};
struct Window {int axis,l,r;Key k;long long debt,rough;};
struct Entry{
    Pair labels,cuts;
    wall_window::State w;
    int coord;
};
struct Metrics{
    long long masks=0,cells=0,turns=0,fit=0,count=0,blocked=0;
    long long cpu=0,wall=0,local_gain=0;
    int windows=0,area_gain=0,moved=0,shift=0;
};

long long chosen_area(const Solver& s,int day,const Day& d,const From& f){
    long long q=0;
    for(auto r:{&f.a,&f.b})for(int i:r->ids)
        q+=100LL*max(0,s.area[day][i]-templates31::capacity(d.old[i]));
    return q;
}
Scene snapshots(const Solver& s,const Raw& old,int axis){
    Scene ans;
    for(int t=0;t<s.d;++t){
        Day q;q.old=old[t];
        if(axis)for(auto& b:q.old){swap(b.a,b.b);swap(b.c,b.d);}
        q.walls=templates31::walls(q.old,s.w,s.w);
        auto rails=railspatch31::scan(s,t,q.old,nullptr,nullptr);
        for(auto& a:rails)for(auto& b:rails){
            if(a.r!=b.x||a.y!=b.y||a.h!=b.h||a.ids.size()+b.ids.size()>12)continue;
            if(a.h<2||a.w()+b.w()<3)continue;
            q.patch.emplace(Key{a.x,a.r,b.r,a.y,a.h},From{a,b});
        }
        ans.days.push_back(std::move(q));
    }
    return ans;
}
wall_window::Walls only_inside(const templates31::Walls& in,const Key& k){
    const auto [L,_,R,T,H]=k;
    wall_window::Walls w;
    for(int a=0;a<2;++a){
        const int low=a?L:T,high=a?R:T+H,u=a?T:L,v=a?T+H:R;
        for(auto s:in[a])if(low<s.c&&s.c<high){
            auto x=max(u,s.l),y=min(v,s.r);
            if(x<y)w.push_back({a,s.c,x,y});
        }
    }
    return wall_window::canonical(std::move(w));
}
wall_window::Walls actual_local(const Pair& cuts,const Key& k,int b){
    const auto [L,_,R,T,H]=k;
    wall_window::Walls t{{1,b,T,T+H}};
    for(int y:cuts[0])t.push_back({0,y+T,L,b});
    for(int y:cuts[1])t.push_back({0,y+T,b,R});
    return wall_window::canonical(std::move(t));
}
int fit_width(const V& a,const V& id,int H,int high){
    auto ok=[&](int k){
        int s=0;
        for(int i:id)s+=(a[i]+k-1)/k;
        return s<=H;
    };
    if(!ok(high))return high+1;
    int low=0;
    while(high-low>1){int k=(high+low)/2;(ok(k)?high:low)=k;}
    return high;
}
struct Dem{
    V ids,values,order;unsigned old;
};
Dem demands(const Solver& s,int d,const Day& day,const From& src){
    Dem x; x.ids=src.a.ids;x.ids.insert(x.ids.end(),src.b.ids.begin(),src.b.ids.end());
    sort(x.ids.begin(),x.ids.end());
    x.values=rails31::values(s.area[d],x.ids);
    x.old=0;
    for(int j:src.a.ids)x.old|=1u<<(lower_bound(x.ids.begin(),x.ids.end(),j)-x.ids.begin());
    x.order.resize(x.ids.size());iota(x.order.begin(),x.order.end(),0);
    stable_sort(x.order.begin(),x.order.end(),[&](int u,int v){
        auto a=day.old[x.ids[u]],b=day.old[x.ids[v]];return pair{a.a+a.c,x.ids[u]}<pair{b.a+b.c,x.ids[v]};
    });
    return x;
}
V widths(const Solver& s,const Scene& e,const Window& w,const vector<Dem>& data){
    const auto [L,base,R,T,H]=w.k;
    set<int> a{base,base-1,base+1,base-3,base+3,base-7,base+7,base-15,base+15};
    V left,right;
    for(int d=w.l;d<w.r;++d){
        const auto& z=e.days[d].patch.at(w.k);
        const int p=L+fit_width(s.area[d],z.a.ids,H,R-L-1);
        const int q=R-fit_width(s.area[d],z.b.ids,H,R-L-1);
        left.push_back(p);right.push_back(q);
        for(int b:{p,q,(p+q)/2})for(int dv:{-1,0,1})a.insert(b+dv);
    }
    V ok{base};
    vector<tuple<long long,int,int>> eval;
    for(int b:a)if(L<b&&b<R&&b!=base){
        long long z=0;int d=0;
        for(const auto& d0:data){
            rail_subset::Strip left(d0.values,b-L),right(d0.values,R-b);
            unsigned all=(1u<<d0.ids.size())-1;
            z+=left.loss(d0.old,H)+right.loss(all^d0.old,H);++d;
        }
        eval.emplace_back(z,abs(b-base),b);
    }
    sort(eval.begin(),eval.end());
    // Keep the protected width and up to five distinct supported positions.
    for(auto [score,gap,b]:eval){if(ok.size()==6)break;ok.push_back(b);}
    return ok;
}
vector<unsigned> labels(const Dem& d,int a,int b,int H,int slots,Metrics& m){
    rail_subset::Strip f(d.values,a),g(d.values,b);
    const unsigned whole=(1u<<d.ids.size())-1;
    struct Rec{int loss,changes,load;unsigned mask;};
    vector<Rec> u;
    for(unsigned x=1;x<whole;++x){
        unsigned y=whole^x;
        if(popcount(x)>H||popcount(y)>H)continue;
        u.push_back({f.loss(x,H)+g.loss(y,H),popcount(x^d.old),abs(f.occupied(x)-g.occupied(y)),x});
    }
    m.masks+=u.size();
    assert(!u.empty());
    sort(u.begin(),u.end(),[](auto a,auto b){
        return tie(a.loss,a.changes,a.load,a.mask)<tie(b.loss,b.changes,b.load,b.mask);
    });
    vector<unsigned> r;
    for(auto z:u)if(z.loss==u.front().loss){
        if(r.size()==size_t(slots/2+1))break;
        if(r.empty()||find_if(r.begin(),r.end(),[&](auto k){return popcount(k)==popcount(z.mask);})==r.end())
            r.push_back(z.mask);
    }
    for(auto z:u){if(r.size()==size_t(slots))break;
        if(find(r.begin(),r.end(),z.mask)==r.end())r.push_back(z.mask);}
    assert(!r.empty());return r;
}
Pair permutation(const Dem& z,unsigned mask,int pattern){
    Pair q;
    for(int j:z.order)q[(mask>>j&1u)?0:1].push_back(z.ids[j]);
    if(pattern==1)for(auto& x:q)reverse(x.begin(),x.end());
    if(pattern==2)for(auto& x:q)sort(x.begin(),x.end());
    if(pattern==3)for(auto& x:q)sort(x.rbegin(),x.rend());
    return q;
}
Entry make(const Solver& s,const Scene& e,const Window& w,int day,int cut,Pair labels,int variant,
           int previous_area,int slack,Metrics& m){
    const auto [L,old,R,T,H]=w.k;
    const int l[2]={L,cut},r[2]={cut,R};
    Pair cs;
    int area=0;
    for(int a=0;a<2;++a){
        V reward(H+1);
        int deg=0;
        for(int h:{day-1,day+1}){
            if(h<0||h>=s.d)continue;
            if(variant%4==1&&h>day)continue;
            if(variant%4==2&&h<day)continue;
            if(variant%4==3)continue;
            ++deg;
            for(auto z:e.days[h].walls[0])if(T<z.c&&z.c<T+H)
                reward[z.c-T]+=2*max(0,min(r[a],z.r)-max(l[a],z.l));
        }
        auto want=rails31::values(s.area[day],labels[a]);
        assert(!want.empty()&&int(want.size())<=H);
        long long k=want.size();
        m.cells+=k==1?0:k*H-k*(k-1)/2;
        ++m.fit;
        cs[a]=rails31::exact(want,r[a]-l[a],H,reward,deg).second;
        area+=rails31::penalty(want,cs[a],r[a]-l[a],H);
    }
    const bool allowed=!(slack<dense&&area>previous_area);
    if(!allowed)++m.blocked;
    return Entry{std::move(labels),cs,{actual_local(cs,w.k,cut),area,allowed},cut};
}
Entry start(const Solver& s,const Day&e,int day,const Key&k){
    const auto& a=e.patch.at(k);
    Pair p{a.a.ids,a.b.ids},c{a.a.cuts,a.b.cuts};
    return {std::move(p),c,{actual_local(c,k,k[1]),int(chosen_area(s,day,e,a)),true},k[1]};
}
void put(vector<Box>& b,const Key& k,const Entry& w){
    const auto [x,base,r,y,h]=k;
    for(int z=0;z<2;++z){
        const int l=z?w.coord:x,u=z?r:w.coord;
        for(int i=0,p=0;i<int(w.labels[z].size());++i){
            const int end=i<int(w.cuts[z].size())?w.cuts[z][i]:h;
            b[w.labels[z][i]]={y+p,l,y+end,u};p=end;
        }
    }
}
struct Pick{int value=0;vector<Entry> plan;int area_diff=0,moved=0,shift=0,gain=0;};
Pick work(const Solver&s,const Scene& e,const Window& w,const V& choice,const vector<Dem>& d,int policy,Metrics& m){
    const auto [L,base,R,T,H]=w.k;
    const auto began=std::clock();
    const auto real=std::chrono::steady_clock::now();
    vector<Entry> incumbents;V slack;
    for(int t=w.l;t<w.r;++t){
        incumbents.push_back(start(s,e.days[t],t,w.k));
        slack.push_back(s.w*s.w-accumulate(s.area[t].begin(),s.area[t].end(),0));
        assert(incumbents.back().w.walls==only_inside(e.days[t].walls,w.k));
    }
    wall_window::Walls olda,oldb;
    if(w.l)olda=only_inside(e.days[w.l-1].walls,w.k);
    if(w.r<s.d)oldb=only_inside(e.days[w.r].walls,w.k);
    const auto *pre=w.l?&olda:nullptr,*next=w.r<s.d?&oldb:nullptr;
    int baseline=0;
    for(int t=0;t<int(incumbents.size());++t){
        const auto& v=incumbents[t].w;baseline+=v.unary;
        if(t)baseline+=wall_window::difference(incumbents[t-1].w.walls,v.walls);
        else if(pre)baseline+=wall_window::difference(*pre,v.walls);
    }
    if(next)baseline+=wall_window::difference(incumbents.back().w.walls,*next);
    Pick best{baseline,incumbents,0,0,0};
    const V b=policy==0?V{base}:choice;
    auto old_slots=m.count;
    for(int j=0;j<int(b.size());++j){
        int width=b[j],slots=budget/int(b.size())+(j<budget%int(b.size()));
        vector<vector<Entry>> options;
        vector<vector<wall_window::State>> z;
        for(int i=0;i<int(d.size());++i){
            const auto& cur=d[i];
            const unsigned all=(1u<<cur.ids.size())-1;
            auto& vec=options.emplace_back();auto& dst=z.emplace_back();
            if(width==base)vec.push_back(incumbents[i]);
            const auto masks=policy==1?vector<unsigned>{cur.old}:labels(cur,width-L,R-width,H,slots,m);
            for(int u=0;u<slots;++u){
                const auto mask=masks[u%masks.size()];
                const int style=(u/4)%4;
                auto membership=permutation(cur,mask,style);
                auto q=make(s,e,w,w.l+i,width,std::move(membership),u,incumbents[i].w.unary,slack[i],m);
                vec.push_back(std::move(q));++m.count;
            }
            for(auto& a:vec)dst.push_back(a.w);
        }
        auto q=wall_window::fit(z,pre,next);
        m.turns+=q.turns;
        if(q.cost<best.value){
            assert(q.route.size()==d.size());best={int(q.cost),{},0,0,width-base};
            for(int i=0;i<int(d.size());++i){
                const auto& v=options[i][q.route[i]];
                best.area_diff+=incumbents[i].w.unary-v.w.unary;
                best.moved+=v.w.walls!=incumbents[i].w.walls;
                best.plan.push_back(v);
            }
        }
    }
    assert(m.count-old_slots==budget*int(d.size()));
    best.gain=baseline-best.value;m.local_gain+=best.gain;++m.windows;
    m.cpu+=(std::clock()-began)*1000000LL/CLOCKS_PER_SEC;
    m.wall+=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-real).count();
    return best;
}

vector<Window> window_list(const Solver& s,const array<Scene,2>& cfg){
    vector<Window> all;
    for(int a=0;a<2;++a){
        const auto& v=cfg[a].days;
        for(int l=0;l<s.d-1;++l)for(const auto& [k,z]:v[l].patch){
            if(l&&v[l-1].patch.contains(k))continue;
            int h=l+1;
            while(h<s.d&&v[h].patch.contains(k))++h;
            for(int p=l;p+1<h;p+=max(1,day_cap-1)){
                const int r=min(h,p+day_cap);if(r-p<2)continue;
                long long area=0,wall=0;
                for(int t=p;t<r;++t){
                    const auto& f=v[t].patch.at(k);
                    area+=chosen_area(s,t,v[t],f);
                    if(t>p)wall+=wall_window::difference(only_inside(v[t-1].walls,k),only_inside(v[t].walls,k));
                }
                all.push_back({a,p,r,k,area,wall});
            }
        }
    }
    stable_sort(all.begin(),all.end(),[](auto a,auto b){return tie(a.debt,a.rough)>tie(b.debt,b.rough);});
    return all;
}
}
int main(int argc,char** argv){
    using namespace wedge31;
    if(argc!=4)return 1;
    std::ifstream f(argv[1]),o(argv[2]);
    Solver s;
    f>>s.w>>s.d>>s.n;assert(s.w==1000&&s.d>=5&&s.n>=5);
    s.area.assign(s.d,V(s.n));
    Raw b(s.d,vector<Box>(s.n));
    for(auto& a:s.area)for(int& v:a)f>>v;
    for(auto& z:b)for(auto& [a,c,d,e]:z)o>>a>>c>>d>>e;
    assert(f&&o);
    const auto baseline=railpath31::score(s,b);
    auto t=std::chrono::steady_clock::now();
    const std::array<Scene,2> cfg{snapshots(s,b,0),snapshots(s,b,1)};
    auto jobs=window_list(s,cfg);
    const int scanned=jobs.size();
    jobs.resize(min(window_cap,scanned));
    auto u=std::chrono::steady_clock::now();
    std::cout<<"INFO "<<scanned<<' '<<jobs.size()<<' '<<baseline<<' '
             <<std::chrono::duration_cast<std::chrono::microseconds>(u-t).count()<<'\n';
    std::array<Metrics,3> m;
    std::array<Raw,3> best{b,b,b};
    std::array<long long,3> score{baseline,baseline,baseline};
    int64_t width_us=0;
    for(const Window& w:jobs){
        const auto& e=cfg[w.axis];
        V trial_widths;
        vector<Dem> z;
        for(int d=w.l;d<w.r;++d)z.push_back(demands(s,d,e.days[d],e.days[d].patch.at(w.k)));
        auto from=std::chrono::steady_clock::now();
        trial_widths=widths(s,e,w,z);
        width_us+=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-from).count();
        for(int j=0;j<3;++j){
            const auto a=work(s,e,w,trial_widths,z,j,m[j]);
            Raw c=b;
            if(w.axis)railspatch31::transpose(c);
            for(int d=w.l;d<w.r;++d)put(c[d],w.k,a.plan[d-w.l]);
            if(w.axis)railspatch31::transpose(c);
            const auto final=railpath31::score(s,c);
            assert(final<=baseline&&baseline-final==a.gain);
            auto special=0;
            for(int d=w.l;d<w.r;++d){
                const int slack=s.w*s.w-accumulate(s.area[d].begin(),s.area[d].end(),0);
                if(slack<dense){
                    ++special;
                    assert(railspatch31::score_day(s,d,c[d])<=railspatch31::score_day(s,d,b[d]));
                }
            }
            std::cout<<"WINDOW "<<j<<' '<<w.axis<<' '<<w.l<<' '<<w.r<<' '<<w.k[1]<<' '<<trial_widths.size()<<' '
                     <<w.debt<<' '<<baseline-final<<' '<<a.area_diff<<' '<<a.moved<<' '<<a.shift<<' '<<special<<'\n';
            if(final<score[j]){
                score[j]=final;best[j]=std::move(c);
                m[j].area_gain=a.area_diff;m[j].moved=a.moved;m[j].shift=a.shift;
            }
        }
    }
    std::cout<<"WIDTH "<<width_us<<'\n';
    for(int j=0;j<3;++j){
        auto a=m[j];
        std::cout<<"ARM "<<j<<' '<<score[j]<<' '<<a.masks<<' '<<a.cells<<' '<<a.turns<<' '<<a.fit<<' '<<a.count<<' '
                 <<a.blocked<<' '<<a.cpu<<' '<<a.wall<<' '<<a.local_gain<<' '<<a.area_gain<<' '<<a.moved<<' '<<a.shift<<'\n';
        std::ofstream dst(std::string(argv[3])+"."+std::to_string(j));
        for(auto& row:best[j])for(auto [a,b,c,d]:row)dst<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
    }
    return 0;
}
