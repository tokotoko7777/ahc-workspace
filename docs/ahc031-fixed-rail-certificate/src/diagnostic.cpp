#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#define AHC031_TEST
#include "../../ahc031-joint-rail-wedge/src/incumbent.cpp"
#include "../../ahc031-joint-rail-wedge/library/rail-subset-shortage.hpp"
#include "fixed-rail-envelope.hpp"
namespace fs31 {
namespace fe=fixed_rail_envelope;
using Rail=railspatch31::Rail;
using Sol=vector<vector<Box>>;
using R=templates31::Walls;
using V=vector<int>;
struct View{Sol boxes;vector<R> walls;};
struct Job{int dir,day;Rail a,b;int old_penalty;};
struct Replace{int axis,day;long long gain=0;vector<pair<int,Box>> output;};
struct Counts{long long masks=0,progress=0,pruned=0,certified=0,unknown=0,fits=0;};
int compute_area(const Solver&s,int day,const View& v,const Rail&a,const Rail&b){
    int val=0;
    for(const auto*rail:{&a,&b})for(int x:rail->ids)
        val+=100*max(0,s.area[day][x]-templates31::capacity(v.boxes[day][x]));
    return val;
}
vector<Job> jobs(const Solver&s,const array<View,2>& view){
    vector<Job> out;
    for(int a=0;a<2;++a)for(int d=0;d<s.d;++d){
        const auto& v=view[a];
        if(railspatch31::score_day(s,d,v.boxes[d])<=0)continue;
        const auto r=railspatch31::scan(s,d,v.boxes[d],nullptr,nullptr);
        for(const auto& x:r)for(const auto& y:r){
            if(x.r!=y.x||x.y!=y.y||x.h!=y.h||x.ids.size()+y.ids.size()>12)continue;
            int old=compute_area(s,d,v,x,y);
            if(old>0)out.push_back({a,d,x,y,old});
        }
    }
    // At most as many day/pair opportunities as the earlier eight width
    // windows. Order by observed shortage, then canonical geometry.
    stable_sort(out.begin(),out.end(),[](const auto&a,const auto&b){return a.old_penalty>b.old_penalty;});
    return out;
}
Replace screen(const Solver&s,const View&v,const Job& j,Counts &m){
    const auto &a=j.a,&b=j.b;
    const int d=j.day,degree=(d>0)+(d+1<s.d),H=a.h;
    assert(b.h==H && b.y==a.y);
    const int left=a.w(),right=b.w();
    V labels=a.ids;
    labels.insert(labels.end(),b.ids.begin(),b.ids.end());
    sort(labels.begin(),labels.end(),[&](int x,int y){
        const auto l=v.boxes[d][x],r=v.boxes[d][y];
        return pair{l.a+l.c,x}<pair{r.a+r.c,y};
    });
    const V values=rails31::values(s.area[d],labels);
    const unsigned all=(1u<<labels.size())-1;
    rail_subset::Strip two[]={rail_subset::Strip(values,left),rail_subset::Strip(values,right)};
    V award[2];
    int k=0;
    for(auto r:{&a,&b}){
        auto& w=award[k++];
        w.assign(H+1,0);
        for(int h:{d-1,d+1})if(0<=h&&h<s.d)for(auto e:v.walls[h][0])
            if(r->y<e.c&&e.c<r->y+H)
                w[e.c-r->y]+=2*max(0,min(r->r,e.r)-max(r->x,e.l));
    }
    fe::CreditLimit u(award[0]),z(award[1]);
    long long incumbent=j.old_penalty + 1LL*degree*(left*a.cuts.size()+right*b.cuts.size());
    for(int x:a.cuts)incumbent-=award[0][x];
    for(int x:b.cuts)incumbent-=award[1][x];
    pair<long long,unsigned> best{incumbent,0};
    for(unsigned mask=1;mask<all;++mask){
        int k0=popcount(mask),k1=popcount(all^mask);
        if(k0>H||k1>H)continue;
        ++m.masks;
        const int pen=100*(two[0].loss(mask,H)+two[1].loss(all^mask,H));
        if(pen>=j.old_penalty)continue; // This arm addresses only area repair.
        ++m.progress;
        const auto range=fe::cost(pen,degree,left,k0-1,u,right,k1-1,z);
        if(range.excludes_strict_win(incumbent)){++m.pruned;continue;}
        if(!range.certifies_strict_win(incumbent)){++m.unknown;continue;}
        ++m.certified;best=min(best,pair{range.upper,mask});
    }
    Replace r{j.dir,d,0,{}};
    if(best.second==0)return r;
    long long cost=0;
    int area=0;
    for(int p=0;p<2;++p){
        const auto &rail=p?b:a;V ids;
        for(int i=0;i<int(labels.size());++i)if(p==!(best.second>>i&1u))ids.push_back(labels[i]);
        auto val=rails31::values(s.area[d],ids);
        auto h=fe::minimum_shortfall_lengths(val,rail.w(),H);++m.fits;
        int y=0;
        for(int i=0;i<int(h.size());++i){
            area+=100*max(0,val[i]-rail.w()*h[i]);
            Box q{rail.y+y,rail.x,rail.y+y+h[i],rail.r};
            y+=h[i];
            if(y<H)cost+=degree*rail.w()-award[p][y];
            if(j.dir){swap(q.a,q.b);swap(q.c,q.d);}
            r.output.emplace_back(ids[i],q);
        }
        assert(y==H);
    }
    cost+=area;assert(cost<=best.first&&best.first<incumbent&&area<j.old_penalty);
    return r.gain=incumbent-cost,std::move(r);
}
}
int main(int argc,char**argv){
    using namespace fs31;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 1;
    ifstream f(argv[1]),g(argv[2]);
    Solver s;f>>s.w>>s.d>>s.n;assert(s.w==1000&&s.d>=5&&s.n>=5);
    s.area.assign(s.d,V(s.n));
    Sol old(s.d,vector<Box>(s.n));
    for(auto&x:s.area)for(int&y:x)f>>y;
    for(auto&d:old)for(auto&[a,b,c,e]:d)g>>a>>b>>c>>e;
    assert(f&&g);
    const auto initial=railpath31::score(s,old);
    auto start=clock();
    array<View,2> vv{View{old,{}},View{old,{}}};
    railspatch31::transpose(vv[1].boxes);
    for(auto& v:vv)for(const auto& b:v.boxes)v.walls.push_back(templates31::walls(b,s.w,s.w));
    auto work=jobs(s,vv);
    const int avail=work.size();
    work.resize(min(32,avail));
    vector<Replace> proposal(s.d);Counts m;
    for(const auto& a:work){
        auto r=screen(s,vv[a.dir],a,m);
        if(r.gain>proposal[a.day].gain)proposal[a.day]=std::move(r);
    }
    // Same-parity days never change either of each other's adjacent days.
    long long totals[2]={};int changed=0;
    for(int d=0;d<s.d;++d)totals[d%2]+=proposal[d].gain;
    const int parity=totals[1]>totals[0];
    const auto end=clock();
    for(int d=parity;d<s.d;d+=2)if(proposal[d].gain){
        const auto a0=railspatch31::score_day(s,d,old[d]);
        for(auto [id,box]:proposal[d].output)old[d][id]=box;
        assert(railspatch31::score_day(s,d,old[d])<a0);
        ++changed;
    }
    const auto final=railpath31::score(s,old);
    assert(final+totals[parity]==initial);
    ofstream out(argv[3]);
    for(auto& row:old)for(auto [a,b,c,d]:row)out<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
    std::cout<<initial<<','<<final<<','<<avail<<','<<work.size()<<','<<m.masks<<','<<m.progress<<','<<m.pruned<<','
             <<m.certified<<','<<m.unknown<<','<<m.fits<<','<<changed<<','<<(end-start)*1000000LL/CLOCKS_PER_SEC<<'\n';
    return 0;
}
