#define main solver_main
#include "candidate.cpp"
#undef main
int main(){
  std::mt19937 rng(353731);
  struct Work{int a,b;array<int,N> before,fast,slow;};
  vector<Work> rows(6500);
  for(auto& r:rows){
    r.a=rng()%N;r.b=rng()%N;
    for(int& x:r.before)x=rng()%5?int(rng()%400):Problem::INF_COORD;
  }
  array<double,5> fast{},slow{};
  for(int rep=0;rep<5;++rep){
    const auto go_fast=[&](){
      auto start=Clock::now();
      array<uint8_t,N> arg;
      for(auto& r:rows)Problem::one_sweep(r.before,r.fast,arg,r.a,r.b);
      return chrono::duration<double>(Clock::now()-start).count();
    };
    const auto go_slow=[&](){
      auto start=Clock::now();
      for(auto& r:rows)for(int u=0;u<N;++u){
        int best=Problem::INF_COORD;
        for(int c=(u+1)/2;c<=(u+Z)/2;++c)best=min(best,r.before[c]+abs(2*c-u-r.b));
        r.slow[u]=min(Problem::INF_COORD,best+abs(r.a-u));
      }
      return chrono::duration<double>(Clock::now()-start).count();
    };
    if(rep%2){slow[rep]=go_slow();fast[rep]=go_fast();}
    else{fast[rep]=go_fast();slow[rep]=go_slow();}
    for(const auto& r:rows)assert(r.fast==r.slow);
    cout<<rep<<" jobs="<<rows.size()<<" direct="<<slow[rep]<<" sweep="<<fast[rep]<<'\n';
  }
  sort(fast.begin(),fast.end());sort(slow.begin(),slow.end());
  cout<<"median_direct="<<slow[2]<<" median_sweep="<<fast[2]<<" ratio="<<slow[2]/fast[2]<<'\n';
}

