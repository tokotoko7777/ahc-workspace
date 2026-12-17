#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
int main(){
 mt19937 rng(9823567);
 long long checked=0,cross=0,spread=0;
 for(int n=3;n<=9;++n){
  const int all=(1<<n)-1;
  vector<int> w(n);
  for(int i=0;i<n;++i)w[i]=(n-i)*50+int(rng()%50);
  vector<int> val(all+1);
  for(int x=1;x<=all;++x)val[x]=val[x&(x-1)]+w[countr_zero(unsigned(x))];
  auto ge=[&](int x,int y){
   int z=0;
   for(int i=0;i<n;++i){z+=((x>>i)&1)-((y>>i)&1);if(z<0)return false;}
   return true;
  };
  for(int a=1;a<all;++a)for(int b=1;b<all;++b){
   int upper=a&b,bal=0;
   for(int i=0;i<n;++i){
    if(!((a^b)>>i&1))continue;
    const bool taken=a>>i&1;
    if((taken&&bal>=0)||(!taken&&bal<=0))upper|=1<<i;
    bal+=taken?1:-1;
   }
   int lower=(a&b)|((a|b)&~upper);
   assert(ge(upper,a)&&ge(upper,b)&&ge(a,lower)&&ge(b,lower));
   for(int i=1;i<=n;++i){
    const int x=(1<<i)-1;
    assert(__builtin_popcount(upper&x)==max(__builtin_popcount(a&x),__builtin_popcount(b&x)));
    assert(__builtin_popcount(lower&x)==min(__builtin_popcount(a&x),__builtin_popcount(b&x)));
   }
   assert(val[lower]<=min(val[a],val[b])&&max(val[a],val[b])<=val[upper]);++checked;
   auto test=[&](int h,int x,int y){
    int l=all^h;
    bool T=val[h]>val[x],F=val[x]>val[l];
    bool Ty=val[h]>val[y],Fy=val[y]>val[l];
    if(ge(x,all^y)){assert(!T||Fy);assert(F||!Ty);++cross;}
    if(ge(all^y,x)){assert(T||!Fy);assert(!F||Ty);++cross;}
   };
   for(int i=0;i<5;++i){
    const int h=1+rng()%(all-1);
    test(h,a,b);test(h,b,a);
    if(val[h]>val[upper]){assert(val[h]>max(val[a],val[b]));++spread;}
    if(val[h]<=val[lower]){assert(val[h]<=min(val[a],val[b]));++spread;}
   }
  }
 }
 cout<<"rank joins/meets "<<checked<<" cross transfers "<<cross<<" two-candidate implications "<<spread<<" errors 0\n";
}
