#pragma GCC optimize("O3")
#include "packing.hpp"
#include "construct.hpp"
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 Yard y;y.read();int cases;if(!(cin>>cases))return 1;
 for(int t=-1;t<cases-1;++t){
   int n,len;cin>>n>>len;
   auto v=y.build(t,0);
   assert(n==int(v.size()));
   for(auto [a,b,c,d]:v){int p,q,r,s;cin>>p>>q>>r>>s;assert(p==a&&q==b&&r==c&&s==d);}
   assert(DAG(v).paired()==len);
 }
 auto v=y.build(16,2);
 auto s=DAG(v).paired();
 cout<<cases<<" "<<s<<"\n";
}
