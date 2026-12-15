#pragma GCC optimize("O3")
#define AHC044_TEST 1
#include "packed_study.cpp"
int main(int argc,char** argv){
  if(argc!=2)return 2;
  const string mode=argv[1];
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  auto q=p.initial();
  mt19937 rand(44005486);
  vector<array<Plan,4>> todos(36);
  for(auto& y:todos)for(auto& z:y){z=q;for(int j=0;j<3;j++)put(z,rand()%(2*N),rand()%N);}
  const auto start=Clock::now();
  uint64_t digest=1469598103934665603ULL;
  auto add=[&](const Counts& c){for(int i:c){digest^=uint64_t(i+1);digest*=1099511628211ULL;}};
  for(const auto& a:todos){
    if(mode=="batch"){
      auto z=visits_batch<4>(a,p.L);
      for(const auto& v:z)add(v);
    }else if(mode=="stack4"){
      auto z=visits_stack<4>(a,p.L);
      for(const auto& v:z)add(v);
    }else if(mode=="stack1"){
      for(const auto& p0:a)add(visits_stack<1>({p0},p.L)[0]);
    }else for(const auto& p0:a)add(p.visits(p0));
  }
  cout<<digest<<','<<todos.size()*4<<','<<setprecision(10)
      <<chrono::duration<double>(Clock::now()-start).count()<<'\n';
}
