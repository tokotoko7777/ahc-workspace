#pragma once
// Experiment module: relies on the Problem interface of the single-file solver.
namespace grid_majority51 {
struct Stat{int considered=0,positive=0,partial=0,placed=0;double predicted=0,real=0;};
inline double poly(double p,int need){
  if(need==2)return p*p*(3.-2.*p);
  return p*p*p*(10.+p*(-15.+6.*p));
}
template<class P> bool apply(P& p,int need,int beams,Clock::time_point stop,Stat& s){
  assert(need==2||need==3);
  const int nn=need*need;
  const outlets::Context<P> d(p);
  struct Worth{int v,a,b,k;bool swap;double gain;};
  std::vector<Worth> starts;
  for(int v:p.top)if(v>=p.n){
    const auto [a,b,k]=p.g[v];
    if(a==b)continue;
    Mass h{};
    for(int j=0;j<p.n;++j)h[j]=d.flow[v][j]*(d.value[a][j]-d.value[b][j]);
    double best=0.;int t=-1;bool flip=false;
    for(int i=0;i<p.k;++i)for(int f=0;f<2;++f){
      double gain=0;
      for(int j=0;j<p.n;++j){double u=p.p[i][j];if(f)u=1-u;gain+=h[j]*(poly(u,need)-p.p[k][j]);}
      if(gain>best){best=gain;t=i;flip=f;}
    }
    if(best>outlets::eps){starts.push_back({v,a,b,t,flip,best});++s.positive;s.predicted+=best;}
  }
  std::sort(starts.begin(),starts.end(),[](const auto& a,const auto& b){return a.gain>b.gain;});
  std::vector<int> order;
  for(int z=1;z<2*need-1;++z)for(int i=0;i<need;++i){
    int j=z-i;if(0<=j&&j<need)order.push_back(i*need+j);
  }
  std::vector<int> empty;
  for(int v=p.n;v<p.in;++v)if(p.g[v].k<0)empty.push_back(v);
  if(int(empty.size())<nn-1)return false;
  for(const auto& q:starts){
    if(Clock::now()>=stop||++s.considered>24)break;
    constexpr int max_grid=9;
    const double reach=need+1.,mid=.5*(need-1), denominator=reach*reach-mid*mid;
    const auto X=p.points[q.a],Y=p.points[q.b],O=p.points[q.v];
    const double ax=(reach*(X.x-O.x)-mid*(Y.x-O.x))/denominator;
    const double ay=(reach*(X.y-O.y)-mid*(Y.y-O.y))/denominator;
    const double bx=(reach*(Y.x-O.x)-mid*(X.x-O.x))/denominator;
    const double by=(reach*(Y.y-O.y)-mid*(X.y-O.y))/denominator;
    std::vector<std::vector<std::pair<double,int>>> lists(nn);
    for(int z:order){
      const int i=z/need,j=z%need;const double x=O.x+ax*i+bx*j,y=O.y+ay*i+by*j;
      auto& w=lists[z];
      for(int u:empty){const double dx=p.points[u].x-x,dy=p.points[u].y-y;w.emplace_back(dx*dx+dy*dy,u);}
      const int n=std::min(int(w.size()),12);std::partial_sort(w.begin(),w.begin()+n,w.end());w.resize(n);
    }
    std::vector<Edge> orig;for(auto e:d.edges)if(e.a!=q.v)orig.push_back(e);
    struct State {
      std::array<int,max_grid> site{};
      std::array<Edge,2*max_grid> edges{};
      int used=0;double sum=0.;
    };
    std::vector<State> states(1);states[0].site.fill(-1);states[0].site[0]=q.v;
    for(int z:order){
      if(Clock::now()>=stop){states.clear();break;}
      std::vector<State> next;
      for(const auto& a:states)for(auto [dist,u]:lists[z]){
        if(std::find(a.site.begin(),a.site.end(),u)!=a.site.end())continue;
        const int i=z/need,j=z%need;
        std::array<Edge,4> add;int m=0;
        if(i>0)add[m++]={a.site[z-need],u};
        if(j>0)add[m++]={a.site[z-1],u};
        if(i+1==need)add[m++]={u,q.a};
        if(j+1==need)add[m++]={u,q.b};
        bool legal=true;
        for(int t=0;t<m&&legal;++t){
          for(Edge e:orig)if(p.crosses(add[t],e)){legal=false;break;}
          if(legal)for(int o=0;o<a.used;++o)if(p.crosses(add[t],a.edges[o])){legal=false;break;}
          if(legal)for(int o=0;o<t;++o)if(p.crosses(add[t],add[o])){legal=false;break;}
        }
        if(!legal)continue;
        auto b=a;b.site[z]=u;b.sum+=dist;
        for(int t=0;t<m;++t)b.edges[b.used++]=add[t];
        next.push_back(b);++s.partial;
      }
      if(next.empty()){states.clear();break;}
      const int k=std::min(int(next.size()),beams);
      std::partial_sort(next.begin(),next.begin()+k,next.end(),[](const auto& a,const auto& b){return a.sum<b.sum;});
      next.resize(k);states.swap(next);
    }
    if(states.empty())continue;
    const auto& z=states[0];
    assert(z.used==2*nn);
    const Node old=p.g[q.v];
    for(int i=0;i<need;++i)for(int j=0;j<need;++j){
      const int a=i+1==need?q.a:z.site[(i+1)*need+j];
      const int b=j+1==need?q.b:z.site[i*need+j+1];
      p.g[z.site[i*need+j]]=q.swap?Node{b,a,q.k}:Node{a,b,q.k};
    }
    const double gain=outlets::Context<P>(p).whole()-d.whole();
    assert(std::abs(gain-q.gain)<1e-9);
    if(gain<=outlets::eps){
      p.g[q.v]=old;for(int i:order)p.g[z.site[i]]=Node{};continue;
    }
    ++s.placed;s.real+=gain;p.reorder();return true;
  }
  return false;
}
}
