#pragma GCC optimize("O3")
#define AHC044_TEST 1
#include "packed_study.cpp"
bool slow_scc(const Plan& p){
  array<bitset<N>,N> edges;
  for(int i=0;i<N;i++)edges[i].set(i).set(p.a[i]).set(p.b[i]);
  for(int i=0;i<N;i++)for(int j=0;j<N;j++)if(edges[j][i])edges[j]|=edges[i];
  for(const auto& r:edges)if(r.count()!=N)return false;
  return true;
}
int main(){
  mt19937 rand(44004011);
  long long m=0, swaps=0, redirects=0, bad=0, sequences=0;
  double maxdiff=0.0;
  for(int test=0;test<120;test++){
    Plan p;
    for(int i=0;i<N;i++)p.a[i]=(i+1)%N,p.b[i]=rand()%N;
    assert(connected(p));
    const auto from=response_inverse(p);
    assert(from);
    const Response r(*from);
    for(int q=0;q<14;q++){
      int id=rand()%(2*N),u=id/2,other=rand()%(2*N),v=other/2;
      if(u==v)other=(other+2)%(2*N);
      v=other/2;
      const int old=get(p,id);
      const int dst=q%2?get(p,other):int(rand()%N);
      if(old==dst)continue;
      Change x{id,q%2?other:-1,dst,0.};
      auto t=apply(p,x);
      bool valid=connected(t);
      assert(valid==slow_scc(t));
      if(!valid){++bad;continue;}
      const auto direct=response_inverse(t);
      assert(direct);
      const auto factor=r.factor(old,dst,u,q%2?v:-1,500000);
      assert(isfinite(factor));
      for(int k=0;k<N;k++){
        const double analytic=r.stationary[k]*500000+factor*(r.H[old][k]-r.H[dst][k]);
        const double actual=(*direct)[k][N-1]*500000;
        maxdiff=max(maxdiff,abs(analytic-actual));
        assert(abs(analytic-actual)<1e-5);
        ++m;
      }
      if(x.paired())++swaps;
      else ++redirects;
    }
    array<Plan,4> batch{p,p,p,p};
    for(int i=0;i<4;i++){
      batch[i].a[rand()%N]=rand()%N;
      batch[i].b[rand()%N]=rand()%N;
    }
    Problem z;
    z.L=test%17==0?500000:1+rand()%21000;
    auto x=visits_batch<4>(batch,z.L);
    auto y=visits_stack<4>(batch,z.L);
    assert(x==y);
    for(int i=0;i<4;i++)assert(visits_stack<1>({batch[i]},z.L)[0]==x[i]);
    for(int i=0;i<4;i++){
      assert(x[i]==z.visits(batch[i]));
      ++sequences;
    }
  }
  Plan a,b;
  a.a[0]=0;a.b[0]=1;a.a[1]=a.b[1]=0;b=a;swap(b.a[0],b.b[0]);
  Problem p;p.L=2;
  assert(p.visits(a)[0]==2&&p.visits(b)[0]==1); // same stochastic chain, different rotor trace.
  cout<<"direct inversion: "<<redirects<<" redirects / "<<swaps<<" exchanges / "<<m
      <<" response values; max error "<<setprecision(12)<<maxdiff<<". "
      <<bad<<" disconnected candidates skipped. "<<sequences<<" exact 4-lane/serial traces agree.\n";
}
