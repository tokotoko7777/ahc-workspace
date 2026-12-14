#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>
using namespace std;
using Clock=chrono::steady_clock;
constexpr int P=5500,MAXK=100, D=10, BINS=2601, RANGE=10000, HT=16384;
#ifndef AHC012_REPLACEMENT
#define AHC012_REPLACEMENT 0
#endif
#ifndef AHC012_TOTAL_MS
#define AHC012_TOTAL_MS 2710
#endif
#ifndef AHC012_GRID_MS
#define AHC012_GRID_MS 2240
#endif

struct Fruit {int x,y;};
struct Cut { int a,b,c; bool operator==(const Cut&)const=default; };
struct OrderItem {int val,id;};
struct Input {
    int n=0,k=0,demand[11]{},total=0;
    Fruit pt[P]{};
    OrderItem axis[2][P];
    int starts[2][2*RANGE+1];
    void prep(){
        for(int d=0;d<2;++d){
            auto* order=axis[d];
            for(int i=0;i<n;++i)order[i]={d?pt[i].y:pt[i].x,i};
            sort(order,order+n,[](const auto& a,const auto& b){return a.val!=b.val?a.val<b.val:a.id<b.id;});
            int j=0;
            for(int x=-RANGE;x<=RANGE;++x){
                while(j<n&&order[j].val<=x)++j;
                starts[d][x+RANGE]=j;
            }
        }
    }
    void read(){
        cin>>n>>k;
        if(n<=0||n>P||k<=0||k>MAXK)throw runtime_error("invalid input");
        for(int j=1;j<=D;++j){cin>>demand[j];total+=demand[j];}
        for(int i=0;i<n;++i)cin>>pt[i].x>>pt[i].y;
        prep();
    }
};
struct Stats {
    int f[11]{};
    int served=0;
    [[gnu::always_inline]] inline void shrink(const int* a,int size) {
        if(1<=size && size<=D)served-=f[size]--<=a[size];
        const int r=size-1;
        if(1<=r && r<=D)served+=f[r]++<a[r];
    }
    [[gnu::always_inline]] inline void grow(const int* a,int size) {
        if(1<=size && size<=D)served-=f[size]--<=a[size];
        const int r=size+1;
        if(r<=D)served+=f[r]++<a[r];
    }
    [[gnu::always_inline]] inline void add(const int* a,int size) {
        if(1<=size && size<=D)served+=f[size]++<a[size];
    }
};

struct Grid {
    int boundary[2][MAXK]{}, cols[2]{}, stride[2]{};
    int key[P],size[BINS];
    Stats h;
    void init(const Input& g,int s,mt19937& rnd){init(g,s,s,rnd);}
    void init(const Input& g,int sx,int sy,mt19937& rnd) {
        cols[0]=sx;cols[1]=sy;stride[0]=1;stride[1]=sx+1;
        h={};
        fill_n(size,(sx+1)*(sy+1),0);
        for(int d=0;d<2;++d) {
            int s=cols[d];
            int jitter=10000/max(1,s)/6;
            for(int j=1;j<=s;++j)boundary[d][j-1]=-10000+20000*j/(s+1)+int(rnd()%(2*jitter+1))-jitter;
        }
        for(int i=0;i<g.n;++i){
            const int x=lower_bound(boundary[0],boundary[0]+sx,g.pt[i].x)-boundary[0];
            const int y=lower_bound(boundary[1],boundary[1]+sy,g.pt[i].y)-boundary[1];
            key[i]=x+(sx+1)*y; ++size[key[i]];
        }
        for(int i=0;i<(sx+1)*(sy+1);++i)h.add(g.demand,size[i]);
    }
    void move_cut(const Input& g,int d,int q,int now) {
        const int old=boundary[d][q];assert(old!=now);
        int l=g.starts[d][RANGE+min(now,old)],r=g.starts[d][RANGE+max(now,old)];
        int shift=now>old?-stride[d]:stride[d];
        const auto* events=g.axis[d];const int* a=g.demand;
        for(int t=l;t<r;++t){
            int& p=key[events[t].id];
            h.shrink(a,size[p]);--size[p];
            p+=shift;
            h.grow(a,size[p]);++size[p];
        }
        boundary[d][q]=now;
    }
    vector<Cut> cuts()const{
        vector<Cut> out;out.reserve(cols[0]+cols[1]);
        for(int d=0;d<2;++d)for(int i=0;i<cols[d];++i)
            out.push_back({d==0,d==1,boundary[d][i]});
        return out;
    }
};
struct Layout {vector<Cut> lines;Stats h;int64_t iterations=0;};

Layout make_grid(const Input& g,Clock::time_point start,Clock::time_point stop){
    Grid board;
    Layout best;best.h.served=-1;
    mt19937 rng(120432);
    constexpr int restarts=6;
    constexpr double scale[restarts]={.94,1.02,1.10,.88,.99,1.16};
    for(int j=0;j<restarts;++j){
        const auto begin=Clock::now();if(begin>=stop)break;
        const auto end=start+(stop-start)*(j+1)/restarts;
        const int dim=clamp(int(lround(sqrt(4.0*g.total/3.14159265358979323846)*scale[j])),3,g.k/2);
        int nx=dim,ny=dim;
        if(j>=3) {
            // Keep nominal cell area from the old symmetric scale; spend more
            // of the same 100-cut budget on one family. A transversal now
            // couples fewer strips, reducing damage to other counted cells.
            constexpr double narrow[3]={.42,.58,.32};
            const int cells=(dim+1)*(dim+1);
            int h=clamp(int(lround((dim+1)*narrow[j-3]))-1,3,dim);
            auto wide=[&](int y){return max(3,int(lround(double(cells)/(y+1)))-1);};
            while(h<dim&&h+wide(h)>g.k)++h;
            int w=min(g.k-h,wide(h));
            if(j==4)nx=h,ny=w;
            else nx=w,ny=h;
        }
        board.init(g,nx,ny,rng);
        auto save=[&]{
            if(board.h.served>best.h.served){best.h=board.h;best.lines=board.cuts();}
        };
        save();
        double temp=2.5;int jump=500;
        for(int it=0;;++it){
            if((it&127)==0){
                auto now=Clock::now();
                if(now>=end||best.h.served==g.total)break;
                double frac=double((now-begin).count())/(end-begin).count();
                temp=2.5*pow(.075,max(0.,frac));
                jump=120+int(580*max(0.,1.-frac));
            }
            int d=rng()%2,q=rng()%board.cols[d],old=board.boundary[d][q];
            int lo=q?board.boundary[d][q-1]+1:-RANGE;
            int hi=q+1<board.cols[d]?board.boundary[d][q+1]-1:RANGE;
            int range=rng()%6==0?1600:jump;
            int now=clamp(old+int(rng()%(2*range+1))-range,lo,hi);
            if(now==old)continue;
            int before=board.h.served;
            ++best.iterations;
            board.move_cut(g,d,q,now);
            if(board.h.served>=before||generate_canonical<double,32>(rng)<exp((board.h.served-before)/temp))
                save();
            else board.move_cut(g,d,q,old);
        }
        if(best.h.served==g.total)break;
    }
    return best;
}

struct Bits {uint64_t a,b;bool operator==(const Bits&)const=default;};
Bits toggled(Bits x,int k){
    if(k<64)x.a^=1ULL<<k;else x.b^=1ULL<<(k-64);
    return x;
}
static uint64_t hash_key(Bits x){
    uint64_t z=x.a*0xd6e8feb86659fd93ULL ^ (x.b*0xa0761d6478bd642fULL);
    z^=z>>32;z*=0xe9846af9b1a615dULL;return z^(z>>32);
}
struct Clusters {
    Bits sig[P];
    int count[P],point_group[P],tab[HT];
    int groups=0;
    int lookup(Bits x)const{
        uint64_t slot=hash_key(x)&(HT-1);
        while(tab[slot]>=0 && !(sig[tab[slot]]==x))slot=(slot+1)&(HT-1);
        return tab[slot];
    }
    void build(const Input& g,const vector<Cut>& cuts){
        groups=0;fill_n(tab,HT,-1);
        const auto *p=cuts.data();
        const int n=cuts.size();
        for(int i=0;i<g.n;++i){
            const int x=g.pt[i].x,y=g.pt[i].y;
            Bits b{0,0};
            for(int j=0;j<n;++j)if(p[j].a*x+p[j].b*y>p[j].c)b=toggled(b,j);
            uint64_t s=hash_key(b)&(HT-1);
            while(tab[s]>=0 && !(sig[tab[s]]==b))s=(s+1)&(HT-1);
            int idx=tab[s];
            if(idx<0){
                idx=tab[s]=groups++;sig[idx]=b;count[idx]=0;
            }
            ++count[idx];point_group[i]=idx;
        }
    }
    Stats erase(int cut,const int* a,int* leader,int* mass)const{
        Stats h;
        fill_n(mass,groups,0);
        for(int j=0;j<groups;++j){
            int other=lookup(toggled(sig[j],cut));
            int q=other<0?j:min(j,other);
            leader[j]=q;mass[q]+=count[j];
        }
        for(int j=0;j<groups;++j)h.add(a,mass[j]);
        return h;
    }
    Stats stats(const int* a)const{
        Stats h;
        for(int i=0;i<groups;++i)h.add(a,count[i]);
        return h;
    }
};
struct Direction {
    int a=0,b=0;
    OrderItem order[P];
    void init(const Input& g,int qa,int qb){
        a=qa;b=qb;
        for(int i=0;i<g.n;++i)order[i]={a*g.pt[i].x+b*g.pt[i].y,i};
        sort(order,order+g.n,[](const auto& x,const auto& y){return x.val!=y.val?x.val<y.val:x.id<y.id;});
    }
};
struct Finder {
    int low[P],high[P],point[P];
    int events=0;
    struct Peak {Stats h;int c=0;bool split=false;};
    Peak sweep(const Input& g,const Direction& d,const Clusters& packed,const int* group,const Stats& old) {
        const int G=packed.groups;
        fill_n(low,G,0);copy_n(group,G,high);
        Stats h=old;
        Peak best{h,0,false};
        const auto* e=d.order;
        const auto* a=g.demand;
        for(int i=0;i<g.n;){
            int t=e[i].val;
            do{
                int z=point[e[i].id];++events;
                h.shrink(a,high[z]);--high[z];
                h.grow(a,low[z]);++low[z];
                ++i;
            }while(i<g.n&&e[i].val==t);
            if(i<g.n && h.served>best.h.served)best={h,t,true};
        }
        return best;
    }
};

struct FinishStats {int moves=0,slants=0,sweeps=0,removals=0,events=0;};

FinishStats exchange_cuts(const Input& g,Layout& best,Clock::time_point end,bool tilt) {
    FinishStats out;
    if(best.h.served>=g.total || Clock::now()>=end)return out;
    // Small angles modify each strip differently without forcing an entire
    // diagonal family. Signs are all evaluated over the whole arrangement.
    vector<Direction> dirs(tilt?18:2);
    dirs[0].init(g,1,0);dirs[1].init(g,0,1);
    if(tilt){
        int slot=2;
        for(int scale:{64,32,16,8})for(int s:{-1,1}){
            dirs[slot++].init(g,scale,s);
            dirs[slot++].init(g,s,scale);
        }
    }
    Clusters cls;
    Finder work;
    int group[P],lead[P];
    while(Clock::now()<end&&best.h.served<g.total){
        cls.build(g,best.lines);
        const auto actual=cls.stats(g.demand);
        if(actual.served!=best.h.served)throw runtime_error("wrong current partition");
        vector<pair<int,int>> priority;
        for(int j=0;j<int(best.lines.size());++j)
            priority.push_back({-cls.erase(j,g.demand,lead,group).served,j});
        sort(priority.begin(),priority.end());
        int wanted=actual.served,del=-1;
        Cut insertion{};
        Stats keep=actual;
        for(auto [rank,j]:priority){
            if(Clock::now()>=end || wanted==g.total)break;
            auto h=cls.erase(j,g.demand,lead,group);
            const Cut c=best.lines[j];
            ++out.removals;
            if(h.served>wanted) {
                // Removing an over-cut boundary may itself be sufficient.
                wanted=h.served;del=j;keep=h;insertion={};
            }
            for(int i=0;i<g.n;++i)work.point[i]=lead[cls.point_group[i]];
            for(int i=0;i<int(dirs.size())&&wanted<g.total;++i){
                if(i>=2 && ((abs(c.a)>abs(c.b)) != (abs(dirs[i].a)>abs(dirs[i].b))))continue;
                if(Clock::now()>=end)break;
                const auto seen=work.sweep(g,dirs[i],cls,group,h);
                ++out.sweeps;
                if(seen.split&&seen.h.served>wanted){
                    wanted=seen.h.served;del=j;keep=seen.h;
                    insertion={dirs[i].a,dirs[i].b,seen.c};
                }
            }
        }
        if(del<0)break;
        ++out.moves;
        if(insertion.a||insertion.b){
            best.lines[del]=insertion;
            out.slants+=(insertion.a!=0&&insertion.b!=0);
        }else best.lines.erase(best.lines.begin()+del);
        best.h=keep;
    }
    out.events=work.events;return out;
}

array<long long,4> endpoints(Cut p) {
    const long long a=p.a,b=p.b,c=p.c;
    const long long x=(abs(a)==1?a:0),y=(x?0:b);
    if(a*x+b*y!=1)throw runtime_error("expected small primitive normal");
    constexpr long long Q=1000000;
    return {c*x+Q*b,c*y-Q*a,(c+1)*x-Q*b,(c+1)*y+Q*a};
}

#ifndef AHC012_NO_MAIN
int main(){
    auto start=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Input g;g.read();
    constexpr int arm=AHC012_REPLACEMENT;
    constexpr int ms=arm==0?AHC012_TOTAL_MS:AHC012_GRID_MS;
    Layout out=make_grid(g,start,start+chrono::milliseconds(ms));
    int frozen=out.h.served;Stats raw=out.h;
    const auto improve_start=Clock::now();
    FinishStats stat;
    if constexpr(arm!=0)stat=exchange_cuts(g,out,start+chrono::milliseconds(AHC012_TOTAL_MS),arm==1);
    const double finish_ms=chrono::duration<double,milli>(Clock::now()-improve_start).count();
    auto verify=make_unique<Clusters>();
    verify->build(g,out.lines);
    const Stats ans=verify->stats(g.demand);
    if(ans.served!=out.h.served || !equal(ans.f+1,ans.f+11,out.h.f+1))throw runtime_error("exact histogram mismatch");
    cout<<out.lines.size()<<'\n';
    int tilts=0;
    for(auto cut:out.lines){
        auto [x,y,u,v]=endpoints(cut);
        cout<<x<<' '<<y<<' '<<u<<' '<<v<<'\n';
        tilts+=(cut.a!=0&&cut.b!=0);
    }
    cerr<<"{\"served\":"<<out.h.served<<",\"frozen\":"<<frozen<<",\"iters\":"<<out.iterations
        <<",\"moves\":"<<stat.moves<<",\"slants\":"<<stat.slants<<",\"tilted_final\":"<<tilts
        <<",\"sweeps\":"<<stat.sweeps<<",\"removals\":"<<stat.removals<<",\"events\":"<<stat.events
        <<",\"finish_ms\":"<<finish_ms<<",\"hist\":[";
    for(int i=1;i<=D;++i)cerr<<(i>1?",":"")<<ans.f[i];
    cerr<<"],\"frozen_hist\":[";
    for(int i=1;i<=D;++i)cerr<<(i>1?",":"")<<raw.f[i];
    cerr<<"]}\n";
}
#endif
