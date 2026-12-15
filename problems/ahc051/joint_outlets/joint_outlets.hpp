#pragma once
// AHC051: exact joint replacement of a placed sorter's type and its two arcs.
// Official graph/geometry specification:
// https://atcoder.jp/contests/ahc051/tasks/ahc051_a
namespace outlets {
constexpr double eps=1e-11;
struct Meter {
  long long trials=0, sweeps=0, sites=0, legal=0, blocked=0, ancestor=0, dots=0, changed=0;
  long long topology=0, both=0, earlier=0, revived=0, bypass=0, same=0, grafts=0, restarts=0;
  double gain=0.;
};
struct Choice {Node node; double gain=0.;};
template<class P> struct Context {
  const P& x;
  vector<int> graph, order, rank;
  vector<vector<int>> parents;
  vector<Edge> edges;
  vector<Mass> flow, value;
  vector<char> reachable;
  explicit Context(const P& x_):x(x_),rank(x.in,-1),parents(x.in),
                                flow(x.in),value(x.in),reachable(x.in) {
    vector<int> indegree(x.in);
    edges.push_back({x.in,x.root});
    for(int u=0;u<x.in;++u) {
      if(u>=x.n&&x.g[u].k<0)continue;
      graph.push_back(u);
      if(u<x.n)continue;
      for(int v:{x.g[u].a,x.g[u].b}) {
        assert(0<=v&&v<x.in&&(v<x.n||x.g[v].k>=0));
        edges.push_back({u,v});
        parents[v].push_back(u);
        ++indegree[v];
      }
    }
    for(int u:graph)if(!indegree[u])order.push_back(u);
    for(size_t it=0;it<order.size();++it){
      const int u=order[it];
      if(u>=x.n)for(int v:{x.g[u].a,x.g[u].b})if(!--indegree[v])order.push_back(v);
    }
    assert(order.size()==graph.size());
    for(int i=0;i<int(order.size());++i)rank[order[i]]=i;
    flow[x.root].fill(1.);
    reachable[x.root]=1;
    for(int u:order)if(u>=x.n&&reachable[u]){
      const auto [a,b,t]=x.g[u];
      for(int c=0;c<x.n;++c){flow[a][c]+=flow[u][c]*x.p[t][c];flow[b][c]+=flow[u][c]*(1.-x.p[t][c]);}
      reachable[a]=reachable[b]=1;
    }
    for(int u:order|views::reverse) {
      if(u<x.n){value[u][x.id[u]]=1.;continue;}
      const auto [a,b,t]=x.g[u];
      for(int c=0;c<x.n;++c)value[u][c]=value[a][c]*x.p[t][c]+value[b][c]*(1.-x.p[t][c]);
    }
  }
  double whole() const {
    double q=0.;
    for(int c=0;c<x.n;++c)q+=value[x.root][c];
    return q;
  }
  vector<int> targets(int v,Meter& m) const {
    vector<char> forbidden(x.in);
    vector<int> todo{v};
    forbidden[v]=1;
    for(size_t i=0;i<todo.size();++i)for(int a:parents[todo[i]])if(!forbidden[a]) {
      forbidden[a]=1;todo.push_back(a);
    }
    vector<int> result;
    for(int u:graph) {
      if(forbidden[u]) {m.ancestor+=(u!=v);continue;}
      bool permitted=true;
      for(Edge b:edges) if(b.a!=v&&x.crosses({v,u},b)) {permitted=false;break;}
      if(permitted)result.push_back(u);
      else ++m.blocked;
    }
    m.legal+=result.size();
    assert(std::find(result.begin(),result.end(),x.g[v].a)!=result.end());
    assert(std::find(result.begin(),result.end(),x.g[v].b)!=result.end());
    return result;
  }
  Choice choose_for(int v,Meter& m) const {
    ++m.sites;
    const auto cand=targets(v,m);
    const auto old=x.g[v];
    double base=0.;
    for(int c=0;c<x.n;++c)base+=flow[v][c]*(value[old.a][c]*x.p[old.k][c]+value[old.b][c]*(1.-x.p[old.k][c]));
    vector<Mass> g(cand.size());
    vector<double> sum(cand.size());
    for(int i=0;i<int(cand.size());++i)for(int c=0;c<x.n;++c) {
      g[i][c]=flow[v][c]*value[cand[i]][c];
      sum[i]+=g[i][c];
    }
    m.dots+=static_cast<long long>(cand.size())*x.k;
    Choice out{old,0.};
    for(int t=0;t<x.k;++t) {
      double a=-1.,b=-1.;
      int u=-1,w=-1;
      const auto* weight=x.p[t].data();
      for(int i=0;i<int(cand.size());++i) {
        const auto* prod=g[i].data();
        double v1=0.;
        for(int c=0;c<x.n;++c)v1+=prod[c]*weight[c];
        const double v2=sum[i]-v1;
        if(v1>a){a=v1;u=cand[i];}
        if(v2>b){b=v2;w=cand[i];}
      }
      const double delta=a+b-base;
      if(delta>out.gain+eps)out={{u,w,t},delta};
    }
    return out;
  }
};
}
