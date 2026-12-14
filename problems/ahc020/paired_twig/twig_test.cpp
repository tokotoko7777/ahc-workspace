#define AHC020_NO_MAIN
#include "twig.cpp"

Int square_int(int p){return Int(p)*p;}

int main(){
  mt19937 rng(9846273);
  int front=0,plans=0,overlap=0;
  const auto no_deadline=Clock::time_point::max();
  for(int t=0;t<5400;++t){
    const int n=1+rng()%22;
    vector<int> aa(n),bb(n),ord(n),buffer;
    iota(ord.begin(),ord.end(),0);
    for(int& x:aa)x=rng()%10==0?5001:1+rng()%24;
    for(int& x:bb)x=rng()%12==0?5001:1+rng()%24;
    sort(ord.begin(),ord.end(),[&](int a,int b){return aa[a]<aa[b];});
    int pa0=rng()%25,pb0=rng()%25;
    Int ans=INF,oracle=INF;
    frontier(ord,pa0,pb0,[&](int i){return aa[i];},[&](int i){return bb[i];},buffer,[&](int pa,int pb){
      assert(pa0<=pa&&pa<=24&&pb0<=pb&&pb<=24);
      for(int j=0;j<n;++j)assert(pa>=aa[j]||pb>=bb[j]);
      ans=min(ans,square_int(pa)+square_int(pb));
      ++front;
    });
    for(int a=pa0;a<=24;++a)for(int b=pb0;b<=24;++b){
      bool ok=true;for(int j=0;j<n;++j)ok&=(a>=aa[j]||b>=bb[j]);
      if(ok)oracle=min(oracle,square_int(a)+square_int(b));
    }
    assert(ans==oracle);
  }

  // A 1000-cost trunk is saved only when removing both donors.
  Instance toy{};
  toy.n=5;toy.m=4;toy.k=2;
  toy.edges={{0,1,1000},{1,2,10},{1,3,20},{0,4,30}};
  vector<int> p{0,0,3,3,0},wire{1,1,1,0};
  auto root=twig_roots(toy,p,wire);
  assert(root.size()==1&&root[0].a==2&&root[0].b==3&&root[0].reclaim==1030);
  for(int t=0;t<650;++t){
    Instance in{};
    in.n=5+rng()%4;in.k=1+rng()%10;
    in.radius.assign(in.n,vector<int>(in.k));
    in.reaches.resize(in.n);in.available.resize(in.k);
    for(int v=0;v<in.n;++v)for(int h=0;h<in.k;++h){
      int x=rng()%7==0?5001:1+rng()%10;
      if(v==1||v==2)x=1+rng()%10;
      in.radius[v][h]=x;
      if(x<=5000){in.reaches[v].push_back({x,h});in.available[h].push_back(v);}
    }
    for(auto& q:in.reaches)sort(q.begin(),q.end());
    Radio s(in);
    for(int j=0;j<in.n;++j)s.set(j,j==1||j==2?10:rng()%11);
    const auto before=s.power,counts=s.covered;
    auto old=s.cost;
    {
      Edit change(s);
      change.set(1,0);change.set(2,0);
      vector<int> lost;
      for(int h=0;h<in.k;++h)if(!s.covered[h]){
        lost.push_back(h);
        overlap+=(counts[h]==2);
      }
      Workspace w(in);WorkStats stats;
      w.replacements(s,lost,{1,2,0},no_deadline,stats);
      Int ans=INF,oracle=INF;
      for(int key:w.signatures){
        auto [a,b,pa,pb,cost]=w.best[key];
        assert(a!=1&&a!=2&&b!=1&&b!=2);
        for(int h:lost) assert((a>=0&&in.radius[a][h]<=pa)||(b>=0&&in.radius[b][h]<=pb));
        ans=min(ans,cost);
        ++plans;
      }
      if(lost.empty())oracle=0;
      for(int a=0;a<in.n;++a)if(a!=1&&a!=2)
        for(int b=a+1;b<in.n;++b)if(b!=1&&b!=2)
          for(int pa=s.power[a];pa<=10;++pa)for(int pb=s.power[b];pb<=10;++pb){
            bool ok=true;
            for(int h:lost)ok&=(in.radius[a][h]<=pa||in.radius[b][h]<=pb);
            if(ok)oracle=min(oracle,square_int(pa)-square_int(s.power[a])+square_int(pb)-square_int(s.power[b]));
          }
      assert(ans==oracle);
      if(ans<INF){
        for(int k:w.signatures)if(w.best[k].radio_delta==ans){
          auto [a,b,pa,pb,cost]=w.best[k];
          if(a>=0)change.set(a,pa);
          if(b>=0)change.set(b,pb);
          break;
        }
        for(int c:s.covered)assert(c>0);
        assert(s.cost==old-square_int(before[1])-square_int(before[2])+ans);
      }
    }
    assert(s.power==before&&s.covered==counts&&s.cost==old);
  }
  assert(overlap>0);
  cout<<"PASS 5400 exact two-receiver fronts ("<<front<<" emitted), 650 replacement/rollback fixtures ("
      <<plans<<" signatures), "<<overlap<<" homes lost only by paired closure, shared-trunk fixture\n";
}
