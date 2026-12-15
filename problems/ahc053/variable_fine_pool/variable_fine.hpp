#pragma once
// AHC053: improve only the finest sealed pool; the announced card deck is unchanged.
// https://atcoder.jp/contests/ahc053/tasks/ahc053_a
namespace fine_pool {
using Clock=chrono::steady_clock;
constexpr int Cap=140, Piles=50, MaxPick=4;
constexpr i64 inf=numeric_limits<i64>::max()/8;
struct Small {
  std::array<int,MaxPick> a{};
  int n=0;
  i64 sum=0;
};
struct Pair {i64 sum;int a,b;};
struct List {
  const vector<i64>& val;
  vector<int> free;
  vector<Pair> pairs;
  explicit List(const vector<i64>& val_):val(val_) { free.reserve(Cap);pairs.reserve(Cap*(Cap-1)/2); }
  void prepare(){
    pairs.clear();
    const int n=free.size();
    const auto* f=free.data();const auto* w=val.data();
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back({w[f[i]]+w[f[j]],f[i],f[j]});
    sort(pairs.begin(),pairs.end(),[](const Pair& a,const Pair& b){return a.sum<b.sum;});
  }
  int lower(i64 t)const {
    const auto* p=pairs.data();
    int a=0,b=int(pairs.size());
    while(a<b){const int m=(a+b)/2;if(p[m].sum<t)a=m+1;else b=m;}
    return a;
  }
  // Search each side of the insertion point only until its first *disjoint*
  // pair: all further pairs on that side are no closer.
  const Pair* near(i64 t,int a=-1,int b=-1)const {
    const auto* p=pairs.data();
    const int n=pairs.size();
    const auto conflicts=[&](const Pair& q){return q.a==a||q.b==a||q.a==b||q.b==b;};
    int hi=lower(t),lo=hi-1;
    while(lo>=0&&conflicts(p[lo]))--lo;
    while(hi<n&&conflicts(p[hi]))++hi;
    if(lo<0)return hi<n?p+hi:nullptr;
    if(hi>=n)return p+lo;
    return t-p[lo].sum<=p[hi].sum-t?p+lo:p+hi;
  }
  Small best(i64 t,int count) const {
    Small q{};q.n=-1;
    i64 e=inf;
    auto take=[&](i64 s,int a,int b=0,int c=0,int d=0){
      const i64 error=abs(s-t);
      if(error<e){q={{a,b,c,d},count,s};e=error;}
    };
    if(count>int(free.size()))return q;
    if(count==0)return {};
    if(count==1) {
      for(int x:free)take(val[x],x);
    } else if(count==2) {
      if(const Pair* p=near(t))take(p->sum,p->a,p->b);
    } else if(count==3) {
      for(int x:free)if(const Pair* p=near(t-val[x],x))take(val[x]+p->sum,x,p->a,p->b);
    } else {
      assert(count==4);
      for(const auto& p:pairs)if(const Pair* q=near(t-p.sum,p.a,p.b))take(p.sum+q->sum,p.a,p.b,q->a,q->b);
    }
    return q;
  }
  i64 joint(i64 ta,i64 tb,i64 bound,Small& a,Small& b) const {
    const auto* list=pairs.data();
    const int n=pairs.size();
    for(int i=lower(ta-bound);i<n&&list[i].sum<=ta+bound;++i) {
      const auto& p=list[i];
      const i64 ea=abs(p.sum-ta);
      if(ea>=bound)continue;
      if(const Pair* q=near(tb,p.a,p.b)){
        const i64 e=ea+abs(q->sum-tb);
        if(e<bound){bound=e;a={{p.a,p.b},2,p.sum};b={{q->a,q->b},2,q->sum};}
      }
    }
    return bound;
  }
};
struct Plan {
  array<Small,Piles> pile{};
  array<int,Cap> owner{};
  int used=0;
  i64 error=0;
};
struct Meter {
  long long pairs=0,swaps=0,variable_tests=0,variable=0,grow=0,shrink=0,climb=0,kicks=0,resets=0;
  int peak_used=0;
};
struct RNG {
  uint64_t s;
  uint64_t operator()(){s^=s<<13;s^=s>>7;s^=s<<17;return s;}
  int next(int n){return (operator()()%unsigned(n));}
};

struct Search {
  const vector<i64>& val;
  const vector<i64>& target;
  List work;
  RNG rng{0x26ed2d975a01351fULL};
  Meter m;
  const i64 lambda;
  Search(const vector<i64>& v,const vector<i64>& t,i64 base_error)
   :val(v),target(t),work(v),lambda(max<i64>(1,base_error/(Piles*14))) {}
  Plan initial(const vector<int>& assignment,int offset)const{
    Plan p;p.owner.fill(-1);
    for(int x=0;x<Cap;++x)if(assignment[offset+x]>0){
      const int j=assignment[offset+x]-1;
      auto& q=p.pile[j];
      assert(q.n<MaxPick);
      q.a[q.n++]=x;q.sum+=val[x];p.owner[x]=j;++p.used;
    }
    for(int i=0;i<Piles;++i)p.error+=abs(p.pile[i].sum-target[i]);
    return p;
  }
  i64 err(const Plan& p,int j)const{return abs(p.pile[j].sum-target[j]);}
  void collect(const Plan& p,int a=-2,int b=-2){
    work.free.clear();
    for(int i=0;i<Cap;++i){
      const int o=p.owner[i];
      if(o<0||o==a||o==b)work.free.push_back(i);
    }
    work.prepare();
  }
  Small remove(Plan& p,int j)const{
    Small old=p.pile[j];
    for(int k=0;k<old.n;++k){assert(p.owner[old.a[k]]==j);p.owner[old.a[k]]=-1;}
    p.error+=abs(target[j])-abs(old.sum-target[j]);p.used-=old.n;p.pile[j]={};
    return old;
  }
  void place(Plan& p,int j,const Small& q)const{
    assert(q.n>=0&&p.pile[j].n==0);
    for(int k=0;k<q.n;++k){assert(p.owner[q.a[k]]<0);p.owner[q.a[k]]=j;}
    p.error+=abs(q.sum-target[j])-abs(target[j]);p.used+=q.n;p.pile[j]=q;
  }
  int pick_bad(const Plan& p){
    int a=rng.next(Piles);
    for(int i=0;i<3;++i){int b=rng.next(Piles);if(err(p,b)>err(p,a))a=b;}
    return a;
  }
  bool pair_edit(Plan& p,int a,int b){
    if(p.pile[a].n!=2||p.pile[b].n!=2)return exchange(p,a,b);
    ++m.pairs;
    if(err(p,a)+err(p,b)==0)return false;
    collect(p,a,b);
    Small x{},y{};
    const i64 old=err(p,a)+err(p,b);
    if(work.joint(target[a],target[b],old,x,y)>=old)return false;
    remove(p,a);remove(p,b);
    place(p,a,x);place(p,b,y);
    return true;
  }
  bool exchange(Plan& p,int a,int b){
    ++m.swaps;
    const Small s=p.pile[a],t=p.pile[b];
    i64 e=err(p,a)+err(p,b);int x=-1,y=-1;
    for(int i=0;i<s.n;++i)for(int j=0;j<t.n;++j){
      const i64 dv=val[t.a[j]]-val[s.a[i]];
      const i64 now=abs(s.sum+dv-target[a])+abs(t.sum-dv-target[b]);
      if(now<e){e=now;x=i;y=j;}
    }
    if(x<0)return false;
    Small v=s,w=t;const i64 dv=val[t.a[y]]-val[s.a[x]];
    swap(v.a[x],w.a[y]);v.sum+=dv;w.sum-=dv;
    remove(p,a);remove(p,b);
    place(p,a,v);place(p,b,w);
    return true;
  }
  bool variable_edit(Plan& p,int j,int price_step){
    ++m.variable_tests;
    collect(p,j);
    const auto old=p.pile[j];
    const int price=price_step;
    const auto cost=[&](int used){return max(0,used-2*Piles)*lambda*price/4;};
    const i64 before=err(p,j)+cost(p.used);
    i64 best=before;
    Small q=old;
    for(int n=0;n<=MaxPick;++n){
      const int used=p.used-old.n+n;
      if(n>old.n&&used>Cap-9)continue;
      const auto r=work.best(target[j],n);
      if(r.n<0)continue;
      const i64 c=abs(r.sum-target[j])+cost(used);
      if(c<best){best=c;q=r;}
    }
    if(best>=before)return false;
    if(abs(q.sum-target[j])>err(p,j))++m.climb;
    ++m.variable;
    m.grow+=(q.n>old.n);m.shrink+=(q.n<old.n);
    remove(p,j);place(p,j,q);
    m.peak_used=max(m.peak_used,p.used);
    return true;
  }
  void kick(Plan& p,int lead){
    ++m.kicks;
    int a[4]{lead};int k[4]{};
    for(int i=1;i<4;++i)do{a[i]=rng.next(Piles);}while(find(a,a+i,a[i])!=a+i);
    for(int i=0;i<4;++i)k[i]=remove(p,a[i]).n;
    for(int i=0;i<4;++i){
      collect(p);
      auto q=work.best(target[a[i]],k[i]);
      assert(q.n>=0);place(p,a[i],q);
    }
  }
  Plan common(Plan p,Clock::time_point end){
    for(int i=0;i<48&&Clock::now()<end;++i){
      int a=pick_bad(p),b=rng.next(Piles-1);if(b>=a)++b;
      pair_edit(p,a,b);
    }
    return p;
  }
  Plan improve(Plan p,Clock::time_point end,bool flexible) {
    // Both arms keep the same sealed deck and never touch the two coarser pools.
    // The flexible arm can trade fine-card capacity among piles.
    Plan best=p; m.peak_used=max(m.peak_used,p.used);
    int stale=0,escape=0;
    for(int i=0;Clock::now()<end;++i){
      const int a=pick_bad(p);
      int b=rng.next(Piles-1);if(b>=a)++b;
      if(flexible && i%3!=2) {
        constexpr int prices[]{8,4,2,5,3,1};
        variable_edit(p,a,prices[escape%6]);
      } else pair_edit(p,a,b);
      if(p.error<best.error){best=p;stale=0;}
      else if(++stale>=72) {
        ++escape;++m.resets;p=best;
        kick(p,a);
        stale=0;
      }
    }
    return best;
  }
};
}
