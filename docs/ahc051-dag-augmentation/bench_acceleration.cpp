#define AHC051_OUTLETS_LIBRARY_ONLY
#include "candidate.cpp"
#include <fstream>
using namespace std;
using DT=chrono::nanoseconds;
long long elapsed_ns(Clock::time_point t){return chrono::duration_cast<DT>(Clock::now()-t).count();}
int main(int argc,char** argv){
  long long pre=0,legs[2]{},prod[2]{},graft[2]{};int tested=0,edits=0,checks=0,net=0;
  for(int i=1;i<argc;++i){
    ifstream file(argv[i]);assert(file);
    auto* prev=cin.rdbuf(file.rdbuf());Problem p;p.read();cin.rdbuf(prev);
    const auto setup=Clock::now();p.products.build(p.p,p.n);pre+=elapsed_ns(setup);
    vector<int> order(p.n);iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int a,int b){return p.distance(p.in,a)<p.distance(p.in,b);});
    p.build(order);p.init();p.match();
    Problem a=p,b=p;
    for(int n=0;n<5;++n){
      for(int parity=0;parity<2;++parity){
        if((n+i+parity)&1){auto start=Clock::now();b.reverse_fit();legs[1]+=elapsed_ns(start);}
        else{auto start=Clock::now();for(int v:a.top|views::reverse)if(v>=a.n)a.update(v);legs[0]+=elapsed_ns(start);}
      }
      assert(a.top==b.top);
      for(int j=a.n;j<a.in;++j)assert(pair51::same(a.g[j],b.g[j]));
      assert(abs(a.match()-b.match())<1e-12&&a.id==b.id);++tested;edits+=a.top.size()-a.n;
    }
    outlets::Context<Problem> c(a);
    for(int u:a.top)if(u>=a.n){
      auto [v,w,k]=a.g[u];Mass h{};for(int j=0;j<a.n;++j)h[j]=c.flow[u][j]*(c.value[w][j]-c.value[v][j]);
      if(a.n)h[0]+=(checks%7-3)*.0009;
      double baseLo=1e30,baseHi=-1e30,f1=0.,f2=0.;
      for(int parity=0;parity<2;++parity){
        if((i+checks+parity)&1){
          auto start=Clock::now();auto [l,r]=a.products.fit(h,a.n);prod[1]+=elapsed_ns(start);f1=l.value;f2=r.value;
        }else{
          auto start=Clock::now();
          for(int k=0;k<2*a.k;++k){
            Mass d{},nd{};double sum=0;
            for(int j=0;j<a.n;++j){d[j]=h[j]*(k<a.k?a.p[k][j]:1.-a.p[k-a.k][j]);nd[j]=-d[j];sum+=d[j];}
            const auto z=best_binary_split(a.p,d),y=best_binary_split(a.p,nd);
            baseHi=max(baseHi,.5*sum+z.centered_value);baseLo=min(baseLo,.5*sum-y.centered_value);
          }
          prod[0]+=elapsed_ns(start);
        }
      }
      assert(abs(f1-baseLo)<1e-10&&abs(f2-baseHi)<1e-10);++checks;
    }
    for(int z=0;z<2;++z){
      const int q=(z+i)&1;auto& w=q?b:a;
      const auto start=Clock::now();
      const bool changed=q?w.graft_fast(start+chrono::seconds(15)):w.graft_legacy(start+chrono::seconds(15));
      graft[q]+=elapsed_ns(start);net+=changed;
    }
    assert(abs(outlets::Context<Problem>(a).whole()-outlets::Context<Problem>(b).whole())<1e-9);
  }
  cout<<"fixed reverse fits "<<tested<<", sites "<<edits<<", old ns "<<legs[0]<<", new ns "<<legs[1]<<"\n"
      <<"two-type extrema "<<checks<<", ordinary two-sign reference ns "<<prod[0]<<", triangular ns "<<prod[1]<<", preparation ns "<<pre<<"\n"
      <<"one full graft per input and arm, matching score, "<<net<<" successful; old ns "<<graft[0]<<", triangular+cache ns "<<graft[1]<<"\n";
}
