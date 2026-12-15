#pragma GCC optimize("O3")
#define AHC041_TEST 1
#define AHC041_TRACE 1
#include "study.cpp"
int main(int argc,char**argv){
    if(argc<2||argc>3)return 2;
    int n,m,H;if(!(cin>>n>>m>>H))return 3;
    vector<long long> w(n);
    for(auto& x:w)cin>>x;
    Board B(n,H,move(w));
    for(int i=0,a,b;i<m;i++){cin>>a>>b;B.add(a,b);}
    vector<int> p(n);
    ifstream f(argv[1]);
    for(int& x:p)if(!(f>>x))return 4;
    Incumbent inc{p,BoundedDepthForest(p,B.weight,H).score()};
    long long base=inc.score+1;
    const auto t=Clock::now();
    vector<int> tape;
    auto stat=finish_exact(B,inc,Clock::time_point::max(),argc==3,&tape);
    const double sec=chrono::duration<double>(Clock::now()-t).count();
    for(int i=0;i<n;i++)cout<<inc.p[i]<<(i==n-1?'\n':' ');
    uint64_t h=1469598103934665603ULL;
    for(int v:tape){h^=uint64_t(v+1);h*=1099511628211ULL;}
    cerr<<base<<','<<inc.score+1<<','<<stat.count<<','<<stat.evaluations<<','<<stat.accepted<<','
        <<stat.gain<<','<<stat.both<<','<<stat.required<<','<<h<<','<<setprecision(8)<<sec<<'\n';
}
