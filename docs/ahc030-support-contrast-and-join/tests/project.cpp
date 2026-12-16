#define AHC030_TEST 1
#include "projection-arm.cpp"
int main(){
 std::mt19937 r(95631);
 for(int s=0;s<12000;++s){
  std::vector<std::vector<std::pair<int,int>>> parts;
  int m=1+r()%5;
  for(int i=0;i<m;++i){
   std::vector<std::pair<int,int>> q;
   for(int j=0;j<1+int(r()%5);++j)q.emplace_back(r()%4,r()%2);
   parts.push_back(std::move(q));
  }
  project30::P a{},b{},aa{},bb{};a[0]=b[0]=1.;int j=0;
  for(auto& p:parts){
   project30::P va{},vb{};double f=1./p.size();
   for(auto[x,y]:p){va[x]+=f;if(!y)vb[x]+=f;}
   a=project30::times(a,j,va,3);b=project30::times(b,j,vb,3);j+=3;
  }
  auto go=[&](auto&& self,int i,int x,int yes,double w)->void{
   if(i==int(parts.size())){aa[x]+=w;if(!yes)bb[x]+=w;return;}
   for(auto[v,z]:parts[i])self(self,i+1,x+v,yes|z,w/parts[i].size());
  };
  go(go,0,0,0,1.);
  for(int i=0;i<21;++i){assert(abs(a[i]-aa[i])<1.e-11);assert(abs(b[i]-bb[i])<1.e-11);}
  for(int h:{1,2})assert(abs(project30::gain(a,b,j,h)-project30::gain(aa,bb,j,h))<1.e-10);
 }
 std::cout<<"12000 exact product-vs-projection tests\n";
}
