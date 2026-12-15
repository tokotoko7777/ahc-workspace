#pragma GCC optimize("O3")
#define main ahc054_submission_main
#include "final_solver.cpp"
#undef main
#include "fictional_reference.inc"
int main(int argc,char** argv){
  assert(argc>1);
  cout<<"case,queries,total,reference_ms,flat_ms\n";
  for(int i=1;i<argc;++i){
    ifstream file(argv[i]);assert(file);
    auto* old=cin.rdbuf(file.rdbuf());Problem p;p.read();cin.rdbuf(old);
    double ref=0,fast=0;int cnt=0,total=0;
    auto spine=flat_trail(p,Clock::now()+chrono::seconds(10));
    vector<char> base(p.n*p.n);for(int v:spine)base[v]=1;
    auto short_spurs=base;p.spurs(spine,short_spurs);
    vector<char> long_spurs=static_portfolio(p,spine,short_spurs,Clock::now()+chrono::seconds(5),cnt,total,true);
    mt19937 rnd(62823+i);
    std::array boards{base,short_spurs,long_spurs,p.empty};
    Fictional sim(p);FictionalReference slow(p);
    vector<int> order;
    for(int u=0;u<p.n*p.n;++u)if(u!=p.start)order.push_back(u);
    total=0;cnt=0;
    using ms=chrono::duration<double,milli>;
    for(const auto& board:boards)for(int rep=0;rep<5;++rep){
      shuffle(order.begin(),order.end(),rnd);
      auto t0=Clock::now();int a=slow.evaluate(board,order,t0+chrono::seconds(5));
      auto t1=Clock::now();int b=sim.evaluate(board,order,t1+chrono::seconds(5));
      auto t2=Clock::now();
      assert(a>0&&a==b);total+=b;++cnt;ref+=ms(t1-t0).count();fast+=ms(t2-t1).count();
    }
    cout<<i<<','<<cnt<<','<<total<<','<<ref<<','<<fast<<'\n';
  }
}
