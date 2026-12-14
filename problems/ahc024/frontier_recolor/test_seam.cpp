#define AHC024_NO_MAIN
#include "frontier.cpp"

int main(int argc,char** argv){
  assert(argc>=2);
  long long old_us=0,new_us=0;
  int paths=0,carved=0,accepted=0;
  for(int i=1;i<argc;++i){
    ifstream f(argv[i]);
    int n,m;
    f>>n>>m;assert(f);
    Board b{n,n,vector<int>(n*n)};
    for(int& c:b.v)f>>c;
    Topology topo(b,m);
    straight(b,topo,Clock::time_point::max());
    using U=chrono::microseconds;
    for(int axis=0;axis<2;++axis){
      SeamCache cache;
      cache.prepare(b,topo);
      mt19937 a(0x20240924),z=a;
      for(int k=0;k<128;++k){
        const auto p=wavy(b,topo,a,k);
        const auto q=cache.path(z,k);
        assert(p==q&&a==z);
        ++paths;
      }
      b=b.transpose();
    }
    for(uint32_t seed:{240818u,0x90824092u}){
      auto x=b,y=b;
      auto start=Clock::now();
      const int mx=carve_oracle(x,topo,Clock::time_point::max(),seed);
      old_us+=chrono::duration_cast<U>(Clock::now()-start).count();
      start=Clock::now();
      const int my=carve(y,topo,Clock::time_point::max(),seed);
      new_us+=chrono::duration_cast<U>(Clock::now()-start).count();
      assert(mx==my&&x.h==y.h&&x.w==y.w&&x.v==y.v&&topo.valid(x));
      ++carved;accepted+=mx;
    }
  }
  cout<<"Same RNG and paths: "<<paths<<" proposals; identical completed runs: "
      <<carved<<", total accepted cuts "<<accepted<<"\nLegacy "<<old_us<<" us, cached "<<new_us<<" us\n";
}
