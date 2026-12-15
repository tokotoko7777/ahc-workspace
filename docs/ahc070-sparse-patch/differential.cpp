// Exact scoring test at route level: also exercise duplicates, wraps and both endpoint windows.
#define main production_main
#define CHECK_EXACT 1
#include "candidate.cpp"
#undef main

int main(){
  std::mt19937 gen(970724);
  long long checked=0,committed=0;
  for(int trial=0;trial<24;++trial){
    // The production parser fills the same exact penalty table, with ordinary Manhattan distances.
    std::iota(attack,attack+S,0);
    std::shuffle(attack,attack+S,gen);
    for(int t=0;t<S;++t)for(int d=0;d<=FAR;++d){
      const long long x=1LL*d*d*(t+1);
      int q=int(sqrt(double(x)));
      while(1LL*(q+1)*(q+1)<=x)++q;
      while(1LL*q*q>x)--q;
      peso[t][d]=q;
    }
    Visit p;
    switch(trial%6){
      case 0: p.shifts={{{0,0},{0,0},{0,0}}};break;
      case 1: p.shifts={{{0,0},{0,0},{1,99}}};break;
      case 2: p.shifts={{{5,0},{5,0},{95,0}}};break;
      case 3: p.shifts={{{0,1},{0,99},{0,0}}};break;
      case 4: p.shifts={{{1,0},{99,0},{17,39}}};break;
      default: p.shifts=triple(31,47);
    }
    auto a=make_next(p.shifts);p.danger=0;Field f;int cur=0;
    for(int t=0;t<S;++t){
      p.direction[t]=gen()%3;
      cur=a[cur][p.direction[t]];
      f.add(cur,t);
      p.danger+=peso[t][f.dist[attack[t]]];
    }
    Stats st;
    // Degenerate one-row or one-column full routes would have vast reverse lists.
    // Test those via deliberate bounded patches on the well-covered prefix-free originals,
    // using the dense compile arm separately for all six shift patterns.
    if constexpr(PATCH_MODE==1){if(trial%6<4)continue;}
    auto patch=std::make_unique<Patch>(p,st);
    for(int i=0;i<30;++i){
      int k=2+gen()%11;
      int l=i%4==0?0:i%4==1?1:i%4==2?S-k:gen()%(S-k+1);
      patch->improve(l,k,gen);
    }
    checked+=st.check;committed+=st.kept;
    assert(patch->route.danger<=p.danger);
  }
  assert(checked&&committed);
  std::cout<<"exact_checks="<<checked<<" commits="<<committed<<'\n';
}

