#define AHC051_OUTLETS_LIBRARY_ONLY
#include "mixed.cpp"
#include <fstream>
int main(int argc,char** argv){
  int tested=0,pure_moves=0,gainful=0;
  double pure=0.,mixed=0.;long long ns[2]{};
  for(int f=1;f<argc;++f){
    ifstream in(argv[f]);assert(in);
    auto* c=cin.rdbuf(in.rdbuf());Problem a;a.read();cin.rdbuf(c);
    vector<int> order(a.n);iota(order.begin(),order.end(),0);
    const auto stop=Clock::now()+chrono::seconds(5);
    double best=-1.;vector<Node> g;vector<int> id;int root=-1;
    for(int rep=0;rep<2;++rep){
      if(rep)shuffle(order.begin(),order.end(),a.rng);
      a.build(order);a.init();a.match();
      a.fit_tree(stop,[&](double v){if(v>best){best=v;g=a.g;id=a.id;root=a.root;}});
    }
    assert(root>=0);a.root=root;a.g=g;a.id=id;a.reorder();
    Problem b=a;
    const double base=outlets::Context<Problem>(a).whole();
    double scores[2]{};
    for(int j=0;j<2;++j){
      const int k=(f+j)&1;auto& p=k?b:a;
      majority51::Meter m;
      const auto start=Clock::now();
      bool ok=majority51::apply(p,start+chrono::seconds(2),m,k!=0);
      ns[k]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-start).count();
      scores[k]=outlets::Context<Problem>(p).whole();
      if(k==0)pure_moves+=ok;
    }
    assert(scores[1]>=scores[0]-1e-9);
    if(scores[1]-scores[0]>1e-10)++gainful;
    pure+=scores[0]-base;mixed+=scores[1]-base;++tested;
    cout<<"Case "<<f-1<<' '<<base<<' '<<scores[0]<<' '<<scores[1]<<"\n";
  }
  cout<<"Same fixed layout: "<<tested<<" cases, "<<pure_moves<<" inserted majority diamonds; gain "
      <<pure<<" -> "<<mixed<<" ("<<gainful<<" strictly better), ns "<<ns[0]<<" -> "<<ns[1]<<"\n";
}
