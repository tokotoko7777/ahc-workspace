#ifndef AHC054_SHADOW_MODE
#define AHC054_SHADOW_MODE 3
#endif
#ifndef AHC054_SHADOW_MS
#define AHC054_SHADOW_MS 1470
#endif
namespace shadow_live54 {
struct Metrics{
    int progressed=0,prepared=0,complete=0,paired=0,kept=0,r=-1,f=-1,pool=0,shadow_tapes=0;
    long long visits=0;
    double shadow_ms=0;
};
static vector<char> solve(Problem& p,Clock::time_point origin,Metrics& m){
    vector<char> old;
    vector<vector<int>> originals,bonus;
    confirmed54::Data d;
    auto shadow=confirmed54::pick(p,origin,d,&old,&originals,&bonus);
    m.shadow_tapes=d.finish;
    m.shadow_ms=chrono::duration<double,milli>(Clock::now()-origin).count();
    if(AHC054_SHADOW_MODE==0)return shadow;
    const auto deadline=origin+chrono::milliseconds(AHC054_SHADOW_MS);
    if(Clock::now()+chrono::milliseconds(105)>=deadline)return shadow;
    if(AHC054_SHADOW_MODE==2){
        dual54::Study ex(p,shadow,shadow);
        if(!ex.prepare(true,deadline-chrono::milliseconds(115))){
            m.paired=ex.full_eval;m.visits=ex.fict.visits;return shadow;
        }
        auto choices=ex.roll_pool(move(originals),201,min(deadline-chrono::milliseconds(90),Clock::now()+chrono::milliseconds(55)));
        if(choices.size()>55)choices.resize(55);
        m.pool=choices.size();
        for(auto [count,keep,reserve]:array<array<int,3>,3>{{{4,14,115},{12,7,54},{20,7,0}}}){
            const auto until=deadline-chrono::milliseconds(reserve);
            vector<dual54::E> next;
            for(auto& e:choices)if(Clock::now()<until&&ex.evaluate(e,count,until))next.push_back(move(e));
            m.paired=ex.full_eval;m.visits=ex.fict.visits;m.progressed=count;
            if(next.empty())return shadow;
            stable_sort(next.begin(),next.end(),[](const auto& a,const auto& b){return a.average>b.average;});
            if(int(next.size())>keep)next.resize(keep);
            choices=move(next);
        }
        m.complete=choices.size();
        auto out=ex.select(choices,4);m.kept=out!=shadow;
        return out;
    }
    basis54::Explorer e(p,shadow);
    if(!e.prepare(deadline-chrono::milliseconds(110)))return shadow;
    m.prepared=20;
    auto proposals=AHC054_SHADOW_MODE==1?e.leaves():e.exchange();
    m.pool=proposals.size();
    auto choices=e.presample(move(proposals),64);
    for(auto [count,keep,reserve]:array<array<int,3>,3>{{{4,14,105},{9,7,48},{20,7,0}}}){
        const auto until=deadline-chrono::milliseconds(reserve);
        vector<basis54::Move> next;
        for(auto& v:choices){
            if(Clock::now()>=until)break;
            v.rank=e.evaluate(v,count,until,false);
            if(v.rank!=INT_MIN)next.push_back(v);
        }
        m.paired=e.evals;m.visits=e.sim.visits;m.progressed=count;
        if(next.empty())return shadow;
        stable_sort(next.begin(),next.end(),[](const auto& a,const auto& b){return a.rank>b.rank;});
        if(int(next.size())>keep)next.resize(keep);
        choices=move(next);
    }
    m.complete=choices.size();
    const int mode=AHC054_SHADOW_MODE==4?0:1;
    const auto v=local_shadow54::select(e,choices,mode);
    if(v.add>=0){
        shadow[v.add]=1;shadow[v.cut]=0;assert(fold54::tree(p,shadow,v.dist));
        m.kept=1;m.r=v.add;m.f=v.cut;
    }
    return shadow;
}
}
int main(){
    const auto begin=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    shadow_live54::Metrics m;auto board=shadow_live54::solve(p,begin,m);
#ifdef AHC054_SHADOW_TRACE
    const auto ms=chrono::duration<double,milli>(Clock::now()-begin).count();
    cerr<<"BASIS "<<AHC054_SHADOW_MODE<<' '<<m.shadow_tapes<<' '<<m.kept<<' '<<m.r<<' '<<m.f
        <<' '<<m.complete<<' '<<m.paired<<' '<<m.pool<<' '<<ms<<'\n';
    cerr<<"LOCALTIME "<<m.shadow_ms<<' '<<(ms-m.shadow_ms)<<' '<<m.prepared<<' '<<m.progressed<<' '<<m.visits<<'\n';
#endif
    int y,x,q;
    if(!(cin>>y>>x>>q))return 0;
    for(int i=0,u,v;i<q;++i)cin>>u>>v;
    vector<int> walls;
    for(int u=0;u<p.n*p.n;++u)if(p.empty[u]&&!board[u])walls.push_back(u);
    output_action(p,walls);
    if(!(cin>>y>>x>>q)||y*p.n+x==p.goal)return 0;
    for(int i=0,u,v;i<q;++i)cin>>u>>v;
    cout<<"-1\n"<<flush;
    return 0;
}
