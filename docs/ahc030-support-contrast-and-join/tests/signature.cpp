#define AHC030_TEST 1
#include "signature-arm.cpp"
int main(){
 std::mt19937 r(4337208);int cnt=0;
 const auto ttl=Clock::now()+std::chrono::seconds(45);
 for(int rep=0;rep<1450;++rep){
  Solver s;s.n=5;s.L=25;s.m=2+r()%6;s.eps=.11; s.observed.fill(-1);
  s.shapes.resize(s.m);std::array<int,Limit> known{};
  for(int f=0;f<s.m;++f){
   auto& sh=s.shapes[f];
   const int k=2+r()%2;sh.active_count=k;
   const int nf=1+r()%7;s.total+=nf;
   for(int p=0;p<k;++p){
    Placement x;
    while(int(x.cells.size())<nf){
     int c=r()%s.L;if(x.mask[c])continue;
     x.mask[c]=1;x.cells.push_back(c); ++sh.cover[c];
     if(p==0)++known[c];
    }
    sh.pos.push_back(x);
   }
  }
  for(int j=0;j<6;++j){int c=r()%s.L;s.observed[c]=known[c];}
  s.propagate(ttl);
  auto cs=terminal::separate(s);
  for(const auto& c:cs){
   auto z=signatures30::meet(s,c,ttl);
   assert(z.complete);
   for(int t=0;t<3;++t){
    int a=int(r()%(s.L+1))-1,b=int(r()%(s.L+1))-1;
    auto q=project30::pairedDist(s,z,a,b);
    project30::P A{},Z{};int count=0;
    bool ok=signatures30::placements(z,[&](const auto& rr){
     int x=0,y=0;++count;
     for(int f=0;f<int(z.vars.size());++f){
      const auto& m=s.shapes[z.vars[f]].pos[rr[f]].mask;
      x+=a>=0&&m[a];y+=b>=0&&m[b];
     }
     ++A[x];if(!y)++Z[x];return true;
    },ttl);
    assert(ok&&count==int(z.count));
    for(int j=0;j<21;++j){assert(abs(A[j]/count-q.all[j])<1.e-11);assert(abs(Z[j]/count-q.none[j])<1.e-11);}
    ++cnt;
   }
  }
 }
 std::cout<<cnt<<" exact signature projections vs enumerated local layouts\n";
}
