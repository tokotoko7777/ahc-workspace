#pragma once
// AHC053 sealed deck, exact two-plus-two from disjoint penultimate/final pools.
// https://atcoder.jp/contests/ahc053/tasks/ahc053_a
namespace cross_scale {
using namespace fine_pool;
struct CrossMeter {
  long long attempts=0, accepted=0, penult=0, both=0, beyond=0;
  long long scans=0, cache_hits=0, list_builds=0, resets=0;
  i64 sum_gain=0, beyond_gain=0;
};
struct Mid {
  array<Small,Piles> pile{};
  array<int,Cap> owner{};
  Mid(){ owner.fill(-1); }
};
inline Mid recover_mid(const vector<i64>& v,const vector<int>& assignment,int offset) {
  Mid q;
  for(int i=0;i<Cap;++i)if(assignment[offset+i]>0) {
    const int j=assignment[offset+i]-1;
    auto& b=q.pile[j];
    assert(b.n<2);b.a[b.n++]=i;b.sum+=v[i];q.owner[i]=j;
  }
  for(const auto& b:q.pile)assert(b.n==2);
  return q;
}
inline void put_mid(Mid& q,int j,const Small& b){
  assert(b.n==2);
  const auto old=q.pile[j];
  for(int k=0;k<old.n;++k) { const int i=old.a[k]; assert(q.owner[i]==j);q.owner[i]=-1; }
  for(int k=0;k<b.n;++k){ const int i=b.a[k]; assert(q.owner[i]<0);q.owner[i]=j; }
  q.pile[j]=b;
}
struct Bank {
  const vector<i64>& weights;
  vector<int> spare;
  vector<Pair> spare_only, tail, merged;
  array<uint64_t,3> key{};
  bool valid=false;
  explicit Bank(const vector<i64>& w):weights(w) {
    spare.reserve(Cap);spare_only.reserve(Cap*(Cap-1)/2);
    tail.reserve(2*Cap+1);merged.reserve(Cap*(Cap-1)/2);
  }
  static bool less(const Pair& a,const Pair& b){return a.sum<b.sum;}
  void fill(const array<int,Cap>& owners,const Small& held,CrossMeter& m) {
    assert(held.n==2&&held.a[0]!=held.a[1]);
    array<uint64_t,3> mask{};
    for(int i=0;i<Cap;++i)if(owners[i]<0)mask[i/64]|=uint64_t(1)<<(i&63);
    const auto* w=weights.data();
    if(!valid||mask!=key){
      key=mask;valid=true;++m.list_builds;
      spare.clear();spare_only.clear();
      for(int i=0;i<Cap;++i)if(owners[i]<0)spare.push_back(i);
      const int n=spare.size();const int* q=spare.data();
      for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)spare_only.push_back({w[q[i]]+w[q[j]],q[i],q[j]});
      sort(spare_only.begin(),spare_only.end(),less);
    } else ++m.cache_hits;
    tail.clear();merged.clear();
    const int a=held.a[0],b=held.a[1];
    assert(owners[a]>=0&&owners[b]>=0);
    for(int i:spare) {
      tail.push_back({w[a]+w[i],a,i});tail.push_back({w[b]+w[i],b,i});
    }
    tail.push_back({w[a]+w[b],a,b});
    std::sort(tail.begin(),tail.end(),less);
    // Only the pairs involving the pile's returned cards are case changing.
    merged.resize(spare_only.size()+tail.size());
    std::merge(spare_only.begin(),spare_only.end(),tail.begin(),tail.end(),merged.begin(),less);
  }
};
struct Pick {Pair middle{}, fine{};i64 error=inf;};
inline Pick join(const vector<Pair>& a,const vector<Pair>& b,i64 target,CrossMeter& m){
  assert(!a.empty()&&!b.empty());
  Pick best;
  const auto* A=a.data();const auto* B=b.data();
  int i=0,j=int(b.size())-1,n=a.size();
  for(;i<n&&j>=0;){
    ++m.scans;
    const i64 sum=A[i].sum+B[j].sum;
    const i64 d=abs(sum-target);
    if(d<best.error){best={A[i],B[j],d};if(!d)break;}
    if(sum<target)++i;else --j;
  }
  return best;
}
inline i64 best_fine_only(const vector<Pair>& p,i64 t){
  const auto it=lower_bound(p.begin(),p.end(),t,[](const Pair& a,i64 b){return a.sum<b;});
  i64 v=inf;
  if(it!=p.end())v=min(v,abs(it->sum-t));
  if(it!=p.begin())v=min(v,abs((it-1)->sum-t));
  return v;
}
inline bool same(const Small& s,const Pair& p) {
  return s.n==2&&((s.a[0]==p.a&&s.a[1]==p.b)||(s.a[0]==p.b&&s.a[1]==p.a));
}
struct Answer {Plan fine;Mid middle;};
struct Cross {
  Search& worker;
  vector<i64>& fine_targets;
  const vector<i64> combined;
  Bank mid_bank, fine_bank;
  CrossMeter met;
  Cross(Search& f,vector<i64>& t,const vector<i64>& v,const Mid& mid)
   :worker(f),fine_targets(t),combined([&](){
      auto q=t;
      for(int j=0;j<Piles;++j)q[j]+=mid.pile[j].sum;
      return q;
    }()),mid_bank(v),fine_bank(f.val){}
  void restore_targets(const Mid& mid){
    for(int j=0;j<Piles;++j)fine_targets[j]=combined[j]-mid.pile[j].sum;
  }
  bool move(Plan& f,Mid& mid,int j) {
    if(f.pile[j].n!=2)return false;
    ++met.attempts;
    assert(mid.pile[j].n==2);
    mid_bank.fill(mid.owner,mid.pile[j],met);
    fine_bank.fill(f.owner,f.pile[j],met);
    const i64 old=worker.err(f,j),global=f.error;
    const auto found=join(mid_bank.merged,fine_bank.merged,combined[j],met);
    if(found.error>=old)return false;
    const bool mid_changed=!same(mid.pile[j],found.middle);
    const bool fine_changed=!same(f.pile[j],found.fine);
    const i64 fine_bound=best_fine_only(fine_bank.merged,fine_targets[j]);
    if(found.error<fine_bound){
      ++met.beyond;met.beyond_gain+=fine_bound-found.error;
    }
    ++met.accepted;met.penult+=mid_changed;met.both+=mid_changed&&fine_changed;
    met.sum_gain+=old-found.error;
    worker.remove(f,j);
    f.error-=abs(fine_targets[j]);
    put_mid(mid,j,{{found.middle.a,found.middle.b},2,found.middle.sum});
    fine_targets[j]=combined[j]-found.middle.sum;
    f.error+=abs(fine_targets[j]);
    worker.place(f,j,{{found.fine.a,found.fine.b},2,found.fine.sum});
    assert(f.error==global-old+found.error);
    return true;
  }
  int pick(const Plan& f,int a) {
    if(f.pile[a].n==2)return a;
    int best=-1;
    for(int z=0;z<6;++z){
      const int j=worker.rng.next(Piles);
      if(f.pile[j].n==2&&(best<0||worker.err(f,j)>worker.err(f,best)))best=j;
    }
    return best;
  }
  Answer explore(Plan f,Mid mid,Clock::time_point end){
    Answer best{f,mid};
    int stale=0,escape=0;
    for(int i=0;Clock::now()<end;++i){
      const int x=worker.pick_bad(f);
      int y=worker.rng.next(Piles-1);if(y>=x)++y;
      if(i%4<2) {
        if(int j=pick(f,x);j>=0)move(f,mid,j);
        else worker.pair_edit(f,x,y);
      } else if(i%4==2){
        constexpr int prices[]{8,4,2,5,3,1};
        worker.variable_edit(f,x,prices[escape%6]);
      } else worker.pair_edit(f,x,y);
      if(f.error<best.fine.error){best={f,mid};stale=0;}
      else if(++stale>=72){
        ++escape;++met.resets;f=best.fine;mid=best.middle;restore_targets(mid);
        worker.kick(f,x);stale=0;
      }
    }
    return best;
  }
  Answer only(Plan f,Mid mid,Clock::time_point end){
    for(int pass=0;pass<4&&Clock::now()<end;++pass){
      array<int,Piles> order{};iota(order.begin(),order.end(),0);
      sort(order.begin(),order.end(),[&](int a,int b){return worker.err(f,a)>worker.err(f,b);});
      bool changed=false;
      for(int j:order){
        if(Clock::now()>=end)break;
        changed|=move(f,mid,j);
      }
      if(!changed)break;
    }
    return {f,mid};
  }
};
inline Plan shared(Search& w,Plan f,Clock::time_point end,int max_rounds,int& count) {
  Plan best=f;
  int stale=0,escape=0;
  count=0;
  for(int i=0;i<max_rounds&&Clock::now()<end;++i){
    ++count;
    const int a=w.pick_bad(f);
    int b=w.rng.next(Piles-1);if(b>=a)++b;
    if(i%3!=2){
      constexpr int prices[]{8,4,2,5,3,1};
      w.variable_edit(f,a,prices[escape%6]);
    } else w.pair_edit(f,a,b);
    if(f.error<best.error){best=f;stale=0;}
    else if(++stale>=72) {
      ++escape;++w.m.resets;f=best;w.kick(f,a);stale=0;
    }
  }
  return best;
}
}
