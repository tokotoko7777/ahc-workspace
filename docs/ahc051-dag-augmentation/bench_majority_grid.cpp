#define AHC051_OUTLETS_LIBRARY_ONLY
#include "majority_solver.cpp"
#include "experiments/grid_majority.hpp"
#include <fstream>
int main(int argc,char** argv){
  // One explicit straight-line lattice witness.
  {
    Problem p;p.n=2;p.m=9;p.k=1;p.root=2;p.in=11;p.points.resize(12);
    p.points[0]={90,30};p.points[1]={30,90};p.points[11]={0,10};
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)p.points[2+3*i+j]={10+20*i,10+20*j};
    p.g.resize(p.in);p.g[2]={0,1,0};p.p.resize(1);p.p[0][0]=.85;p.p[0][1]=.15;p.id={0,1};p.reorder();
    grid_majority51::Stat a;
    assert(grid_majority51::apply(p,3,20,Clock::now()+chrono::seconds(1),a));
    const outlets::Context<Problem> exact(p);
    assert(abs(exact.whole()-2*grid_majority51::poly(.85,3))<1e-11);
    for(int j=0;j<int(exact.edges.size());++j)for(int i=0;i<j;++i)assert(!p.crosses(exact.edges[i],exact.edges[j]));
    cout<<"Five-test affine lattice fixture success "<<exact.whole()<<"\n";
  }
  grid_majority51::Stat counts[2];
  for(int f=1;f<argc;++f){
    ifstream in(argv[f]);assert(in);auto* old=cin.rdbuf(in.rdbuf());Problem p;p.read();cin.rdbuf(old);
    vector<int> order(p.n);iota(order.begin(),order.end(),0);
    p.build(order);p.init();p.match();
    const auto stop=Clock::now()+chrono::seconds(2);
    p.fit_tree(stop,[](double){});
    pair51::Stats removed;pair51::prune(p,removed);
    for(int q=0;q<2;++q){
      Problem a=p;
      const auto present=Clock::now();
      grid_majority51::apply(a,2+q,24,present+chrono::milliseconds(265),counts[q]);
      outlets::Context<Problem> exact(a);
      for(int j=0;j<int(exact.edges.size());++j)for(int i=0;i<j;++i)assert(!a.crosses(exact.edges[i],exact.edges[j]));
    }
  }
  for(int q=0;q<2;++q)cout<<2*q+3<<" tests on "<<argc-1<<" fixed starting graphs: candidates "<<counts[q].positive
      <<", attempted "<<counts[q].considered<<", legal improvements "<<counts[q].placed
      <<", total realized increment "<<counts[q].real<<", partial geometric placements "<<counts[q].partial<<"\n";
}
