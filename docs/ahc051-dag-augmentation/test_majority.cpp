#define AHC051_OUTLETS_LIBRARY_ONLY
#include "majority_solver.cpp"
#include <cassert>
int main(){
  Problem p;
  p.n=2;p.m=4;p.k=1;p.in=6;p.root=2;
  p.points={{90,20},{90,80},{20,50},{45,33},{45,67},{67,50},{0,50}};
  p.g.resize(p.in);p.g[2]={0,1,0};p.p.resize(1);p.p[0][0]=.85;p.p[0][1]=.15;p.id={0,1};
  p.reorder();
  const double old=outlets::Context<Problem>(p).whole();
  majority51::Meter m;
  const bool placed=majority51::apply(p,Clock::now()+std::chrono::seconds(1),m);
  assert(placed&&m.commits==1);
  const outlets::Context<Problem> c(p);
  for(int j=0;j<int(c.edges.size());++j)for(int i=0;i<j;++i)assert(!p.crosses(c.edges[i],c.edges[j]));
  auto prob=[](double z){return z*z*(3.-2*z);};
  const double expected=2*prob(.85);
  assert(std::abs(c.whole()-expected)<1e-12&&std::abs(m.gain-(expected-old))<1e-12);
  std::cout<<"Constructed noncrossing four-sorter reconvergence; successes "<<old<<" -> "<<c.whole()
           <<" match the binomial majority formula\n";
}
