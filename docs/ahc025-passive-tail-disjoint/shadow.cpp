#define AHC025_CERT_TEST 1
#include "parents/incumbent.cpp"
using namespace std;
using cert::Set;
using cert::Evidence;
constexpr int U=cert::unknown;
struct Counters{int seen=0,one=0,both=0,added=0,conflict=0,candidate=0,edges=0;};
struct Cand {int a,b; Set x,y; double rank=0.;int proofx=0,proofr=0,z=0;};
struct Result{double merit=0.;vector<int> used;};
struct Tape{int n,d,phase,use; vector<int> where;vector<double> w;vector<Evidence> q;};
int subsumed(Set l,Set r,std::span<const Evidence> e){
 if(!l||!r)return int(bool(l))-int(bool(r));
 for(const auto& x:e){
  if(x.sign>=0&&l.contains(x.l)&&x.r.contains(r))return x.sign||l!=x.l||r!=x.r?1:0;
  if(x.sign<=0&&l.contains(x.r)&&x.l.contains(r))return x.sign||l!=x.r||r!=x.l?1:0;
  if(x.sign>=0&&r.contains(x.l)&&x.r.contains(l))return x.sign||r!=x.l||l!=x.r?-1:0;
  if(x.sign<=0&&r.contains(x.r)&&x.l.contains(l))return x.sign||r!=x.r||l!=x.l?-1:0;
 }
 return U;
}
// Input edges come from measured signs, never weak model inequalities.
// Equal replies insert BOTH directions. Thus an asymmetric reachable
// pair has a strictly positive gap, not merely a weak constraint.
int matched(Set x,Set y,const forest025::RankGraph& rg){
 auto direction=[&](Set a,Set b)->int{
  if(a.size()<b.size())return U;
  vector<int> A=a.items(),B=b.items();
  array<int,100> owner;owner.fill(-1);
  for(int i:B){
   Set visited;
   auto dfs=[&](auto&& self,int j)->bool{
    for(int k:A)if(!visited.contains(Set::one(k))&&rg.ge(k,j)){
     visited.add(k);
     if(owner[k]<0||self(self,owner[k])){owner[k]=j;return true;}
    }
    return false;
   };
   if(!dfs(dfs,i))return U;
  }
  if(a.size()>b.size())return 1;
  for(int i:A)if(owner[i]>=0&&!rg.ge(owner[i],i))return 1;
  return 0;
 };
 const int r=direction(x,y);if(r!=U)return r;
 const int t=direction(y,x);
 return t==U?U:-t;
}
Result matching(int d,const vector<Cand>& cs,const vector<int>& edge){
 vector<Result> dp(1u<<d);
 for(unsigned mask=1;mask<dp.size();++mask){
  const int i=countr_zero(mask);
  const unsigned rest=mask^(1u<<i);dp[mask]=dp[rest];
  for(unsigned a=rest;a;a&=a-1){
   const int j=countr_zero(a),k=edge[i*d+j];
   if(k<0)continue;
   const auto& prev=dp[rest^(1u<<j)];
   if(prev.merit+cs[k].rank<=dp[mask].merit)continue;
   dp[mask]=prev;dp[mask].merit+=cs[k].rank;dp[mask].used.push_back(k);
  }
 }
 return dp.back();
}
void solve(Tape t,int mode){
 const auto begin=cert::Clock::now(); const auto cpu0=std::clock();
 const int n=t.n,d=t.d;
 assert(d<=10);
 cert::Book book(t.q.size());
 forest025::RankGraph prior(n),full(n);
 auto observe=[](forest025::RankGraph& rg,const Evidence& e){
  if(e.l.size()==1&&e.r.size()==1){
   const int i=e.l.items().front(),j=e.r.items().front();
   if(e.sign>=0)rg.edge(i,j);
   if(e.sign<=0)rg.edge(j,i);
  }
 };
 vector<Evidence> all;all.reserve(t.q.size());
 for(int i=0;i<int(t.q.size());++i){
  const auto& e=t.q[i];
  if(i<t.phase)observe(prior,e);
  if(mode>=2)observe(full,e);
  unsigned z=book.exact.size();
  book.remember(e.l,e.r,e.sign);
  if(book.exact.size()!=z&&(e.l.size()+e.r.size()>2||mode>=1))all.push_back(e);
 }
 book.rankDag=&prior.reach;
 vector<Set> g(d);vector<double> L(d,0.);
 for(int i=0;i<n;++i){g[t.where[i]].add(i);L[t.where[i]]+=t.w[i];}
 const auto pre=cert::Clock::now();
 Counters count;
 vector<Cand> good;
 vector<int> edges(d*d,-1);
 auto sum=[&](Set x){double y=0.;x.each([&](int i){y+=t.w[i];});return y;};
 for(int a=0;a<d;++a)for(int b=a+1;b<d;++b){
  const Set A=g[a],B=g[b]; const double target=.5*(L[a]-L[b]);
  vector<Evidence> elig;
  if(mode>=1){
   for(const auto& e:all)
    if((e.sign>=0&&(A.contains(e.l)||B.contains(e.l)))||
       (e.sign<=0&&(A.contains(e.r)||B.contains(e.r))))elig.push_back(e);
  }
  auto infer=[&](Set x,Set y){
   int s=book.infer(x,y);if(s!=U)return pair{s,0};
   if(mode>=1){s=subsumed(x,y,elig);if(s!=U)return pair{s,1};}
   if(mode>=2){s=matched(x,y,full);if(s!=U)return pair{s,2};}
   return pair{U,-1};
  };
  struct Atom{Set x,y;double dt;};
  vector<Atom> atom;
  unordered_set<cert::Edge,cert::EdgeHash> seen;
  auto consider=[&](Set x,Set y,double dt){
   if(!seen.insert({x,y}).second)return;
   const auto H=A.cut(x),I=B.cut(y);
   if((!H&&!y)||(!I&&!x))return;
   ++count.candidate;
   const auto [u,ux]=infer(x,y);
   const auto [v,vx]=infer(H,I);
   if(!u||!v)return;
   if((u==U)!=(v==U)){++count.one;return;}
   if(u==U)return;
   if(u!=v){++count.conflict;return;}
   ++count.both;count.added+=(ux||vx);
   // Proxy ranks only certified candidates. All certified gains are strictly positive.
   const double fit=dt*(2*target-dt);
   const double value=1.e-6+max(0.,fit);
   const int k=good.size();
   good.push_back({a,b,x,y,value,ux,vx,u});
   auto& old=edges[a*d+b];
   if(old<0||good[old].rank<value)old=k;
  };
  auto add=[&](Set x,Set y){const double dt=sum(x)-sum(y);atom.push_back({x,y,dt});consider(x,y,dt);};
  A.each([&](int x){add(Set::one(x),{});B.each([&](int y){add(Set::one(x),Set::one(y));});});
  B.each([&](int y){add({},Set::one(y));});
  // Take the 8 near a quarter and 8 best for a whole repair, then combine all
  // pairs. Deterministic small candidate set; no hidden weights in the shadow.
  vector<int> ids(atom.size());iota(ids.begin(),ids.end(),0);
  vector<int> picked;
  for(double center:{target*.5,target}){
   const int k=min<int>(ids.size(),8);
   partial_sort(ids.begin(),ids.begin()+k,ids.end(),[&](int i,int j){return pair{abs(atom[i].dt-center),i}<pair{abs(atom[j].dt-center),j};});
   for(int i=0;i<k;++i)
    if(find(picked.begin(),picked.end(),ids[i])==picked.end())picked.push_back(ids[i]);
  }
  for(int i=0;i<int(picked.size());++i)for(int j=0;j<i;++j){
   const auto [x,y,v]=atom[picked[i]];const auto [xx,yy,vv]=atom[picked[j]];
   if(x.cut(xx)!=x||y.cut(yy)!=y)continue;
   consider(x|xx,y|yy,v+vv);
  }
 }
 const auto middle=cert::Clock::now();
 int single=-1;
 for(int k:edges)if(k>=0){++count.edges;if(single<0||good[k].rank>good[single].rank)single=k;}
 Result result=matching(d,good,edges);
 const auto end=cert::Clock::now();
 const auto cpu1=std::clock();
 auto ns=[](auto a,auto b){return chrono::duration_cast<chrono::nanoseconds>(b-a).count();};
 cout<<"summary "<<count.candidate<<' '<<count.both<<' '<<count.added<<' '<<count.one<<' '<<count.conflict<<' '<<count.edges<<' '
     <<ns(begin,pre)<<' '<<ns(pre,middle)<<' '<<ns(middle,end)<<' '<<1.e9*(cpu1-cpu0)/CLOCKS_PER_SEC<<' '<<single<<' '<<result.used.size();
 for(int k:result.used)cout<<' '<<k;cout<<'\n';
 std::cout.precision(17);
 for(const auto& c:good)
  cout<<"cert "<<c.a<<' '<<c.b<<' '<<c.x.low<<' '<<c.x.high<<' '<<c.y.low<<' '<<c.y.high<<' '<<c.rank<<' '<<c.proofx<<' '<<c.proofr<<' '<<c.z<<'\n';
}
int main(int argc,char** argv){
 ios::sync_with_stdio(false); cin.tie(nullptr);
 assert(argc==2);const int mode=atoi(argv[1]);assert(0<=mode&&mode<=2);
 Tape t{};
 if(!(cin>>t.n>>t.d>>t.phase>>t.use))return 1;
 t.where.resize(t.n);t.w.resize(t.n);t.q.resize(t.use);
 for(int& x:t.where)cin>>x;for(double& w:t.w)cin>>w;
 for(auto& e:t.q)cin>>e.l.low>>e.l.high>>e.r.low>>e.r.high>>e.sign;
 assert(cin.good());solve(move(t),mode);return 0;
}
