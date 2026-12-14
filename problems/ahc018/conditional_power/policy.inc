// Fixed-cell digging policy: all inputs come from the official prior or honest brackets.
// DP cost is scaled by an integer survival mass; the chosen plan follows failed replies.
namespace conditional_power {
constexpr int HMAX = 5000, MASS = 10000;
struct Feature { int kind, band, center, scale; };
struct Bracket { int lo = 0, hi = 0; };
int cgroup(int c) { return c <= 4 ? 0 : c <= 32 ? 1 : 2; }

template<class Adjacent>
Feature feature(const vector<Bracket>& window, int p, Adjacent step) {
  int msum=0, wsum=0, tilt=0, cnt=0, two=0;
  for(int d=0;d<4;++d){
    int q=step(p,1,d);
    if(q<0 || !window[q].hi)continue;
    auto [lo,hi]=window[q];
    int m=(lo+hi)/2, w=hi-lo+1;
    ++cnt; msum+=m; wsum+=w;
    int r=step(p,2,d);
    if(r<0 || !window[r].hi)continue;
    ++two;
    auto [l2,h2]=window[r];
    int m2=(l2+h2)/2, rel=max(6,m/12), blur=(w+h2-l2+1)/2;
    int cap=m/2+12;
    tilt+=clamp((m-m2)*3*rel/(4*rel+3*blur),-cap,cap);
  }
  if(!cnt)return {0,0,0,256};
  int center=clamp((msum+tilt)/cnt,10,HMAX);
  int span=max(8,msum/(10*cnt)+wsum/(3*cnt));
  int band=(center>80)+(center>240)+(center>640)+(center>1400);
  return {cnt>=2?3:two?2:1,band,center,span};
}

struct Optimizer {
  array<int,HMAX+1> survival{}, next{}, queue{};
  array<int64_t,HMAX+1> F{};

  void distribution(int c,Feature f,int paid) {
    // Quantiles are *unconditional* on paid. DP queries only the remaining tail q >= paid.
    pair<int,int> point[NPIN+7];
    int count=1; point[0]={9,0};
    auto push=[&](int x,int y){
      x=clamp(x,10,HMAX);
      assert(x>=point[count-1].first && y>=point[count-1].second);
      if(x==point[count-1].first)point[count-1].second=y;
      else point[count++]={x,y};
    };
    auto& residual=quantile[cgroup(c)][f.kind][f.band];
    for(int j=0;j<NPIN;++j)push(f.center+residual[j]*f.scale/256,10*pin[j]);
    const int high=point[count-1].first;
    const int spread=max(12,f.kind?f.scale:high/8);
    push(high+spread,9990);
    push(high+2*spread,9995);
    push(high+4*spread,9998);
    push(high+8*spread,9999);
    push(HMAX,MASS);  // HMAX is the exact bound, not a command after success.
    int at=1;
    for(int p=paid;p<HMAX;++p){
      if(p<10){survival[p]=MASS;continue;}
      while(point[at].first<p)++at;
      auto [x1,c1]=point[at];
      auto [x0,c0]=point[at-1];
      survival[p]=MASS-c0-(c1-c0)*(p-x0)/(x1-x0);
    }
    survival[HMAX]=0;
  }

  void optimize(int hi,int paid,int c) {
    // F[a] = min_{b>a} [ R(a)*(C+b-a) + F[b] ].
    // Slopes b are inserted high -> low, queried x=R(a) low -> high.
    assert(0<=paid && paid<hi && hi<=HMAX && survival[hi]==0);
    F[hi]=0; next[hi]=hi;
    int head=0,end=1; queue[0]=hi;
    auto eval=[&](int b,int x){return F[b]+int64_t(b)*x;};
    for(int a=hi-1;a>=paid;--a){
      int x=survival[a];
      while(end-head>=2 && eval(queue[head],x)>=eval(queue[head+1],x))++head;
      int b=queue[head]; next[a]=b;
      F[a]=eval(b,x) + int64_t(x)*(c-a);
      while(end-head>=2){
        int q=queue[end-1],p=queue[end-2];
        if((F[q]-F[p])*(q-a)<(F[a]-F[q])*(p-q))break;
        --end;
      }
      queue[end++]=a;
    }
  }

  void fit(int c,Feature f,int paid){
    distribution(c,f,paid);
    optimize(HMAX,paid,c);
  }
};
} // namespace conditional_power
