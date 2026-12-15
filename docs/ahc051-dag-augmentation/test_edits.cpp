#define AHC051_OUTLETS_LIBRARY_ONLY
#include "candidate.cpp"
using namespace std;
Problem fixture(){
  Problem p;
  p.n=4;p.m=3;p.k=6;p.in=7;p.root=4;
  p.points={{90,12},{90,28},{90,72},{90,88},{15,50},{55,20},{55,80},{0,50}};
  p.g.resize(7);p.g[4]={5,6,0};p.g[5]={0,1,1};p.g[6]={2,3,2};
  p.id={0,1,2,3};p.p.resize(p.k);
  p.reorder();return p;
}
double calc(const Problem& p){
  const int n=p.n;
  vector<vector<int>> g(p.in);vector<Edge> e{{p.in,p.root}};
  for(int v=n;v<p.in;++v)if(p.g[v].k>=0){g[v]={p.g[v].a,p.g[v].b};for(int w:g[v])e.push_back({v,w});}
  for(int a=0;a<int(e.size());++a)for(int b=0;b<a;++b){
    assert(!p.crosses(e[a],e[b]));
  }
  vector<int> mark(p.in),sort;
  auto dfs=[&](auto&& self,int v)->void{
    assert(mark[v]!=1);if(mark[v]==2)return;
    mark[v]=1;for(int w:g[v])self(self,w);
    mark[v]=2;sort.push_back(v);
  };
  for(int v=0;v<p.in;++v)dfs(dfs,v);
  long double z=0;
  for(int c=0;c<n;++c){
    vector<long double> f(p.in);f[p.root]=1;
    for(int v:sort|views::reverse)if(v>=n&&p.g[v].k>=0){
      auto [a,b,k]=p.g[v];
      f[a]+=f[v]*p.p[k][c];f[b]+=f[v]*(1.L-p.p[k][c]);
    }
    for(int i=0;i<n;++i)if(p.id[i]==c)z+=f[i];
  }
  return double(z);
}
int main(){
  mt19937 rng(510063);int full=0,seen_cross=0;
  for(int rep=0;rep<280;++rep){
    Problem p=fixture();
    shuffle(p.id.begin(),p.id.end(),rng);
    for(auto& q:p.p)for(auto& d:q)d=(1+rng()%98)/100.;
    outlets::Context<Problem> c(p);
    using pair51::Visibility;
    Visibility u{5,1,pair51::ancestors(c,5),vector<int>(7,-1)};
    Visibility v{6,1,pair51::ancestors(c,6),vector<int>(7,-1)};
    vector<pair51::Option> all[2];
    for(int x=0;x<2;++x){
      int src=x?6:5,other=x?5:6;auto& a=x?v:u;
      for(int j=0;j<p.in;++j)if(!a.forbid[j]){
        for(auto edge:c.edges)if(edge.a!=src&&p.crosses({src,j},edge)){
          if(edge.a==other&&(a.blocker[j]==-1||a.blocker[j]==other))a.blocker[j]=other;
          else a.blocker[j]=-2;
        }
      }
      for(int i=0;i<4;++i)for(int j=0;j<4;++j)if(a.blocker[i]!=-2&&a.blocker[j]!=-2)
        for(int k=0;k<p.k;++k)all[x].push_back({{i,j,k},pair51::merit(c,src,{i,j,k})});
    }
    auto a=pair51::options(c,u,v,128,4,Clock::now()+chrono::seconds(1));
    auto b=pair51::options(c,v,u,128,4,Clock::now()+chrono::seconds(1));
    pair51::Stats stat;
    const auto [pa,pb,delta]=pair51::combine(c,5,6,a,b,stat,0.);
    const auto old=calc(p);
    double best=old;
    for(const auto& z:all[0])for(const auto&w:all[1]){
      if(!pair51::legal_pair(p,5,6,z.move,w.move)){++seen_cross;continue;}
      auto q=p;q.g[5]=z.move;q.g[6]=w.move;best=max(best,calc(q));++full;
    }
    p.g[5]=pa;p.g[6]=pb;
    assert(abs(calc(p)-best)<1e-9);
    assert(abs(best-old-delta)<1e-9);
  }
  auto p=fixture();p.in=7;p.root=4;
  p.points={{90,30},{90,70},{90,95},{90,80},{55,50},{70,80},{73,53},{0,50}};
  p.g.assign(7,{});p.g[4]={0,1,0};p.g[5]={3,3,1};p.reorder();
  for(auto& q:p.p)for(auto& d:q)d=(1+rng()%98)/100.;
  assert(p.crosses({4,2},{5,3}));const double old=calc(p);
  pair51::Stats s;assert(pair51::prune(p,s)==1&&p.g[5].k<0);assert(abs(calc(p)-old)<1e-12);
  const auto keep=p.g[4].b;
  vector<Edge> edges{{p.in,p.root},{4,keep}};
  outlets::Context<Problem> c(p);
  assert(none_of(edges.begin(),edges.end(),[&](auto e){return p.crosses({4,6},e);}));
  bridge51::Model<Problem> m(c,4,6,0,edges,pair51::ancestors(c,4));
  const auto [a,b,value]=m.fit(Clock::now()+chrono::seconds(1));
  assert(b.k>=0);p.g[4]=a;p.g[6]=b;
  assert(abs(calc(p)-value)<1e-9);
  cout<<"Exact compatible pair: 280 fixtures, "<<full<<" allowed type+outlet combinations independently replayed, "
      <<seen_cross<<" cross-source intersections rejected; unreachable obstacle and arbitrary bridge fixtures passed\n";
}
