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
#ifndef AHC044_NEW_MODE
#define AHC044_NEW_MODE 2
#endif
#ifndef AHC044_TIME
#define AHC044_TIME 1580
#endif
#ifndef AHC044_TRACE
#define AHC044_TRACE 0
#endif
namespace {
using Matrix=Problem::Matrix;
const int BATCH=24,SPEED_LANES=4;
const int RANK_LIMIT=896;

struct Change {
  int a,b,to; // slot 2*u+edge; b=-1 for a direct redirect.
  double predicted;
  bool paired()const{return b>=0;}
};
int get(const Plan& p,int slot){return (slot&1)?p.b[slot/2]:p.a[slot/2];}
void put(Plan& p,int slot,int d){((slot&1)?p.b:p.a)[slot/2]=d;}
Plan apply(Plan q,const Change& x){
  const int y=get(q,x.a);
  put(q,x.a,x.to);
  if(x.paired())put(q,x.b,y);
  return q;
}
bool connected(const Plan& p){
  array<int,N> queue,head;
  array<int,2*N> edge;
  array<bool,N> vis{};
  int l=0,r=1;
  queue[0]=0;vis[0]=true;
  while(l<r){
    int i=queue[l++],u=p.a[i],v=p.b[i];
    if(!vis[u])queue[r++]=u,vis[u]=true;
    if(!vis[v])queue[r++]=v,vis[v]=true;
  }
  if(r!=N)return false;
  head.fill(-1);
  for(int i=0;i<N;i++){
    int a=p.a[i],b=p.b[i];
    edge[2*i]=head[a];head[a]=2*i;
    edge[2*i+1]=head[b];head[b]=2*i+1;
  }
  vis.fill(false);vis[0]=true;
  l=0;r=1;
  while(l<r){
    int x=queue[l++];
    for(int k=head[x];k>=0;k=edge[k])if(!vis[k/2])vis[k/2]=1,queue[r++]=k/2;
  }
  return r==N;
}

// Same rotor history, interleave independent trials instead of waiting on a
// single dependent load chain. No vector ISA flag or approximate arithmetic.
template<int K>
array<Counts,K> visits_batch(const array<Plan,K>& candidate,int L){
  alignas(64) array<array<uint8_t,2*N>,K> jump;
  alignas(64) array<Counts,K> count{};
  array<int,K> at{};
  for(int c=0;c<K;c++)for(int i=0;i<N;i++){
    jump[c][2*i]=candidate[c].a[i];jump[c][2*i+1]=candidate[c].b[i];
  }
  for(int t=0;t<L;t++){
#pragma GCC unroll 4
    for(int c=0;c<K;c++){
      int p=at[c];
      int after=++count[c][p];
      at[c]=jump[c][2*p+((after&1)^1)];
    }
  }
  return count;
}
#ifndef AHC044_ENGINE
#define AHC044_ENGINE 3
#endif
// Low two bytes are the next two exits (odd/even initially). Each departure
// rotates the pair and increments the week count above bit 15.
template<int K>
array<Counts,K> visits_stack(const array<Plan,K>& candidate,int L){
  alignas(64) array<array<uint64_t,N>,K> stacks;
  array<Counts,K> count{};
  array<int,K> at{};
  for(int c=0;c<K;c++)for(int i=0;i<N;i++)
    stacks[c][i]=uint64_t(candidate[c].a[i])|(uint64_t(candidate[c].b[i])<<8);
  for(int t=0;t<L;t++){
#pragma GCC unroll 4
    for(int c=0;c<K;c++){
      const int p=at[c];
      const uint64_t old=stacks[c][p];
      const uint64_t counter=(old&~0xffffULL)+(1ULL<<16);
      stacks[c][p]=counter|std::rotl(uint16_t(old),8);
      at[c]=uint8_t(old);
    }
  }
  for(int c=0;c<K;c++)for(int i=0;i<N;i++)count[c][i]=stacks[c][i]>>16;
  return count;
}
template<int K>
array<Counts,K> evaluate_batch(const Problem& problem,const array<Plan,K>& all){
  if constexpr(AHC044_ENGINE==1) return visits_batch<K>(all,problem.L);
  if constexpr(AHC044_ENGINE==3) return visits_stack<K>(all,problem.L);
  array<Counts,K> ans;
  for(int i=0;i<K;i++){
    if constexpr(AHC044_ENGINE==2) ans[i]=visits_stack<1>({all[i]},problem.L)[0];
    else ans[i]=problem.visits(all[i]);
  }
  return ans;
}

int exact_error(const Counts& c,const Counts& t){
  int d=0;
  for(int i=0;i<N;i++)d+=abs(c[i]-t[i]);
  return d;
}
optional<Matrix> response_inverse(const Plan& p){
  Matrix a{};
  for(int j=0;j<N;j++){a[j][j]=1.;a[p.a[j]][j]-=.5;a[p.b[j]][j]-=.5;}
  a.back().fill(1.);
  return dense_matrix_inverse(a,1e-14);
}
struct Response {
  // half-transpose of (I-P^T)^-1 after normalizing the final row;
  // the replaced row has zero additive perturbation.
  Matrix H{};
  array<double,N> stationary{};
  explicit Response(const Matrix& inv){
    for(int i=0;i<N;i++){
      stationary[i]=inv[i][N-1];
      for(int z=0;z<N-1;z++)H[z][i]=.5*inv[i][z];
    }
  }
  double factor(int old,int dst,int a,int b,int L)const{
    const auto& x=H[old];const auto& y=H[dst];
    const double hA=x[a]-y[a],hB=b>=0?x[b]-y[b]:0;
    const double den=1+(hA-hB);
    if(abs(den)<1e-10)return numeric_limits<double>::quiet_NaN();
    return -L*(stationary[a]-(b>=0?stationary[b]:0.))/den;
  }
  double error(const array<double,N>& offset,int old,int dst,double factor)const{
    const auto& a=H[old];const auto& b=H[dst];
    double error=0;
    for(int i=0;i<N;i++)error+=abs(offset[i]+factor*(a[i]-b[i]));
    return error;
  }
};
struct Stats {
  long long rankings=0,ratings=0,ratingsSwap=0,checked=0,disconnected=0,sim=0,simSwap=0,
      accepted=0,acceptedSwap=0,acceptedA=0,padding=0;
};
uint64_t plan_hash(const Plan& p){
  uint64_t h=1469598103934665603ULL;
  for(int i=0;i<N;i++)for(int x:{p.a[i],p.b[i]}){
    h^=uint64_t(x+1);h*=1099511628211ULL;
  }
  return h;
}

vector<Change> rank_edits(const Problem& p,const Plan& current,int kind,Stats& st,Clock::time_point deadline){
  ++st.rankings;
  auto c=p.visits(current);
  array<double,N> diff;
  for(int i=0;i<N;i++)diff[i]=c[i]-p.target[i];
  const auto inv=response_inverse(current);
  if(!inv)return {}; // guard poorly conditioned graphs; keep legal incumbent.
  Response r(*inv);
  vector<Change> all;all.reserve(kind==2?40000:20000);
  auto push=[&](int u,int v,int to){
    const int from=get(current,u),x=u/2,y=v<0?-1:v/2;
    if(from==to)return;
    const double f=r.factor(from,to,x,y,p.L);
    if(!isfinite(f))return;
    all.push_back({u,v,to,r.error(diff,from,to,f)});
    ++st.ratings;st.ratingsSwap+=v>=0;
  };
  for(int i=0;i<2*N;i++){
    if((i&7)==0&&Clock::now()>=deadline)break;
    if(kind==0&&(i&1)==0)continue;
    for(int to=0;to<N;to++)push(i,-1,to);
    if(kind==2)
      for(int j=(i/2+1)*2;j<2*N;j++)push(i,j,get(current,j));
  }
  const int use=min<int>(RANK_LIMIT,all.size());
  auto cmp=[](const Change& a,const Change& b){
    return tuple(a.predicted,a.a,a.b,a.to)<tuple(b.predicted,b.a,b.b,b.to);
  };
  partial_sort(all.begin(),all.begin()+use,all.end(),cmp);
  all.resize(use);
  return all;
}
Plan improve(const Problem& p,Plan incumbent,int& best,Clock::time_point stop,int kind,Stats& st){
  while(Clock::now()<stop){
    const auto ranked=rank_edits(p,incumbent,kind,st,stop);
    bool advanced=false;
    for(size_t k=0;k<ranked.size()&&Clock::now()<stop;){
      int next=best;
      Change choice{};
      Plan winner;
      for(int considered=0;considered<BATCH&&k<ranked.size()&&Clock::now()<stop;){
        array<Plan,SPEED_LANES> plans;
        array<Change,SPEED_LANES> steps;
        int found=0;
        while(found<SPEED_LANES&&k<ranked.size()&&considered<BATCH){
          auto op=ranked[k++];
          auto q=apply(incumbent,op);
          ++st.checked;
          if(!connected(q)){++st.disconnected;continue;}
          plans[found]=q;steps[found]=op;
          ++found;++considered;
        }
        if(!found)continue;
        for(int j=found;j<SPEED_LANES;j++)plans[j]=plans[0];
        auto visits=evaluate_batch<SPEED_LANES>(p,plans);
        st.padding+=SPEED_LANES-found;
        for(int i=0;i<found;i++){
          ++st.sim;st.simSwap+=steps[i].paired();
          const int e=exact_error(visits[i],p.target);
          if(e<next){choice=steps[i];next=e;winner=plans[i];}
        }
      }
      if(next<best){
        best=next;incumbent=winner;
        ++st.accepted;st.acceptedSwap+=choice.paired();
        st.acceptedA+=!(choice.a&1) || (choice.paired()&&!(choice.b&1));
        advanced=true;break;
      }
    }
    if(!advanced)break;
  }
  return incumbent;
}

} // namespace
#ifndef AHC044_TEST
int main(){
  const auto deadline=Clock::now()+chrono::milliseconds(AHC044_TIME);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  auto q=p.initial();
  const int init=p.error(q);
  int e=init,old_trials=0;
  q=p.refine(q,e,deadline);
  const int refined=e;
  q=p.local(q,e,deadline,old_trials);
  const int warm=e;
  const uint64_t common=plan_hash(q);
  Stats st;
  q=improve(p,q,e,deadline,AHC044_NEW_MODE,st);
  assert(connected(q)&&e==p.error(q));
  if(AHC044_TRACE){
    cerr<<"start="<<init<<" error="<<e<<" refined="<<refined<<" trials="<<old_trials<<'\n';
    cerr<<"common "<<warm<<' '<<common<<'\n';
    cerr<<"detail "<<st.rankings<<' '<<st.ratings<<' '<<st.ratingsSwap<<' '
        <<st.checked<<' '<<st.disconnected<<' '<<st.sim<<' '<<st.simSwap<<' '
        <<st.accepted<<' '<<st.acceptedSwap<<' '<<st.acceptedA<<' '<<st.padding<<'\n';
  }
  for(int i=0;i<N;i++)cout<<q.a[i]<<' '<<q.b[i]<<'\n';
}
#endif
