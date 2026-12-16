#pragma GCC optimize("O3")
#include "../proposal/optional_weight_matching.hpp"
#include "../proposal/activation_quota_matching.hpp"
#include <ctime>
#include <iostream>
int main(){
  std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
  int n;std::cin>>n;
  long long delta1=0,delta2=0,records=0,extra=0;int bind=0,changed=0;double ms[3]{};
  for(int t=0;t<n;++t){
    int m,cap,sz,k;std::cin>>m>>cap>>sz>>k;
    std::vector<unsigned char> paid(m);
    for(int i=0;i<k;++i){int x;std::cin>>x;paid[x]=1;}
    std::vector<ahc045_match::Edge> es(sz);
    std::vector<ahc045_quota::Edge> ex(sz);
    for(int i=0;i<sz;++i){auto&z=es[i];std::cin>>z.l>>z.r>>z.w;ex[i]={z.l,z.r,z.w};}
    auto value=[&](auto const& p){
       long long z=0;int count=0;
       for(int i:p){if(paid[es[i].r]){if(count==cap)continue;++count;}z+=es[i].w;}
       return z;
    };
    auto use=[&](auto const& p){int z=0;for(int i:p)z+=paid[es[i].r];return z;};
    for(int pass=0;pass<60;++pass){
      long long a[3]{};
      std::vector<int> out;
      for(int j=0;j<3;++j){
        const int mode=(j+pass%3)%3;
        auto s=std::clock();
        if(mode==0) out=ahc045_match::solve(m,m,es);
        if(mode==1) out=ahc045_quota::match(m,m,ex,paid,cap);
        if(mode==2){
          out=ahc045_match::solve(m,m,es);
          if(use(out)>cap)out=ahc045_quota::match(m,m,ex,paid,cap);
        }
        a[mode]=value(out);ms[mode]+=double(std::clock()-s)/CLOCKS_PER_SEC;
      }
      assert(a[1]>=a[0]&&a[1]==a[2]);
      if(pass==0){delta1+=a[1]-a[0];records+=sz;changed+=a[1]>a[0];bind+=use(ahc045_match::solve(m,m,es))>cap;
        if(a[1]>a[0])std::cout<<"binding_improvement table="<<t<<" delta="<<a[1]-a[0]<<" cap="<<cap<<'\n';}
    }
  }
  std::cout<<"n "<<n<<" offers "<<records<<" binding "<<bind<<" gain_tables "<<changed<<" expected_gain_scaled "<<delta1
    <<" equal_exact_speed "<<ms[1]<<' '<<ms[2]<<" previous_truncate_cpu "<<ms[0]<<'\n';
}
