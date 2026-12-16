#ifndef AHC017_BACKUP
#define AHC017_BACKUP 0
#endif
#ifndef AHC017_BACKUP_PROPOSALS
#define AHC017_BACKUP_PROPOSALS 60000
#endif
#ifndef AHC017_BACKUP_BUDGET
#define AHC017_BACKUP_BUDGET 280
#endif
namespace back17 {
struct Item{int owner,extra;std::vector<int> route;};
struct Stat{int primary=0,alternates=0,updates=0,steps=0,proposed=0;long long value0=0,value1=0;double wall=0.;} stats;
struct Portfolio{
    Roads& r;std::vector<int>& color;
    std::vector<Item> roads;
    std::vector<std::vector<int>> entries,reverse;
    std::vector<std::array<int,30>> block;
    std::vector<int> lo,hi,settled,prev;
    std::vector<int> mass,stamp,affected;
    int tick=0;
    explicit Portfolio(Roads& r,std::vector<int>& day):r(r),color(day),
       entries(r.m),reverse(r.m),lo(r.n),hi(r.n),prev(r.n),mass(r.m,0),stamp(r.m){}
    int path(int src,int t,int omit,int omit2,std::vector<int>& out){
        std::fill(lo.begin(),lo.end(),1'000'000'000);std::fill(prev.begin(),prev.end(),-1);
        using Ent=std::pair<int,int>;std::priority_queue<Ent,std::vector<Ent>,std::greater<Ent>> q;
        q.emplace(0,src);lo[src]=0;
        while(!q.empty()){
            auto [d,u]=q.top();q.pop();
            if(d!=lo[u])continue;
            if(u==t)break;
            for(auto [v,i]:r.adj[u])if(i!=omit&&i!=omit2&&d+r.e[i].w<lo[v]){
                lo[v]=d+r.e[i].w;prev[v]=i;q.emplace(lo[v],v);
            }
        }
        out.clear();
        if(lo[t]==1'000'000'000)return -1;
        for(int u=t;u!=src;u^=r.e[prev[u]].a^r.e[prev[u]].b){
            assert(prev[u]>=0);out.push_back(prev[u]);
        }
        return lo[t];
    }
    void keep(int i,std::vector<int> p,int score){
        const int id=roads.size();for(int q:p)reverse[q].push_back(id);
        roads.push_back({i,score,std::move(p)});entries[i].push_back(id);
    }
    void init(){
        const auto stop=std::chrono::steady_clock::now()+std::chrono::milliseconds(AHC017_BACKUP_BUDGET);
        for(int i=0;i<r.m;++i){
            const auto [a,b,w]=r.e[i];
            std::vector<int> path1,path2;
            int v=path(a,b,i,-1,path1);
            if(v<0)continue;
            ++stats.primary;
            mass[i]=std::max(18,std::min(120,(v-w)/1000+20));
            int close=-1;
            if(AHC017_BACKUP!=2&&std::chrono::steady_clock::now()<stop){
                // A true alternative for failure of the longest edge on
                // the original detour. The choice isn't judged by geometry
                // alone: compare exact route lengths and blocker counts.
                for(int j:path1)if(close<0||r.e[j].w>r.e[close].w)close=j;
            }
            const int alt=close<0?-1:path(a,b,i,close,path2);
            keep(i,std::move(path1),(v-w)/1000);
            if(alt>=0){keep(i,std::move(path2),(alt-w)/1000);++stats.alternates;}
        }
        block.resize(roads.size());
        for(int j=0;j<(int)roads.size();++j)for(int e:roads[j].route)++block[j][color[e]];
    }
    long long eval(int owner)const{
        const auto& set=entries[owner];
        if(set.empty())return 0;
        const int day=color[owner], base=roads[set[0]].extra, penalty=mass[owner];
        long long v=std::numeric_limits<long long>::max();
        for(int id:set){
            const int disabled=block[id][day];
            const int path=roads[id].extra;
            long long z=(path-base)+ (AHC017_BACKUP==3?(disabled>0?penalty:0)+8*disabled:penalty*disabled);
            v=std::min(v,z);
        }
        return v;
    }
    void prepare(int a,int b){
        ++tick;affected.clear();
        auto put=[&](int i){if(stamp[i]!=tick)stamp[i]=tick,affected.push_back(i);};
        put(a);for(int p:reverse[a])put(roads[p].owner);
        if(b>=0){put(b);for(int p:reverse[b])put(roads[p].owner);}
    }
    void set(int e,int day){
        int was=color[e];assert(was!=day);
        for(int p:reverse[e]){assert(block[p][was]>0);--block[p][was];++block[p][day];}
        color[e]=day;
    }
    long long sum()const{
        long long z=0;for(int i:affected)z+=eval(i);
        return z;
    }
};
std::vector<int> run(Roads& r,SparseGroupConflicts& conflicts,std::vector<int> x,std::vector<int> load,std::mt19937 rng){
    const auto started=std::chrono::steady_clock::now();
    Portfolio model(r,x);
    model.init();
    auto best=x;
    long long value=conflicts.cost(x);
    for(int i=0;i<r.m;++i)value+=model.eval(i);
    const auto stop=started+std::chrono::milliseconds(1670);
    long long record=value;stats.value0=value;
    for(int z=0;z<AHC017_BACKUP_PROPOSALS;++z){
        if((z&127)==0&&std::chrono::steady_clock::now()>=stop)break;
        ++stats.proposed;
        const int a=rng()%r.m,b=rng()%r.m,p=x[a],q=x[b];
        if(p==q)continue;
        const bool move=(rng()%7==0&&load[q]<r.k);
        model.prepare(a,move?-1:b);const auto before=model.sum();
        long long delta=move?conflicts.move_delta(x,a,q):conflicts.swap_delta(x,a,b);
        model.set(a,q);if(!move)model.set(b,p);
        delta+=model.sum()-before;
        stats.updates+=model.affected.size();
        const double temp=7.+(1.-double(z)/AHC017_BACKUP_PROPOSALS)*40.;
        bool take=delta<=0||std::generate_canonical<double,32>(rng)<std::exp(-delta/temp);
        if(take)take=r.reaches(x,q,a)&&(move||r.reaches(x,p,b));
        if(!take){model.set(a,p);if(!move)model.set(b,q);continue;}
        ++stats.steps;value+=delta;
        if(move){--load[p];++load[q];}
        if(value<record){record=value;best=x;}
    }
    stats.value1=record;stats.wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
    return best;
}
}
