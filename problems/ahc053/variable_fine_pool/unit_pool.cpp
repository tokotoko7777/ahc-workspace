#define AHC053_FINE_LIBRARY_ONLY
#include "final_solver.cpp"
using namespace fine_pool;
static void check_valid(const List& l,const Small& got,i64 target,i64 expected,int count) {
  assert(got.n==count);
  i64 sum=0;set<int> unique;
  for(int i=0;i<count;++i){
    assert(find(l.free.begin(),l.free.end(),got.a[i])!=l.free.end());
    assert(unique.insert(got.a[i]).second);
    sum+=l.val[got.a[i]];
  }
  assert(got.sum==sum && abs(sum-target)==expected);
}
static void check_plan(const Search& s,const Plan& p) {
  array<int,Cap> known;known.fill(-1);
  int used=0; i64 error=0;
  for(int j=0;j<Piles;++j){
    const auto q=p.pile[j];
    assert(0<=q.n&&q.n<=4);
    i64 sum=0;
    for(int i=0;i<q.n;++i){
      int a=q.a[i];
      assert(0<=a&&a<Cap&&known[a]<0);
      known[a]=j;sum+=s.val[a];++used;
    }
    assert(sum==q.sum);
    error+=abs(s.target[j]-sum);
  }
  assert(p.used==used&&p.error==error&&p.owner==known);
}
int main(){
  std::mt19937_64 rnd(200817728811);
  long long checked=0,subsets=0,joint=0,pairs=0,plans=0;
  for(int it=0;it<1500;++it){
    int n=4+rnd()%14;vector<i64> v(n);
    for(auto& x:v)x=1+rnd()%90;
    List l(v);
    for(int i=0;i<n;++i)if(rnd()%5||i<4)l.free.push_back(i);
    l.prepare();
    const int m=l.free.size();
    for(int rep=0;rep<3;++rep){
      const i64 val=int(rnd()%460)-50;
      i64 e[5];fill(e,e+5,inf);
      auto brute=[&](auto&& self,int i,int count,i64 sum)->void{
        ++subsets;e[count]=min(e[count],abs(sum-val));
        if(count<4)for(int j=i;j<m;++j)self(self,j+1,count+1,sum+v[l.free[j]]);
      };
      brute(brute,0,0,0);
      for(int k=0;k<=4;++k){check_valid(l,l.best(val,k),val,e[k],k);++checked;}
    }
    const i64 x=int(rnd()%205)-20,y=int(rnd()%205)-20;
    i64 truth=inf;
    for(int a=0;a<m;++a)for(int b=a+1;b<m;++b)
      for(int c=0;c<m;++c)if(a!=c&&b!=c)for(int d=c+1;d<m;++d)if(a!=d&&b!=d){
        ++pairs;
        truth=min(truth,abs(x-v[l.free[a]]-v[l.free[b]])+abs(y-v[l.free[c]]-v[l.free[d]]));
      }
    Small a{},b{};
    assert(l.joint(x,y,inf,a,b)==truth);
    assert(a.n==2&&b.n==2&&a.a[0]!=a.a[1]&&b.a[0]!=b.a[1]);
    for(int i=0;i<2;++i)for(int j=0;j<2;++j)assert(a.a[i]!=b.a[j]);
    assert(abs(x-a.sum)+abs(y-b.sum)==truth);
    ++joint;
  }
  for(int trial=0;trial<22;++trial){
    vector<i64> v(Cap),t(Piles);
    vector<int> a(Cap);
    for(int i=0;i<Cap;++i){v[i]=1+rnd()%10000;if(i<2*Piles)a[i]=i/2+1;}
    for(int j=0;j<Piles;++j)t[j]=v[2*j]+v[2*j+1]+int(rnd()%3001)-1500;
    Search s(v,t,1000);
    auto q=s.initial(a,0);
    check_plan(s,q);
    for(int r=0;r<105;++r){
      int x=int(rnd()%Piles),y=int(rnd()%(Piles-1));if(y>=x)++y;
      if(r%8==0)s.kick(q,x);
      else if(r%3==0){i64 before=q.error;s.pair_edit(q,x,y);assert(q.error<=before);}
      else s.variable_edit(q,x,1+r%6);
      check_plan(s,q);++plans;
    }
  }
  cout<<"single_cases=1500 queries="<<checked<<" subset_states="<<subsets
      <<" joint_queries="<<joint<<" ordered_pair_pairs="<<pairs<<" owned_state_checks="<<plans<<"\n";
}
