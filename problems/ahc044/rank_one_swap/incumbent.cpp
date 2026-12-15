#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// MIT, https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/library/dense-matrix-inverse.hpp
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <utility>

// Gauss-Jordan inverse with partial pivoting and an absolute pivot guard.
// Use a scale-aware pivot_floor for matrices not on a natural unit scale.
template<class Real,std::size_t N>
std::optional<std::array<std::array<Real,N>,N>> dense_matrix_inverse(
    std::array<std::array<Real,N>,N> a,Real pivot_floor) {
  static_assert(std::is_floating_point_v<Real>);
  std::array<std::array<Real,N>,N> b{};
  for(std::size_t i=0;i<N;++i)b[i][i]=1;
  for(std::size_t k=0;k<N;++k){
    std::size_t pivot=k;
    for(std::size_t i=k+1;i<N;++i)
      if(std::abs(a[i][k])>std::abs(a[pivot][k]))pivot=i;
    if(!(std::abs(a[pivot][k])>pivot_floor))return std::nullopt;
    std::swap(a[k],a[pivot]);std::swap(b[k],b[pivot]);
    const Real inv=1/a[k][k];
    for(std::size_t j=k;j<N;++j)a[k][j]*=inv;
    for(std::size_t j=0;j<N;++j)b[k][j]*=inv;
    for(std::size_t i=0;i<N;++i)if(i!=k){
      const Real amount=a[i][k];
      if(amount==0)continue;
      for(std::size_t j=k;j<N;++j)a[i][j]-=amount*a[k][j];
      for(std::size_t j=0;j<N;++j)b[i][j]-=amount*b[k][j];
    }
  }
  return b;
}

using namespace std;
#ifndef AHC044_OPT
#define AHC044_OPT 1
#endif
#ifndef AHC044_ANNEAL
#define AHC044_ANNEAL 1
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=100;
using Counts=array<int,N>;
struct Plan{Counts a{},b{};};
struct Problem{
  int L;
  Counts target;
  void read(){int n;cin>>n>>L;assert(n==N);for(int& x:target)cin>>x;}
  Counts visits(const Plan& p)const{
    Counts count{};
    int at=0;
    for(int t=0;t<L;++t)at=(++count[at]&1)?p.a[at]:p.b[at];
    return count;
  }
  int error(const Plan& p)const{
    auto count=visits(p);
    int e=0;
    for(int i=0;i<N;++i)e+=abs(count[i]-target[i]);
    return e;
  }
  Plan initial()const{
    Counts order; iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int a,int b){return pair{target[a],a}<pair{target[b],b};});
    vector<int> cycle;
    for(int i=0;i<N;i+=2)cycle.push_back(order[i]);
    for(int i=N-1;i>=0;i-=2)cycle.push_back(order[i]);
    Plan p;
    Counts need;
    for(int i=0;i<N;++i)need[i]=2*target[i];
    for(int i=0;i<N;++i){
      int a=cycle[i],b=cycle[(i+1)%N];
      p.a[a]=b;need[b]-=target[a];
    }
    reverse(order.begin(),order.end());
    for(int item:order){
      int j=int(max_element(need.begin(),need.end())-need.begin());
      p.b[item]=j;need[j]-=target[item];
    }
    return p;
  }
  Counts residual(const Plan& p)const{
    Counts r;
    for(int i=0;i<N;++i)r[i]=-2*target[i];
    for(int i=0;i<N;++i){r[p.a[i]]+=target[i];r[p.b[i]]+=target[i];}
    return r;
  }
  Plan refine(Plan initial,int& best_error,Clock::time_point deadline)const{
    mt19937 rng(440044);
    Plan best=initial;
    for(int pass=0;pass<9;++pass){
      if(Clock::now()>=deadline)break;
      Plan p=pass%3==0?initial:best;
      auto r=residual(p);
      const double tilt=pass%3==0?.30:pass%3==1?.7:1.0;
      auto loss=[&](int d,int i){return double(abs(d))+tilt*double(d)*d/(target[i]+1250);};
      double cost=0;
      for(int i=0;i<N;++i)cost+=loss(r[i],i);
      double record=cost;
      Plan proxy_best=p;
      for(int step=0;step<22000;++step){
        if((step&255)==0&&Clock::now()>=deadline)return best;
        int u=rng()%N,v=rng()%N;
        bool sw=(rng()&3)!=0;
        int a=p.b[u],b=sw?p.b[v]:v;
        if(a==b||(sw&&u==v))continue;
        int amount=sw?target[u]-target[v]:target[u];
        double delta=loss(r[a]-amount,a)+loss(r[b]+amount,b)-loss(r[a],a)-loss(r[b],b);
        double f=1-step/22000.,temp=(pass%3==0?3200.:1700.)*f*f+.15;
        if(delta>0&&double(rng())/4294967296.0>=exp(-delta/temp))continue;
        r[a]-=amount;r[b]+=amount;cost+=delta;
        if(sw)swap(p.b[u],p.b[v]);else p.b[u]=v;
#ifdef AHC044_VERIFY
        if((step%67)==0)assert(r==residual(p));
#endif
        if(cost<record){record=cost;proxy_best=p;}
        if((step%1201)==0&&step>8000){
          const int e=error(p);
          if(e<best_error){best_error=e;best=p;}
        }
      }
      for(const auto& q:{p,proxy_best}){
        int e=error(q);
        if(e<best_error){best_error=e;best=q;}
      }
    }
    return best;
  }
  using Matrix=array<array<double,N>,N>;
  Matrix influence(const Plan& p)const{
    Matrix a{};
    for(int j=0;j<N;++j){a[j][j]=1.;a[p.a[j]][j]-=.5;a[p.b[j]][j]-=.5;}
    a.back().fill(1.);
    auto b=dense_matrix_inverse(a,1e-14);
    assert(b);
    return *b;
  }
  Plan local(Plan plan,int& best_error,Clock::time_point deadline,int& trials)const{
    int batch=0;
    for(int pass=0;pass<8&&Clock::now()<deadline;++pass){
      auto r=residual(plan);
      auto current=visits(plan);
      Matrix response{};
      if(AHC044_OPT==1){
        auto inv=influence(plan);
        for(int i=0;i<N;++i)for(int j=0;j<N;++j)response[i][j]=inv[j][i];
      }
      vector<tuple<double,int,int>> candidates;
      for(int u=0;u<N;++u)for(int v=0;v<N;++v){
        int old=plan.b[u];
        if(v==old)continue;
        double expected=0.;
        if(AHC044_OPT==1){
          auto z=[&](int k){return .5*((old==N-1?0:response[old][k])-(v==N-1?0:response[v][k]));};
          double denom=1+z(u);
          if(abs(denom)<1e-12)continue;
          double factor=-response[N-1][u]*L/denom;
          for(int k=0;k<N;++k)expected+=abs(current[k]-target[k]+factor*z(k));
#ifdef AHC044_VERIFY
          if(u==pass&&v==17){
            Plan check=plan;check.b[u]=v;
            auto direct=influence(check);
            for(int k=0;k<N;++k)
              assert(abs(direct[k][N-1]*L-(response[N-1][k]*L+factor*z(k)))<1e-4);
          }
#endif
        }else{
          auto proxy=[&](int v,int k){return abs(v)+.5*double(v)*v/(target[k]+1250);};
          int t=target[u];
          expected=proxy(r[old]-t,old)+proxy(r[v]+t,v)-proxy(r[old],old)-proxy(r[v],v);
        }
        candidates.emplace_back(expected,u,v);
      }
      const int Q=28;
      partial_sort(candidates.begin(),candidates.begin()+(batch+1)*Q,candidates.end());
      Plan winner=plan;
      int before=best_error;
      for(int i=batch*Q;i<(batch+1)*Q&&Clock::now()<deadline;++i){
        auto [value,u,v]=candidates[i];
        auto q=plan;q.b[u]=v;
        int e=error(q);++trials;
        if(e<best_error){winner=q;best_error=e;}
      }
      if(best_error==before)++batch;
      else{plan=winner;batch=0;}
    }
    return plan;
  }

};
}
int main(){
  const auto deadline=Clock::now()+chrono::milliseconds(1550);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  auto q=p.initial();
  const int start=p.error(q);
  int e=start;
  if(AHC044_ANNEAL)q=p.refine(q,e,deadline);
  int refined=e,trials=0;
  if(AHC044_ANNEAL&&AHC044_OPT)q=p.local(q,e,deadline,trials);
  assert(e==p.error(q));
  cerr<<"start="<<start<<" error="<<e<<" refined="<<refined<<" trials="<<trials<<'\n';
  for(int i=0;i<N;++i)cout<<q.a[i]<<' '<<q.b[i]<<'\n';
}
