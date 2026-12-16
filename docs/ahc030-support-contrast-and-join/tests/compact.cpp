#define AHC030_TEST 1
#include "compressed-arm.cpp"
using P=std::unordered_map<terminal::Mask,double>;
P dist(posterior30::Belief& b){
 b.normalize();P p;
 for(int k:b.live)p[b.w[k].w.support]+=b.prob[k];
 return p;
}
void equal(P a,P b){
 assert(a.size()==b.size());
 for(auto& [k,v]:a)assert(b.contains(k)&&abs(b[k]-v)<1.e-11);
}
int main(){
 std::mt19937 r(854428);
 const auto ttl=Clock::now()+std::chrono::seconds(50);
 for(int i=0;i<600;++i){
  Solver s;s.n=6;s.L=s.n*s.n;s.m=4;s.eps=.01*(1+r()%20);s.total=s.m;s.observed.fill(-1);
  s.shapes.resize(s.m);
  auto add=[&](int a,int b,int c){
   for(int x:{b,c}){
    Placement p; p.mask[x]=1;p.cells.push_back(x);s.shapes[a].pos.push_back(p);
    ++s.shapes[a].cover[x];++s.shapes[a].active_count;
   }
  };
  int r0=2+r()%8,r1=2+r()%8,r2=2+r()%8,r3=2+r()%8;
  if(r0==r1)r1+=9;if(r2==r3)r3+=9;
  add(0,0,1);add(1,0,1);add(2,r0,r1);add(3,r2,r3);
  s.observed[0]=1;
  auto cv=terminal::separate(s);
  std::vector<std::shared_ptr<const signatures30::Exact>> q;
  for(const auto& c:cv)q.push_back(std::make_shared<signatures30::Exact>(signatures30::meet(s,c,ttl)));
  auto old=posterior30::enumerate(s,50,ttl);
  auto new1=compress30::join(s,q,6,ttl);
  assert(old.w.size()==8&&new1.w.size()==4);
  equal(dist(old),dist(new1));
  for(int turn=0;turn<4;++turn){
   std::vector<int> ask{0,int(1+r()%s.L)};ask[1]%=s.L;
   if(ask[0]==ask[1])ask[1]=s.L-1;
   int y=r()%5;
   posterior30::condition(s,old,posterior30::Probe(ask),s.total,y);
   posterior30::condition(s,new1,posterior30::Probe(ask),s.total,y);
   equal(dist(old),dist(new1));
  }
 }
 std::cout<<"600 exact compressed-world posterior controls incl 2400 surveys\n";
}
