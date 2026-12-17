#ifndef AHC054_DEADLINE_MS
#define AHC054_DEADLINE_MS 1260
#endif
#ifndef AHC054_ADD45
#define AHC054_ADD45 1
#endif
#ifndef AHC054_TAIL_TAPES
#define AHC054_TAIL_TAPES 20
#endif
#ifndef AHC054_ROUTE_CACHE
#define AHC054_ROUTE_CACHE 1
#endif
#ifndef AHC054_MAX_POOL
#define AHC054_MAX_POOL 54
#endif
namespace confirmed54 {
using Sim=conditional_t<AHC054_ROUTE_CACHE!=0,RouteFictional,FastFictional>;
struct Data{
    int early=0,finish=0,seeded=0,extra=0,pool=0,abs=0,selected=0,earlypool=0,finalpool=0,lower=0,shorter=0;
    long long expansions=0,rays=0;
};
struct Candidate{vector<char> a;vector<int> v;int sum=0,len=0,tag=0;};
static vector<char> pick(Problem& p,Clock::time_point origin,Data& m){
    const int Z=p.n*p.n;
    const auto stop=origin+chrono::milliseconds(AHC054_DEADLINE_MS);
    const auto core_end=min(origin+chrono::milliseconds(760),stop-chrono::milliseconds(245));
    vector<vector<int>> trails,bonus;auto path=flat_trail(p,min(core_end-chrono::milliseconds(105),origin+chrono::milliseconds(280)),30,&trails);
    vector<char> initial(Z);
    for(int v:path)initial[v]=1;
    p.spurs(path,initial);
    fold54::Report rep;
    vector<vector<char>> spare;
    auto old=fold54::choose(p,path,initial,core_end,rep,&spare,&trails);
    m.early=rep.simulations;m.seeded=trails.size();
    if(Clock::now()+chrono::milliseconds(120)>=stop)return old;
    // The causal shadow performs the same extra construction, but does not
    // let those geometries compete. Both arms can add the same number of boards.
    (void)flat_trail(p,min(stop-chrono::milliseconds(110),Clock::now()+chrono::milliseconds(130)),45,&bonus);
    m.extra=bonus.size();
    vector<pair<vector<int>,int>> geo;
    for(auto& x:trails)geo.emplace_back(move(x),1);
    if(AHC054_ADD45)for(auto& x:bonus)geo.emplace_back(move(x),2);
    stable_sort(geo.begin(),geo.end(),[](const auto& a,const auto& b){return a.first.size()>b.first.size();});
    vector<Candidate> bank;
    MaskedBfsWorkspace w(Z);
    auto put=[&](vector<char> a,int d,int tag){
        if(any_of(bank.begin(),bank.end(),[&](const Candidate& x){return x.a==a;}))return;
        if(d<0){w.run(p.adj,p.start,[&](int u){return a[u];});d=w.distance(p.goal);}
        assert(fold54::tree(p,a,d));
        bank.push_back({move(a),{},0,d,tag});
    };
    put(old,-1,0);
    vector<vector<int>> q(AHC054_TAIL_TAPES,vector<int>(Z));
    mt19937 g(3516291171);
    for(auto& t:q){iota(t.begin(),t.end(),0);t.erase(t.begin()+p.start);shuffle(t.begin(),t.end(),g);}
    const auto cut=min(stop-chrono::milliseconds(100),Clock::now()+chrono::milliseconds(80));
    for(int i=0;i<108&&bank.size()<AHC054_MAX_POOL&&Clock::now()<cut&&!geo.empty();++i){
        const auto& [route,tag]=geo[(i<37?i:5*i)%geo.size()];
        if(route.size()*100<path.size()*72&&i<37)continue;
        vector<char> a(Z);
        for(int v:route)a[v]=1;
        fold54::fill_board(p,route,a,i+41,i%3!=0);
        put(move(a),int(route.size())-1,tag);
    }
    m.earlypool=bank.size()-1;
    Sim sim(p);
    auto eval=[&](int i,int cap,Clock::time_point until){
        auto& a=bank[i];
        while(int(a.v.size())<cap){
            int v=sim.evaluate(a.a,q[a.v.size()],until);
            if(v<0)return false;
            a.v.push_back(v);++m.finish;
        }
        a.sum=accumulate(a.v.begin(),a.v.begin()+cap,0);return true;
    };
    vector<int> ids(bank.size());iota(ids.begin(),ids.end(),0);
    for(auto [cap,len,hold]:array<array<int,3>,3>{{{4,12,190},{9,5,115},{AHC054_TAIL_TAPES,4,0}}}){
        auto until=stop-chrono::milliseconds(hold);
        if(Clock::now()>=until)break;
        vector<int> live;
        // Always score the actual comparator before any optional finalist.
        if(!eval(0,cap,until))break;
        live.push_back(0);
        for(int i:ids)if(i!=0 && eval(i,cap,until))live.push_back(i);
        stable_sort(live.begin(),live.end(),[&](int a,int b){return bank[a].sum>bank[b].sum;});
        if(cap!=AHC054_TAIL_TAPES){
            if(int(live.size())>len)live.resize(len);
            ids=move(live);continue;
        }
        m.finalpool=int(live.size())-1;
        int pick=0;
        const auto& base=bank[0];
        for(int i:live)if(i){
            const auto& a=bank[i];
            int bad=0,min_group[2]{};
            for(int t=0;t<cap;++t){
                int y=a.v[t]-base.v[t];
                bad+=y<=-270&&-y*100>base.v[t]*40;
                min_group[t>=cap/2]+=y;
            }
            if(bad<=1&&a.sum>=base.sum+cap*8 && min_group[0]>=-cap*3 && min_group[1]>=-cap*3){
                pick=i;break;
            }
        }
        m.selected=bank[pick].tag;
        m.abs=bank[pick].sum;
        m.lower=bank[pick].sum-base.sum;
        m.shorter=bank[pick].len-base.len;
        m.expansions=sim.visits;m.rays=sim.ray_visits;
        if(pick)return move(bank[pick].a);
    }
    m.expansions=sim.visits;m.rays=sim.ray_visits;
    return old;
}
}
int main(){
    const auto t=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    confirmed54::Data m;
    auto a=confirmed54::pick(p,t,m);
#ifdef AHC054_BASIS_TRACE
    cerr<<"BASIS "<<AHC054_ADD45<<' '<<m.early<<' '<<m.selected<<' '<<m.shorter<<' '<<m.finalpool<<' '
        <<m.lower<<' '<<m.finish<<' '<<m.earlypool<<' '<<chrono::duration<double,milli>(Clock::now()-t).count()<<'\n';
    cerr<<"MORE "<<m.seeded<<' '<<m.extra<<' '<<m.earlypool<<' '<<m.finalpool<<' '<<m.expansions<<' '
        <<m.rays<<' '<<AHC054_ROUTE_CACHE<<' '<<AHC054_TAIL_TAPES<<' '<<AHC054_DEADLINE_MS<<'\n';
#endif
    int x,y,k;if(!(cin>>y>>x>>k))return 0;
    for(int i=0,u,v;i<k;++i)cin>>u>>v;
    vector<int> walls;
    for(int v=0;v<p.n*p.n;++v)if(p.empty[v]&&!a[v])walls.push_back(v);
    output_action(p,walls);
    if(!(cin>>y>>x>>k)||y*p.n+x==p.goal)return 0;
    for(int i=0,u,v;i<k;++i)cin>>u>>v;
    cout<<"-1\n"<<flush;
    return 0;
}
