#pragma GCC optimize("O3")
#define AHC010_NO_MAIN 1
#include "submission.cpp"
constexpr uint64_t INIT=0xcbf29ce484222325ULL;
template<bool Fuse>
void run(uint64_t& hash,int& eval,int& accept) {
  auto add=[&](uint64_t x){hash=(hash^x)*0x100000001b3ULL;};
  std::mt19937 rng(Fuse?401561:31965);
  for(int stage=0;stage<4;++stage){
    Board b;Meter m;
    for(int i=0;i<N;++i){
      int x=rng()%4;
      b.input[i]=(x==0?rng()%4:x==3?6+rng()%2:4+rng()%2);
    }
    b.initialize();
    for(int i=0;i<N;++i)b.store(i,rng()%b.period[i]);
    for(int i=0;i<N;++i)b.build_links(i);
    auto [curr,best]=m.evaluate<Fuse>(b);
    double T=6;
    for(int i=0;i<16000;++i) {
      if((i&31)==0)T=6*std::pow(.045,i/16000.);
      int u=rng()%N,v=-1,a,z=-1;
      if(rng()%100<48){
        int d=rng()%4;v=b.adj[u][d];
        if(v<0)continue;
        a=b.supports(u,d,rng);z=b.supports(v,d^2,rng);
      }else a=(b.rotation[u]+1+rng()%(b.period[u]-1))%b.period[u];
      int pu=b.rotation[u],pv=v<0?-1:b.rotation[v];
      if(a==pu&&(v<0||z==pv))continue;
      b.store(u,a);if(v>=0)b.store(v,z);
      b.refresh(u);if(v>=0)b.refresh(v);
      auto [q,l]=m.evaluate<Fuse>(b);
      ++eval;
      add(std::bit_cast<uint64_t>(q)); add(uint64_t(l)*N+m.flips);
      if(q>=curr||std::generate_canonical<double,32>(rng)<std::exp((q-curr)/T)){
        ++accept;add(0xbeef);curr=q;
        if(l>best){
          best=l;
          for(auto t:m.materialize(b))add(t);
        }
      }else{
        b.store(u,pu);if(v>=0)b.store(v,pv);
        b.refresh(u);if(v>=0)b.refresh(v);
        add(0xd00d);
      }
    }
    for(auto t:b.rotation)add(t);
    add(rng());
  }
}
int main(){
  auto t=Clock::now();
  uint64_t h0=INIT,h1=INIT;
  int e0=0,e1=0,a0=0,a1=0;
  run<false>(h0,e0,a0);run<true>(h1,e1,a1);
  std::cout<<h0<<' '<<e0<<' '<<a0<<' '<<h1<<' '<<e1<<' '<<a1<<'\n';
  std::cerr<<std::fixed<<std::setprecision(3)<<std::chrono::duration<double,std::milli>(Clock::now()-t).count()<<'\n';
}

