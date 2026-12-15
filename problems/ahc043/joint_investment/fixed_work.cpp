#pragma GCC optimize("O3")
#define AHC043_TEST 1
#include "study.cpp"
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n,m,t;Money initial;
    if(!(cin>>n>>m>>initial>>t))return 1;
    vector<int> home(m),office(m);
    vector<Money> fares(m);
    for(int i=0,a,b,c,d;i<m;i++){
        cin>>a>>b>>c>>d;
        home[i]=a*n+b;office[i]=c*n+d;fares[i]=abs(a-c)+abs(b-d);
    }
    Network model(n,t,initial,home,office,fares);
    const auto begin=seeds(model,home,office,fares);
    vector<Opening> op;
    for(int i=0;i<min<int>(3,begin.size());i++){
        Network u=model;op.push_back({begin[i],initial_path(u,begin[i],i)});
    }
    Diagnostics d;
    uint64_t hash=1469598103934665603ULL;
    const auto start=Clock::now();
    for(auto& z:op){
        Network p=model;
        p.step(0,z.start.a);p.build(z.path);
        for(int j=0;j<5;j++){
            auto x=choose_joint(p,fares,true,d,Clock::time_point::max());
            if(x.a.empty())break;
            commit(p,x);
        }
        for(auto x:p.actions){hash^=(x.cell+7)+uint64_t(x.type+2)*4096;hash*=1099511628211ULL;}
        hash^=p.cash;hash*=1099511628211ULL;
    }
    const double elapsed=chrono::duration<double>(Clock::now()-start).count();
    cout<<hash<<','<<d.rounds<<','<<d.pair_evals<<','<<setprecision(10)<<elapsed<<'\n';
}
