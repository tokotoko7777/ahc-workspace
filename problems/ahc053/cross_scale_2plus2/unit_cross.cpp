#define AHC053_FINE_LIBRARY_ONLY
#include "final_solver.cpp"
#include <iomanip>
using namespace fine_pool;
using namespace cross_scale;
static i64 literal_join(const vector<Pair>& a,const vector<Pair>& b,i64 t,long long& count){
  i64 e=inf;
  for(const auto& x:a)for(const auto& y:b){e=min(e,abs(x.sum+y.sum-t));++count;}
  return e;
}
static vector<Pair> literal_pairs(const vector<i64>& v,const array<int,Cap>& own,const Small& held){
  vector<int> x;
  for(int i=0;i<Cap;++i)if(own[i]<0||i==held.a[0]||i==held.a[1])x.push_back(i);
  vector<Pair> out;
  for(int i=0;i<int(x.size());++i)for(int j=i+1;j<int(x.size());++j)out.push_back({v[x[i]]+v[x[j]],x[i],x[j]});
  return out;
}
static void valid(const vector<Pair>& a,const vector<Pair>& b,const Pick& got){
  auto has=[](const vector<Pair>& vec,const Pair& p){
    for(const auto& x:vec)if(x.sum==p.sum&&((x.a==p.a&&x.b==p.b)||(x.b==p.a&&x.a==p.b)))return true;
    return false;
  };
  assert(has(a,got.middle)&&has(b,got.fine));
}
static void check_state(const Cross& cross,const Plan& plan,const Mid& mid){
  array<int,Cap> one{},two{};one.fill(-1);two.fill(-1);
  i64 err=0;int count=0;
  for(int j=0;j<Piles;++j){
    const Small q=mid.pile[j],p=plan.pile[j];
    i64 a=0,b=0;
    assert(q.n==2&&0<=p.n&&p.n<=MaxPick);
    for(int i=0;i<q.n;++i){int h=q.a[i];assert(one[h]==-1);one[h]=j;a+=cross.mid_bank.weights[h];}
    for(int i=0;i<p.n;++i){int h=p.a[i];assert(two[h]==-1);two[h]=j;b+=cross.fine_bank.weights[h];}
    assert(a==q.sum&&b==p.sum&&cross.fine_targets[j]==cross.combined[j]-a);
    err+=abs(cross.combined[j]-a-b);count+=p.n;
  }
  assert(err==plan.error&&count==plan.used&&one==mid.owner&&two==plan.owner);
}
int main(){
  {
    vector<i64> x(Cap,1000),y(Cap,1000);
    x[0]=10;x[1]=20;x[2]=30;x[3]=50;
    y[0]=1;y[1]=2;y[2]=3;y[3]=4;
    array<int,Cap> own{};own.fill(7);
    own[0]=own[1]=0;own[2]=own[3]=-1;
    Bank a(x),b(y);CrossMeter c;
    a.fill(own,{{0,1},2,30},c);b.fill(own,{{0,1},2,3},c);
    const auto pick=join(a.merged,b.merged,57,c);
    assert(pick.error==0&&best_fine_only(b.merged,57-30)==20);
  }
  mt19937_64 rng(62931450073101ULL);
  int q=0,checks=0;long long literal=0;CrossMeter met;
  for(int it=0;it<1600;++it){
    vector<i64> x(Cap),y(Cap);
    for(int i=0;i<Cap;++i){x[i]=1+rng()%90;y[i]=1+rng()%110;}
    array<int,Cap> a{},b{};a.fill(1);b.fill(3);
    for(int i=4,n=6+rng()%11;i<n;++i)a[i]=-1;
    for(int i=4,n=6+rng()%11;i<n;++i)b[i]=-1;
    Bank A(x),B(y);
    for(int s=0;s<4;++s){
      Small ax{{s%2,2+(s/2)},2,0},by{{s%2,3-(s/2)},2,0};
      const auto ap=literal_pairs(x,a,ax),bp=literal_pairs(y,b,by);
      A.fill(a,ax,met);B.fill(b,by,met);
      assert(A.merged.size()==ap.size()&&B.merged.size()==bp.size());
      const i64 t=int(rng()%450)-35;
      const auto found=join(A.merged,B.merged,t,met);
      assert(found.error==literal_join(ap,bp,t,literal));
      valid(ap,bp,found);
      ++q;
    }
  }
  for(int test=0;test<28;++test){
    vector<i64> x(Cap),y(Cap),t(Piles);
    vector<int> own(2*Cap);
    for(int i=0;i<Cap;++i){x[i]=1+rng()%20000;y[i]=1+rng()%4000;if(i<100)own[i]=own[Cap+i]=1+i/2;}
    for(int j=0;j<Piles;++j)t[j]=y[2*j]+y[2*j+1]+int(rng()%1001)-500;
    Search w(y,t,23000);
    auto a=w.initial(own,Cap);auto b=recover_mid(x,own,0);
    Cross cross(w,t,x,b);
    for(int i=0;i<99;++i) {
      const int j=rng()%Piles;
      i64 e=a.error;
      switch(i%5){
        case 0: case 1: cross.move(a,b,j);assert(a.error<=e);break;
        case 2: w.variable_edit(a,j,1+i%6);break;
        case 3: w.kick(a,j);break;
        case 4: cross.restore_targets(b);break;
      }
      check_state(cross,a,b);++checks;
    }
  }
  cout<<"joint_queries="<<q<<" literal_products="<<literal<<" pointer_steps="<<met.scans
      <<" cached_lists="<<met.cache_hits<<" mixed_owner_checks="<<checks<<"\n";
  // Fixed work: stable spare lists, different returned cards every lookup.
  vector<i64> vx(Cap),vy(Cap);
  array<int,Cap> own{};own.fill(-1);
  for(int i=0;i<Cap;++i){
    vx[i]=1+int64_t(rng()%100000000000ULL);vy[i]=1+int64_t(rng()%10000000000ULL);
    if(i<100)own[i]=i/2;
  }
  auto bench=[&](bool cache){
    Bank a(vx),b(vy);CrossMeter c;
    uint64_t hash=0;auto start=Clock::now();
    for(int i=0;i<12000;++i){
      const int j=i%50;const Small h{{2*j,2*j+1},2,0};
      if(!cache)a.valid=b.valid=false;
      a.fill(own,h,c);b.fill(own,h,c);
      const auto x=join(a.merged,b.merged,50000000000LL+i*7118431LL,c);
      hash=(hash^uint64_t(x.error))*0x100000001b3ULL;
    }
    const auto secs=chrono::duration<double>(Clock::now()-start).count();
    return tuple{hash,c.scans,secs,c.cache_hits};
  };
  const auto [h0,s0,t0,c0]=bench(false);
  const auto [h1,s1,t1,c1]=bench(true);
  assert(h0==h1&&s0==s1);
  cout<<setprecision(8)<<"fixed_queries=12000 signature="<<h0<<" scanned="<<s0
      <<" rebuild="<<t0<<" cached="<<t1<<" hits="<<c1<<" ratio="<<t0/t1<<"\n";
}
