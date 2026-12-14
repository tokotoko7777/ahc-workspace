#pragma GCC optimize("O3")
#define AHC010_NO_MAIN 1
#include "submission.cpp"
void reload(Board& b,const Layout& r){
  for(int v=0;v<N;++v)b.store(v,r[v]);
  for(int v=0;v<N;++v)b.build_links(v);
}
void square(Board& b,int r,int c){
  const int v=r*W+c;
  b.input[v]=2;b.input[v+1]=1;b.input[v+W]=3;b.input[v+W+1]=0;
}
int main(){
  array<Board,2> fixture;
  for(auto& b:fixture)b.input.fill(6);
  for(int i=5;i<8;++i)square(fixture[0],i,i);
  fixture[0].input[6*W+6]=fixture[0].input[7*W+7]=4;
  square(fixture[1],5,5);
  for(auto& b:fixture){b.initialize();reload(b,{});}
  Meter m;
  auto [rawq,raw]=m.evaluate<false>(fixture[0]);
  assert(raw==4&&m.actual_second==4);
  auto [q,virt]=m.evaluate<true>(fixture[0]);
  assert(virt==12&&m.flips==2);
  for(int v:{6*W+6,7*W+7}){
    Layout one{};one[v]=1;reload(fixture[0],one);m.pieces(fixture[0]);
    assert(m.actual==8&&m.actual_second==4);
  }
  reload(fixture[0],{});
  m.evaluate<true>(fixture[0]);
  auto fused=m.materialize(fixture[0]);
  reload(fixture[0],fused);m.pieces(fixture[0]);
  assert(m.actual==12&&m.actual_second==0);
  assert((exact_full(fixture,fused,{})==array<int,2>{12,4}));
  cout<<"three-cycle fixture: local top-two 4x4 / 8x4 / 12x0; guarded full-board 12x4\n";
  mt19937 rng(21332918);
  int merged=0, max_flips=0;
  for(int trial=0;trial<1200;++trial){
    Board b;Layout r;
    for(int v=0;v<N;++v){
      int x=rng()%4;
      b.input[v]=x==0?rng()%4:x==3?6+rng()%2:4+rng()%2;
      r[v]=rng()%(b.input[v]<4?4:2);
    }
    b.initialize();reload(b,r);
    for(int t=0;t<5;++t){
      auto legacy=b.quality(),base=m.evaluate<false>(b);
      assert(legacy==base);
      auto [potential,want]=m.evaluate<true>(b);
      assert(want>=legacy.second);
      assert(potential>=legacy.first-1e-10);
      const auto with_fuse=m.materialize(b);
      int flips=m.flips;
      max_flips=max(max_flips,flips);merged+=flips;
      reload(b,with_fuse);
      assert(b.quality().second==want);
      int u=rng()%N,d=rng()%4,v=b.adj[u][d];
      if(v>=0){r[u]=b.supports(u,d,rng);r[v]=b.supports(v,d^2,rng);}
      reload(b,r);
    }
  }
  cout<<"6000 boards matched old metric, exact realization, and nonnegative fused bound; "
      <<"applied switches="<<merged<<" max_per_board="<<max_flips<<'\n';
}
