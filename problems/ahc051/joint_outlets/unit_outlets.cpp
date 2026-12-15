#define AHC051_OUTLETS_LIBRARY_ONLY
#include "final_solver.cpp"
#include <iomanip>

// Independent integer parameter test for closed intersection; do not call
// the production orientation helper. The overlaid endpoint exception is by ID.
static bool meets(const Problem& s,int a,int b,int c,int d){
    if(a==c||a==d||b==c||b==d)return false;
    const auto p=s.points[a], q=s.points[b], r=s.points[c], z=s.points[d];
    const long long vx=q.x-p.x,vy=q.y-p.y,wx=z.x-r.x,wy=z.y-r.y,dx=r.x-p.x,dy=r.y-p.y;
    long long det=vx*wy-vy*wx,alpha=dx*wy-dy*wx,beta=dx*vy-dy*vx;
    if(det==0) {
      if(beta!=0)return false;
      const auto ov=[](long long a,long long b,long long c,long long d){
        return max(min(a,b),min(c,d))<=min(max(a,b),max(c,d));
      };
      return ov(p.x,q.x,r.x,z.x)&&ov(p.y,q.y,r.y,z.y);
    }
    if(det<0){det=-det;alpha=-alpha;beta=-beta;}
    return 0<=alpha&&alpha<=det&&0<=beta&&beta<=det;
}
struct Truth {
    bool ok=false;
    long double score=0.L;
};
static Truth literal(const Problem& x,int site=-1,Node replacement={}) {
    auto g=x.g;
    if(site>=x.n)g[site]=replacement;
    vector<Edge> all{{x.in,x.root}};
    for(int i=x.n;i<x.in;++i)if(g[i].k>=0){
      if(g[i].k>=x.k)return {};
      for(int j:{g[i].a,g[i].b}){
        if(j<0||j>=x.in||(j>=x.n&&g[j].k<0))return {};
        all.push_back({i,j});
      }
    }
    for(int i=0;i<int(all.size());++i)for(int j=i+1;j<int(all.size());++j)
      if(meets(x,all[i].a,all[i].b,all[j].a,all[j].b))return {};
    vector<int> color(x.in);
    auto acyclic=[&](auto&& self,int u)->bool{
      if(color[u]==1)return false;
      if(color[u]==2)return true;
      color[u]=1;
      if(u>=x.n&&g[u].k>=0)if(!self(self,g[u].a)||!self(self,g[u].b))return false;
      color[u]=2;return true;
    };
    for(int v=0;v<x.in;++v)if(!acyclic(acyclic,v))return {};
    long double total=0.;
    for(int c=0;c<x.n;++c) {
      vector<long double> cache(x.in,-1.);
      auto score=[&](auto&& self,int u)->long double{
        if(u<x.n)return x.id[u]==c?1.L:0.L;
        if(cache[u]>=0.)return cache[u];
        const long double p=x.p[g[u].k][c];
        return cache[u]=p*self(self,g[u].a)+(1.L-p)*self(self,g[u].b);
      };
      total+=score(score,x.root);
    }
    return {true,total};
}
static Problem fixture(bool obstruction,bool ancestor) {
    Problem x;
    x.n=4;x.m=2;x.k=1;x.in=6;x.root=4;x.id={0,1,2,3};
    x.points={{7,5},{6,5},{14,10},{12,11},{10,10},{12,9},{0,5000}};
    x.g.resize(x.in);x.g[4]={0,1,0};
    if(obstruction)x.g[5]={3,3,0};
    if(ancestor)x.g[5]={4,4,0};
    x.p.resize(x.k);x.p[0].fill(.50);
    return x;
}
int main(){
    {
      auto x=fixture(true,false);outlets::Meter m;
      assert(literal(x).ok);outlets::Context<Problem> d(x);
      assert(!d.reachable[5]);
      const auto ts=d.targets(4,m);
      assert(find(ts.begin(),ts.end(),2)==ts.end()&&!literal(x,4,{2,1,0}).ok);
      x=fixture(false,false);outlets::Context<Problem> e(x);
      const auto us=e.targets(4,m);
      assert(e.rank[2]<e.rank[4]&&find(us.begin(),us.end(),2)!=us.end()&&literal(x,4,{2,2,0}).ok);
      x=fixture(false,true);outlets::Context<Problem> f(x);
      const auto vs=f.targets(4,m);
      assert(!f.reachable[5]&&find(vs.begin(),vs.end(),5)==vs.end()&&!literal(x,4,{5,5,0}).ok);
    }
    mt19937_64 rng(0xe43b6ad4152c7511ULL);
    int clean=0,sites=0,strict=0,earlier=0,dupe=0,orphan=0;
    long long pairs=0,tclaims=0;
    long double maxerror=0.L;
    for(int t=0;t<540;++t){
      Problem x;
      x.n=4;x.m=8;x.k=6;x.in=x.n+x.m;x.root=x.n;
      x.points.resize(x.in+1);x.points[x.in]={0,5000};
      x.id={0,1,2,3};shuffle(x.id.begin(),x.id.end(),rng);
      set<pair<int,int>> used{{0,5000}};
      for(int i=0;i<x.in;++i){
        int a,b;
        do{a=2+rng()%65;b=2+rng()%65;}while(!used.emplace(a,b).second);
        x.points[i]={a,b};
      }
      x.g.resize(x.in);x.p.resize(x.k);
      for(auto& p:x.p)for(int c=0;c<x.n;++c)p[c]=(1+rng()%9)/10.;
      vector<int> installed{0,1,2,3};vector<Edge> e{{x.in,x.root}};
      for(int u=x.in-1;u>=x.n;--u){
        vector<int> cand;
        for(int v:installed)
          if(none_of(e.begin(),e.end(),[&](Edge f){return meets(x,u,v,f.a,f.b);}))cand.push_back(v);
        if(cand.empty())continue;
        const int a=cand[rng()%cand.size()],b=cand[rng()%cand.size()];
        x.g[u]={a,b,int(rng()%x.k)};installed.push_back(u);e.push_back({u,a});e.push_back({u,b});
      }
      if(x.g[x.root].k<0)continue;
      const auto base=literal(x);
      assert(base.ok);
      ++clean;
      outlets::Meter m;outlets::Context<Problem> d(x);
      assert(fabsl(base.score-d.whole())<1e-12L);
      for(int v=x.n;v<x.in;++v)if(d.reachable[v]){
        const auto select=d.targets(v,m);
        const auto got=d.choose_for(v,m);
        ++sites;
        for(int a:installed){
          const bool accept=literal(x,v,{a,a,0}).ok;
          assert(accept==(find(select.begin(),select.end(),a)!=select.end()));
          ++tclaims;
        }
        long double best=base.score;
        for(int a:installed)for(int b:installed)for(int f=0;f<x.k;++f){
          auto z=literal(x,v,{a,b,f});
          if(z.ok){best=max(best,z.score);++pairs;}
        }
        auto score=literal(x,v,got.node);
        assert(score.ok&&fabsl(score.score-best)<1e-10L);
        long double err=fabsl(score.score-base.score-got.gain);
        maxerror=max(maxerror,err);
        assert(err<1e-10L);
        if(got.gain>outlets::eps){
          ++strict;
          earlier+=(d.rank[got.node.a]<d.rank[v]||d.rank[got.node.b]<d.rank[v]);
          dupe+=(got.node.a==got.node.b);
          orphan+=(!d.reachable[got.node.a]||!d.reachable[got.node.b]);
        }
      }
    }
    assert(earlier>0&&dupe>0&&orphan>0);
    cout<<setprecision(17)<<"geom_fixtures=3 graphs="<<clean<<" sites="<<sites
        <<" legal_target_claims="<<tclaims<<" legal_triples="<<pairs
        <<" improvements="<<strict<<" earlier="<<earlier<<" same_destination="<<dupe
        <<" uses_unreachable="<<orphan<<" max_error="<<maxerror<<"\n";
}
