#ifndef AHC054_DUAL_MODE
#define AHC054_DUAL_MODE 2
#endif
#ifndef AHC054_DUAL_MS
#define AHC054_DUAL_MS 1370
#endif
namespace combined54 {
struct Report {
    int base=0,rescored=0,picked=0,old_edges=0,new_edges=0,complete=0;
    long long visits=0;
    double prior_ms=0;
};
static vector<char> solve(Problem& p,Clock::time_point begin,Report& m){
    confirmed54::Data base_metric;
    vector<char> incumbent;
    vector<vector<int>> original,novel;
    auto shadow=confirmed54::pick(p,begin,base_metric,&incumbent,&original,&novel);
    m.base=base_metric.finish;m.old_edges=original.size();m.new_edges=novel.size();
    m.prior_ms=chrono::duration<double,milli>(Clock::now()-begin).count();
    if(AHC054_DUAL_MODE==0)return shadow;
    const auto deadline=begin+chrono::milliseconds(AHC054_DUAL_MS);
    if(Clock::now()+chrono::milliseconds(125)>=deadline || original.empty())return shadow;
    dual54::Study s(p,incumbent,shadow);
    const auto before=deadline-chrono::milliseconds(125);
    if(!s.prepare(true,before)){m.rescored=s.full_eval;m.visits=s.fict.visits;return shadow;}
    m.rescored=s.full_eval;m.visits=s.fict.visits;
    bool same_geo=AHC054_DUAL_MODE==1;
    const int flavor=same_geo?201:39;
    auto pool=s.roll_pool(same_geo?move(original):move(novel),flavor,min(deadline-chrono::milliseconds(115),Clock::now()+chrono::milliseconds(67)));
    if(pool.empty())return shadow;
    if(int(pool.size())>32)pool.resize(32);
    for(auto [cap,remain,reserve]:array<array<int,3>,3>{{{4,12,105},{12,5,48},{20,5,0}}}){
        const auto until=deadline-chrono::milliseconds(reserve);
        vector<dual54::E> complete;
        for(auto& r:pool){
            if(Clock::now()>=until)break;
            if(s.evaluate(r,cap,until))complete.push_back(move(r));
            m.rescored=s.full_eval;m.visits=s.fict.visits;
        }
        stable_sort(complete.begin(),complete.end(),[](auto& x,auto& y){return x.average>y.average;});
        if(int(complete.size())>remain)complete.resize(remain);
        pool=move(complete);
        if(pool.empty())return shadow;
    }
    const int rule=AHC054_DUAL_MODE==3?0:4;
    auto best=s.select(pool,rule);
    m.rescored=s.full_eval;m.visits=s.fict.visits;m.complete=pool.size();
    m.picked=best!=shadow;
    return best;
}
}
int main(){
    const auto begin=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    combined54::Report report;
    auto best=combined54::solve(p,begin,report);
#ifdef AHC054_DUAL_TRACE
    const double ms=chrono::duration<double,milli>(Clock::now()-begin).count();
    cerr<<"BASIS "<<AHC054_DUAL_MODE<<' '<<report.base<<' '<<report.picked<<' '<<report.old_edges<<' '
        <<report.new_edges<<' '<<report.complete<<' '<<report.rescored<<' '<<report.visits<<' '<<ms<<'\n';
    cerr<<"STAGES "<<report.prior_ms<<' '<<ms-report.prior_ms<<'\n';
#endif
    int y,x,q;
    if(!(cin>>y>>x>>q))return 0;
    for(int i=0,a,b;i<q;++i)cin>>a>>b;
    vector<int> walls;
    for(int u=0;u<p.n*p.n;++u)if(p.empty[u]&&!best[u])walls.push_back(u);
    output_action(p,walls);
    if(!(cin>>y>>x>>q)||y*p.n+x==p.goal)return 0;
    for(int i=0,a,b;i<q;++i)cin>>a>>b;
    cout<<"-1\n"<<flush;
    return 0;
}
