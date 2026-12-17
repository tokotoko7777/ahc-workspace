#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <tuple>
#include <vector>
struct Offer { int g1,g2,pos,serial;float cost,scale;std::vector<int> x; };
int main(){
 std::mt19937 gen(180667);
 std::vector<std::vector<Offer>> rows;
 for(int n=0;n<1200;++n){
  std::vector<Offer> v;
  for(int i=0;i<150+int(n%7)*33;++i){
   Offer o{int(gen()%200),int(gen()%200),int(gen()%8),i,float(gen()%240),float(gen()%200),{}};
   for(int j=0,k=3+gen()%6;j<k;++j)o.x.push_back(gen()%800);
   std::sort(o.x.begin(),o.x.end());v.push_back(std::move(o));
  }
  rows.push_back(std::move(v));
 }
 auto old=[](const auto& a,const auto& b){
    return std::tuple{-a.cost,-a.pos,a.scale,a.x,a.g1,a.g2}<
           std::tuple{-b.cost,-b.pos,b.scale,b.x,b.g1,b.g2};
 };
 auto now=[](const auto& a,const auto& b){
    const auto L=std::tuple{-a.cost,-a.pos,a.scale};const auto R=std::tuple{-b.cost,-b.pos,b.scale};
    if(L!=R)return L<R;
    if(a.x!=b.x)return a.x<b.x;
    return std::tie(a.g1,a.g2)<std::tie(b.g1,b.g2);
 };
 auto sorts=[&](auto F,auto& z){
   auto wall=std::chrono::steady_clock::now();
   for(auto& T:z){
     std::partial_sort(T.begin(),T.begin()+100,T.end(),F);
     std::sort(T.begin(),T.begin()+100,F);
   }
   return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-wall).count();
 };
 auto a=rows,b=rows,c=rows,d=rows;
 const auto t0=sorts(old,a),t1=sorts(now,b),t2=sorts(now,c),t3=sorts(old,d);
 size_t n=0;
 for(size_t i=0;i<a.size();++i){
   n+=a[i].size();
   for(size_t j=0;j<a[i].size();++j)
     assert(a[i][j].serial==b[i][j].serial&&a[i][j].serial==c[i][j].serial&&a[i][j].serial==d[i][j].serial);
 }
 std::cout<<n<<" fixed ranked offers: old "<<t0<<','<<t3<<"us, transparent "<<t1<<','<<t2<<"us\n";
}
