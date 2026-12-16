#ifndef AHC017_B21
#define AHC017_B21 0
#endif
#ifndef AHC017_B21_PERIOD
#define AHC017_B21_PERIOD 13
#endif
#ifndef AHC017_B21_TRIES
#define AHC017_B21_TRIES 12
#endif
#ifndef AHC017_B21_TRACE
#define AHC017_B21_TRACE 0
#endif
namespace asym21 {
struct Counts{
    int trigger=0,no_capacity=0,no_extra=0,bad_target=0,cycle=0,dual_open=0,
        no_victim=0,exact=0,valid=0,accepted=0,root_skips=0;
    I64 gains=0;
};
static Counts prof;
struct Holes : DualDayIndex {
    std::vector<int> pe;
    void setup(const Roads& r,const std::vector<std::pair<int,int>>& xy) {
        build(r.e,xy);pe.resize(faces.size()?adj.size():0);
    }
    // Closed primal edges form a dual forest. Find its unique path while
    // adding one temporary edge and/or removing two existing edges.
    bool path(const std::vector<int>& x,int day,int s,int t,int plus,int minusA,int minusB,
              std::vector<int>* old_edges){
        if(old_edges)old_edges->clear();
        if(s==t)return true;
        ++stamp;queue[0]=s;seen[s]=stamp;int count=1;
        pe[s]=-1;
        int end=0;
        for(int i=0;i<count&&seen[t]!=stamp;++i){
            const int u=queue[i];
            for(const auto [v,e]:adj[u]){
                if(e==minusA||e==minusB||(e!=plus&&x[e]!=day)||seen[v]==stamp)continue;
                seen[v]=stamp;pe[v]=e;queue[count++]=v;
                if(v==t){end=e;break;}
            }
        }
        if(seen[t]!=stamp)return false;
        if(old_edges){
            while(t!=s){
                const int e=pe[t];assert(e>=0);
                if(e!=plus)old_edges->push_back(e);
                const auto [u,v]=faces[e];assert(u==t||v==t);
                t=u^v^t;
            }
        }
        return true;
    }
    // -1: impossible with a single victim. 0: any victim. 1: must break
    // the fundamental cycle of the two insertions, taking an OLD edge.
    int recipients(const std::vector<int>& x,int day,int a,int c,std::vector<int>& cuts){
        cuts.clear();assert(x[a]!=day&&x[c]!=day);
        const auto [u,v]=faces[a];
        const auto [s,t]=faces[c];
        if(u==v||s==t)return -1;
        const bool first=path(x,day,u,v,-1,-1,-1,&cuts);
        if(first){
            if(cuts.empty()||path(x,day,s,t,-1,-1,-1,nullptr))return -1;
            return 1;
        }
        const bool second=path(x,day,s,t,a,-1,-1,&cuts);
        if(!second)return 0;
        return cuts.empty()?-1:1;
    }
    bool legal_other(const std::vector<int>& x,int da,int a,int c,int y){
        const auto [u,v]=faces[y];
        return !path(x,da,u,v,-1,a,c,nullptr);
    }
};
bundle17::Set offer(Holes& h,const Roads& r,const Graph& g,const sparse17::Price& guide,const bundle17::Bucket& index,
        const std::vector<int>& load,const std::vector<int>& x,const Proposal& p,SearchRng& rng,
        std::vector<int>& cuts){
    ++prof.trigger;
    const int a=p.a,da=x[a];
    int db=p.db;
    if(db==da||load[db]>=r.k||index.lists[db].empty()){
        int choice=-1;I64 best=std::numeric_limits<I64>::max();
        for(int z=0;z<9;++z){
            const int b=rng.next()%r.d;
            if(b==da||load[b]>=r.k||index.lists[b].empty())continue;
            const I64 value=AHC017_B21>=3?guide.close_risk(b,a):0;
            if(value<best){best=value;choice=b;}
        }
        if(choice<0){++prof.no_capacity;return {};}db=choice;
    }
    assert(da!=db&&load[db]+1<=r.k);
    if(index.lists[da].size()<2){++prof.no_extra;return {};}
    const bool dual=AHC017_B21>=2&&!h.faces.empty();
    int c=-1,victim=-1;I64 merit=std::numeric_limits<I64>::min();
    int ncycle=0;bool had_valid=false;
    const int seeds=AHC017_B21>=3?4:1;
    for(int i=0;i<seeds;++i){
        int u=index.random(da,rng);
        if(u<0||u==a){u=index.random(da,rng);if(u<0||u==a)continue;}
        const int how=dual?h.recipients(x,db,a,u,cuts):0;
        if(how<0){++prof.bad_target;continue;}
        had_valid=true;++prof.dual_open;
        ncycle+=how==1;
        const int length=how?int(cuts.size()):int(index.lists[db].size());
        if(!length)continue;
        const auto pick=rng.next()%length;
        const auto ax=g.e[a],cx=g.e[u];
        const bool nearby=ax.a==cx.a||ax.a==cx.b||ax.b==cx.a||ax.b==cx.b;
        const I64 v=(AHC017_B21>=3)?guide.open_gain(da,u)-std::int64_t(6000)*guide.close_risk(db,u):0;
        const I64 vicinity=(AHC017_B21>=4&&nearby)?std::int64_t(5000):0;
        for(int k=0;k<std::min(AHC017_B21_TRIES,length);++k){
            const int pos=(pick+k)%length;
            const int y=how?cuts[pos]:index.lists[db][pos];
            if(dual&&!h.legal_other(x,da,a,u,y))continue;
            const I64 q=v+vicinity+(AHC017_B21>=3?guide.open_gain(db,y)-std::int64_t(7000)*guide.close_risk(da,y):0);
            if(q>merit){merit=q;c=u;victim=y;}
            if(AHC017_B21<3)break;
        }
        if(AHC017_B21<3&&victim>=0)break;
    }
    prof.cycle+=ncycle!=0;
    if(!had_valid||c<0||victim<0){++prof.no_victim;return {};}
    assert(a!=c&&x[c]==da&&x[victim]==db);
    bundle17::Set q;q.add(a,da,db);q.add(c,da,db);q.add(victim,db,da);return q;
}
}
