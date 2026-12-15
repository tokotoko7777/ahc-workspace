#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
#ifndef ENABLE_PIN
#define ENABLE_PIN 1
#endif
#ifndef TUNE_MODE
#define TUNE_MODE 4
#endif
#ifndef TUNE_SHARE
#define TUNE_SHARE 72
#endif
#ifndef GEOMETRY
#define GEOMETRY 1
#endif
#ifndef BUDGET_MS
#define BUDGET_MS 450
#endif
#ifndef DIAGNOSTIC
#define DIAGNOSTIC 0
#endif
#ifndef FIXED_REPEATS
#define FIXED_REPEATS 0
#endif
#ifndef PALETTE
#define PALETTE 0
#endif
#ifndef FUTURE
#define FUTURE 0
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=128,Z=N-1,V=N*N,M=150,K=3;
constexpr int NULLP=-1;
using Rack=array<uint16_t,K>;
struct Step{
  int16_t u=-1,c=-1,v=-1,d=-1;
  uint8_t repeat=0,type=0;
};
struct Node{Rack rack;int cost,rank,parent;Step leg;};
struct Plan{int cost=INT_MAX;Rack initial{};vector<Step> legs;};
struct Axis{int lo,hi;};
struct Stats{
  long long probes=0,dups=0,expanded=0,axis_trials=0,diffs=0;
  int unlock_sweeps=0,unlock_gain=0;
  int strategy_attempt=0,strategy_accept=0,repair_checked=0,repair_kept=0,repair_gain=0,pin_before=0;
  int runs=0,warmed=0,front=0,chose_two=0,chose_reuse=0,chose_chain=0,walk_between=0;
  long long diag_total=0,diag_reuse=0,diag_walkdiff=0,diag_reuse_gain=0,diag_walkdiff_gain=0;
};
int md(int p,int q){return abs((p>>7)-(q>>7))+abs((p&127)-(q&127));}
int point(int y,int x){assert(0<=y&&y<N&&0<=x&&x<N);return (y<<7)|x;}
int reflected(int p,int c){return point(2*(c>>7)-(p>>7),2*(c&127)-(p&127));}
Axis leg(int c,int n=N){return {max(0,2*c-n+1),min(n-1,2*c)};}
Axis min_interval(int a,int mirror,Axis feasible){
  return {clamp(min(a,mirror),feasible.lo,feasible.hi),clamp(max(a,mirror),feasible.lo,feasible.hi)};
}
int clamp_interval(int x,Axis a){return clamp(x,a.lo,a.hi);}
int one_axis(int a,int b,int c,int n=N){
  int x=clamp_interval(a,leg(c,n));return abs(a-x)+abs(2*c-b-x);
}
int reuse_axis(int a,int b,int c,int n=N){
  int target=2*c+b;
  const auto f=leg(c,n);
  int u=clamp_interval(target/3,f),v=clamp_interval((target+2)/3,f);
  return min(abs(a-u)+abs(target-3*u),abs(a-v)+abs(target-3*v));
}
Axis reuse_v(int u,int c,int b,int n=N){
  auto f=leg(u,n);int p=2*c-u,r=2*u-b;
  Axis out{max(f.lo,min(p,r)),min(f.hi,max(p,r))};assert(out.lo<=out.hi);
  return out;
}
int diff_axis(int a,int b,int c,int d,int n=N){
  int q=2*c-2*d+b;
  int u=clamp_interval(a,leg(c,n));
  return abs(a-u)+abs(q-u);
}
Axis diff_v(int u,int c,int d,int b,int n=N){
  auto f=leg(d,n);int p=2*c-u,r=2*d-b;
  Axis out{max(f.lo,min(p,r)),min(f.hi,max(p,r))};assert(out.lo<=out.hi);
  return out;
}
optional<Axis> old_two_axis(int a,int b,int c,int d,int n=N){
  int z=n-1,h=2*(d-c);
  auto f=leg(c,n);f.lo=max(f.lo,-h);f.hi=min(f.hi,z-h);
  if(f.lo>f.hi)return nullopt;
  return min_interval(a,b-h,f);
}
Axis chain_u(int c,int j,int n=N){
  const int z=n-1;
  int a=1,b=-1;Axis f{0,z};
  for(int level=1;level<=j;++level){
    int x=0;
    if(b>0){x=b;f.lo=max(f.lo,c-(c/x));f.hi=min(f.hi,c+(z-c)/x);}
    else{x=-b;f.lo=max(f.lo,c-(z-c)/x);f.hi=min(f.hi,c+c/x);}
    int v=2*a-b;a=b;b=v;
  }
  return f;
}
int factor(int j){
  int a=1,b=-1;
  for(int i=0;i<j;++i){int c=2*a-b;a=b;b=c;}
  return a;
}
pair<int,int> chain_opts(int c,int b,int j){
  auto f=chain_u(c,j);assert(f.lo<=f.hi);
  int coeff=factor(j);
  int num=b+(coeff-1)*c;
  if(coeff<0)coeff=-coeff,num=-num;
  int q=num/coeff-(num%coeff<0);
  return {clamp_interval(q,f),clamp_interval(q+1,f)};
}
int chain_axis(int b,int u,int c,int j){return abs(c+factor(j)*(u-c)-b);}
int chain_place(int u,int c,int j){
  int m=factor(j);
  return point((c>>7)+m*((u>>7)-(c>>7)),(c&127)+m*((u&127)-(c&127)));
}
uint64_t key(Rack a){return (uint64_t(a[0])<<28)|(uint64_t(a[1])<<14)|a[2];}
void order(Rack& a){
  if(a[0]>a[1])swap(a[0],a[1]);if(a[1]>a[2])swap(a[1],a[2]);if(a[0]>a[1])swap(a[0],a[1]);
}

struct Problem{
  int t;
  array<int,M+1> p;
  array<array<uint8_t,N>,M+1> oy,ox,ry,rx;
  Stats st;
  static constexpr unsigned MASK=(1<<16)-1;
  vector<uint64_t> slots=vector<uint64_t>(MASK+1);
  vector<int> ids=vector<int>(MASK+1),stamps=vector<int>(MASK+1);
  int epoch=0;
  void read(){
    int n,m,k;cin>>n>>m>>k>>t;assert(n==N&&m==M&&k==K);
    for(int& i:p){int y,x;cin>>y>>x;i=point(y,x);}
    for(int s=0;s<M;++s){
      int a=p[s],b=p[s+1];
      for(int q=0;q<N;++q){
        oy[s][q]=one_axis(a>>7,b>>7,q);
        ox[s][q]=one_axis(a&127,b&127,q);
        ry[s][q]=reuse_axis(a>>7,b>>7,q);
        rx[s][q]=reuse_axis(a&127,b&127,q);
      }
    }
  }
  Rack starts(int t0,int mode=0)const{
    Rack r;mt19937 rng(730800+t0);
    for(int i=0;i<K;++i){
      int j=t0?int(rng()%(3+(t0%4)*3)):i;
      int a=p[j],b=p[j+1];
      int y=((a>>7)+(b>>7))/2,x=((a&127)+(b&127))/2;
      if(t0){
        y=clamp(y+int(rng()%7)-3,0,Z);
        x=clamp(x+int(rng()%7)-3,0,Z);
        if(mode==1&&(t0+i)%5==0){
          y=clamp((3*(a>>7)-(b>>7))/2,0,Z);x=clamp((3*(a&127)-(b&127))/2,0,Z);
        }
      }
      r[i]=point(y,x);
    }
    order(r);return r;
  }
  int free_rank(const Rack& rack,int s,int mode)const{
    if(s>=M)return 0;
    int best=md(p[s],p[s+1]);
    const int base=best;
    for(int c:rack){
      best=min(best,1+oy[s][c>>7]+ox[s][c&127]);
      if constexpr(FUTURE&1)if(mode>=2)best=min(best,2+ry[s][c>>7]+rx[s][c&127]);
    }
    if constexpr(FUTURE&2){
      if(s+1<M){
        int after=md(p[s+1],p[s+2]),val=after;
        for(int c:rack)val=min(val,1+oy[s+1][c>>7]+ox[s+1][c&127]);
        return 4*(base-best)+(after-val);
      }
    }
    return 4*(base-best);
  }
  static auto samples(Axis y,Axis x,int focus){
    return array{point(y.lo,x.lo),point(y.lo,x.hi),point(y.hi,x.lo),point(y.hi,x.hi),
       point((y.lo+y.hi)/2,(x.lo+x.hi)/2),
       point(clamp_interval(focus>>7,y),clamp_interval(focus&127,x))};
  }
  template<size_t C,class Fn>static void unique_do(const array<int,C>& a,Fn&& fn){
    for(size_t i=0;i<C;++i)if(find(a.begin(),a.begin()+i,a[i])==a.begin()+i)fn(a[i]);
  }
  void diagnose(const Rack& r,int s){
    int a=p[s],b=p[s+1],walk=md(a,b),base=walk,reuse=walk,new_diff=walk;
    for(int c:r){
      base=min(base,1+oy[s][c>>7]+ox[s][c&127]);
      reuse=min(reuse,2+ry[s][c>>7]+rx[s][c&127]);
    }
    for(int k=0;k<K;++k)for(int l=0;l<K;++l)if(k!=l){
      int c=r[k],d=r[l];
      auto y=old_two_axis(a>>7,b>>7,c>>7,d>>7);
      auto x=old_two_axis(a&127,b&127,c&127,d&127);
      if(y&&x){
        int v=point(y->lo,x->lo);
        base=min(base,2+md(a,v)+md(reflected(reflected(v,c),d),b));
      }
      int n=2+diff_axis(a>>7,b>>7,c>>7,d>>7)+diff_axis(a&127,b&127,c&127,d&127);
      new_diff=min(new_diff,n);
    }
    ++st.diag_total;st.diag_reuse+=reuse<base;st.diag_reuse_gain+=max(0,base-reuse);
    st.diag_walkdiff+=new_diff<base;st.diag_walkdiff_gain+=max(0,base-new_diff);
  }
  Plan search(Rack initial,int width,Clock::time_point deadline,int mode,bool diagnostics=false){
    vector<vector<Node>> layers(M+1);
    layers[0].push_back({initial,0,0,-1,{}});
    for(int s=0;s<M;++s){
      if(Clock::now()>=deadline)return {};
      ++epoch;
      auto& cur=layers[s];
      vector<Node> next;next.reserve(cur.size()*(mode>=2?24:12));
      const int a=p[s],b=p[s+1],walking=md(a,b);
      const int focus=s+1==M?b:point(((b>>7)+(p[s+2]>>7))/2,((b&127)+(p[s+2]&127))/2);
      auto add=[&](Rack rack,int price,int from,Step move0){
        ++st.probes;
        order(rack);
        int cost=cur[from].cost+price;
        uint64_t k=key(rack);
        uint64_t h=(k^(k>>23))*0x9e3779b97f4a7c15ull;
        unsigned at=(h^(h>>31))&MASK;
        while(stamps[at]==epoch&&slots[at]!=k)at=(at+1)&MASK;
        if(stamps[at]==epoch){
          ++st.dups;
          if(cost>=next[ids[at]].cost)return;
          next[ids[at]]={rack,cost,32*cost-3*free_rank(rack,s+1,mode),from,move0};
        }else{
          stamps[at]=epoch;slots[at]=k;ids[at]=next.size();
          next.push_back({rack,cost,32*cost-3*free_rank(rack,s+1,mode),from,move0});
        }
      };
      for(int i=0;i<int(cur.size());++i){
        ++st.expanded;
        auto r=cur[i].rack;
        if(diagnostics&&i<4)diagnose(r,s);
        add(r,walking,i,{});
        for(int k=0;k<K;++k){
          const int c=r[k];
          if(k&&r[k-1]==c)continue;
          int price=1+oy[s][c>>7]+ox[s][c&127];
          if(price<=walking+3){
            auto y=min_interval(a>>7,2*(c>>7)-(b>>7),leg(c>>7));
            auto x=min_interval(a&127,2*(c&127)-(b&127),leg(c&127));
            unique_do(samples(y,x,focus),[&](int u){
              auto to=r;to[k]=u;add(to,price,i,{(int16_t)u,(int16_t)c});
            });
            if constexpr(PALETTE){
              int u=point(clamp_interval(focus>>7,leg(c>>7)),clamp_interval(focus&127,leg(c&127)));
              int p0=1+md(a,u)+md(reflected(u,c),b);
              if(p0<=min(walking+4,price+8)){
                auto to=r;to[k]=u;add(to,p0,i,{(int16_t)u,(int16_t)c});
              }
            }
          }
          if(mode>=2&&mode!=3){
            int best=2+ry[s][c>>7]+rx[s][c&127];
            if(best<=walking+4){
              int cy=c>>7,cx=c&127;
              int r0=2*cy+(b>>7),s0=2*cx+(b&127);
              Axis y=leg(cy),x=leg(cx);
              int u0=clamp_interval(r0/3,y),u1=clamp_interval((r0+2)/3,y);
              int v0=clamp_interval(s0/3,x),v1=clamp_interval((s0+2)/3,x);
              unique_do(array{point(u0,v0),point(u1,v0),point(u0,v1),point(u1,v1)},[&](int u){
                int q=2+md(a,u)+abs(r0-3*(u>>7))+abs(s0-3*(u&127));
                if(q>best+((mode==6)?8:2)||q>walking+5)return;
                ++st.axis_trials;
                Axis yy=reuse_v(u>>7,cy,b>>7),xx=reuse_v(u&127,cx,b&127);
                unique_do(samples(yy,xx,focus),[&](int v){
                  auto to=r;to[k]=v;
                  add(to,q,i,{(int16_t)u,(int16_t)c,(int16_t)v,(int16_t)u,0,1});
                });
              });
            }
          }
          if(mode==5||mode==6){
            for(int j=3;j<=((mode==6)?5:4);++j){
              auto [y0,y1]=chain_opts(c>>7,b>>7,j);
              auto [x0,x1]=chain_opts(c&127,b&127,j);
              unique_do(array{point(y0,x0),point(y1,x0),point(y0,x1),point(y1,x1)},[&](int u){
                int q=j+md(a,u)+chain_axis(b>>7,u>>7,c>>7,j)+chain_axis(b&127,u&127,c&127,j);
                if(q>walking+3)return;
                auto to=r;to[k]=chain_place(u,c,j-1);
                add(to,q,i,{(int16_t)u,(int16_t)c,-1,-1,(uint8_t)j});
              });
            }
          }
        }
        if(mode==1||mode==3||mode==4||mode==6){
          for(int k=0;k<K;++k)for(int l=0;l<K;++l)if(k!=l){
            int c=r[k],d=r[l];
            if(mode==1){
              auto y=old_two_axis(a>>7,b>>7,c>>7,d>>7),x=old_two_axis(a&127,b&127,c&127,d&127);
              if(!y||!x)continue;
              int q=point(y->lo,x->lo),price=2+md(a,q)+md(reflected(reflected(q,c),d),b);
              if(price>walking+3)continue;
              unique_do(samples(*y,*x,focus),[&](int u){
                int v=reflected(u,c);auto to=r;to[k]=u;to[l]=v;
                add(to,price,i,{(int16_t)u,(int16_t)c,(int16_t)v,(int16_t)d});
              });
            }else{
              const int q=2+diff_axis(a>>7,b>>7,c>>7,d>>7)+diff_axis(a&127,b&127,c&127,d&127);
              if(q>walking+3)continue;
              ++st.diffs;
              Axis y=min_interval(a>>7,2*(c>>7)-2*(d>>7)+(b>>7),leg(c>>7));
              Axis x=min_interval(a&127,2*(c&127)-2*(d&127)+(b&127),leg(c&127));
              unique_do(samples(y,x,focus),[&](int u){
                Axis yy=diff_v(u>>7,c>>7,d>>7,b>>7),xx=diff_v(u&127,c&127,d&127,b&127);
                int v0=reflected(u,c);
                int v=point(clamp_interval(v0>>7,yy),clamp_interval(v0&127,xx));
                int w=point(clamp_interval(focus>>7,yy),clamp_interval(focus&127,xx));
                unique_do(array{v,w},[&](int z){
                  auto to=r;to[k]=u;to[l]=z;
                  add(to,q,i,{(int16_t)u,(int16_t)c,(int16_t)z,(int16_t)d});
                });
              });
            }
          }
        }
      }
      auto cmp=[](const auto& a,const auto& b){
        return tie(a.rank,a.cost,a.rack)<tie(b.rank,b.cost,b.rack);
      };
      if(int(next.size())>width){nth_element(next.begin(),next.begin()+width,next.end(),cmp);next.resize(width);}
      sort(next.begin(),next.end(),cmp);layers[s+1]=move(next);
    }
    Plan r{layers[M][0].cost,initial,vector<Step>(M)};
    int index=0;
    for(int s=M;s;--s){auto& q=layers[s][index];r.legs[s-1]=q.leg;index=q.parent;}
    ++st.runs;
    return r;
  }
  void write(const Plan& plan){
    for(int c:plan.initial)cout<<(c>>7)<<' '<<(c&127)<<'\n';
    int cur=p[0],moves=0,seen=0;Rack r=plan.initial;
    const auto verify=[&](){if(seen<M&&p[seen+1]==cur)++seen;};
    const auto walk=[&](int to){
      while((cur>>7)<(to>>7)){cout<<"D\n";cur+=N;++moves;verify();}
      while((cur>>7)>(to>>7)){cout<<"U\n";cur-=N;++moves;verify();}
      while((cur&127)<(to&127)){cout<<"R\n";++cur;++moves;verify();}
      while((cur&127)>(to&127)){cout<<"L\n";--cur;++moves;verify();}
    };
    const auto jump=[&](int c){
      auto a=find(r.begin(),r.end(),c);assert(a!=r.end());
      *a=cur;cout<<"J "<<(c>>7)<<' '<<(c&127)<<'\n';
      cur=reflected(cur,c);++moves;verify();
    };
    for(int i=0;i<M;++i){
      auto [u,c,v,d,rep,type]=plan.legs[i];
      if(u>=0){
        walk(u);int previous=cur;
        jump(c);
        if(rep){
          ++st.chose_chain;
          for(int j=1;j<rep;++j){
            int now=cur;jump(previous);previous=now;
          }
        }else if(d>=0){
          ++st.chose_two;if(type==1)++st.chose_reuse;
          if(cur!=v)++st.walk_between;
          walk(v);jump(d);
        }
      }
      walk(p[i+1]);
    }
    assert(moves==plan.cost&&moves<=t&&seen==M);
  }
  struct Scheduling {
    array<int8_t,M> op{};
    array<array<int16_t,3>,M> pre{},post{};
    array<bool,M> locked{};
    array<Step,M> base{};
    int lock_cost=0;
    Scheduling(){op.fill(-1);for(auto& q:pre)q.fill(-1);for(auto& q:post)q.fill(-1);}
  };
  Scheduling decode_schedule(const Plan& plan)const{
    Scheduling h;
    Rack r=plan.initial;
    for(int i=0;i<M;++i){
      auto f=plan.legs[i];int a=p[i],b=p[i+1];
      if(f.u<0)continue;
      int k=find(r.begin(),r.end(),f.c)-r.begin();assert(k<K);
      if(f.repeat){
        h.locked[i]=true;h.base[i]=f;h.pre[i][k]=r[k];
        h.post[i][k]=r[k]=chain_place(f.u,f.c,f.repeat-1);
        h.lock_cost+=md(a,f.u)+f.repeat+md(chain_place(f.u,f.c,f.repeat),b);
      }else if(f.d>=0&&f.type==0){
        int l=-1;for(int j=0;j<K;++j)if(j!=k&&r[j]==f.d){l=j;break;}
        assert(l>=0);
        h.locked[i]=true;h.base[i]=f;
        h.pre[i][k]=r[k];h.pre[i][l]=r[l];
        h.post[i][k]=r[k]=f.u;h.post[i][l]=r[l]=f.v;
        h.lock_cost+=md(a,f.u)+2+md(reflected(f.u,f.c),f.v)+md(reflected(f.v,f.d),b);
      }else{
        h.op[i]=k+(f.d>=0?3:0);
        r[k]=f.d>=0?f.v:f.u;
      }
    }
    return h;
  }
  static constexpr int INF_COORD=900000;
  static pair<int,int> reuse_pinned(int a,int b,int c,int v,int n=N){
    auto w=leg(c,n);w.lo=max(w.lo,(v+1)/2);w.hi=min(w.hi,(v+n-1)/2);
    if(w.lo>w.hi)return {INF_COORD,-1};
    const int s=v+b;
    auto f=[&](int u){return abs(a-u)+abs(2*c-u-v)+abs(2*u-s);};
    int j=clamp_interval(s/2,w),k=clamp_interval((s+1)/2,w);
    int x=f(j),y=f(k);
    return x<=y?pair{x,j}:pair{y,k};
  }
  // Given each possible old center and its accumulated cost, find the
  // cheapest source for every new center by two monotonically sliding RMQs.
  static void one_sweep(const array<int,N>& old,array<int,N>& dst,array<uint8_t,N>& prev,
                        int a,int b){
    int q1[N],q2[N],l1=0,h1=0,l2=0,h2=0,fill1=-1,fill2=-1;
    for(int u=0;u<N;++u){
      int lo=(u+1)/2,hi=(u+Z)/2,s=u+b;
      int end1=min(hi,s/2),start2=max(lo,(s+1)/2);
      while(fill1<end1){
        int x=++fill1,c=old[x]-2*x;
        while(l1<h1&&old[q1[h1-1]]-2*q1[h1-1]>c)--h1;
        q1[h1++]=x;
      }
      while(fill2<hi){
        int x=++fill2,c=old[x]+2*x;
        while(l2<h2&&old[q2[h2-1]]+2*q2[h2-1]>c)--h2;
        q2[h2++]=x;
      }
      while(l1<h1&&q1[l1]<lo)++l1;
      while(l2<h2&&q2[l2]<start2)++l2;
      int x=l1<h1?q1[l1]:-1,y=l2<h2?q2[l2]:-1;
      pair<int,int> l={x<0?INF_COORD:old[x]+s-2*x,x};
      pair<int,int> r={y<0?INF_COORD:old[y]-s+2*y,y};
      auto [val,k]=min(l,r);
      dst[u]=min(INF_COORD,val+abs(a-u));prev[u]=k<0?0:k;
    }
  }
  vector<vector<uint16_t>> pin_matrix=vector<vector<uint16_t>>(2*M);
  const vector<uint16_t>& pins(int leg_i,int dim){
    auto& q=pin_matrix[leg_i*2+dim];if(!q.empty())return q;
    q.resize(N*N);
    int a=dim?p[leg_i]&127:p[leg_i]>>7,b=dim?p[leg_i+1]&127:p[leg_i+1]>>7;
    for(int v=0;v<N;++v)for(int c=0;c<N;++c){
      auto [cost,_]=reuse_pinned(a,b,c,v);
      q[v*N+c]=(uint16_t)min(16000,cost);
    }
    return q;
  }
  // A locked pair resets the token and pins the previous center; it does
  // not couple two distinct tokens inside a free segment.
  struct AxisTrace{
    int total=0,initial=-1;
    array<uint8_t,M> from{},to{};
  };
  AxisTrace tune_axis(const Scheduling& h,int token,int dim,bool trace){
    array<int,N> now{},next;
    array<uint8_t,N> prev;
    vector<array<uint8_t,N>> history;
    if(trace)history.resize(M);
    const int shift=dim?0:7;
    const auto get=[&](int x){return (x>>shift)&127;};
    for(int i=0;i<M;++i){
      const int op=h.op[i];
      if(h.pre[i][token]>=0){
        int at=get(h.pre[i][token]),q=get(h.post[i][token]);
        int base=now[at];now.fill(INF_COORD);now[q]=base;
      }else if(op>=0&&op%3==token){
        if(op<3){
          one_sweep(now,next,prev,get(p[i]),get(p[i+1]));
        }else{
          const auto& cost=pins(i,dim);
          for(int v=0;v<N;++v){
            int best=INF_COORD,from=0;
            for(int c=0;c<N;++c){
              if(cost[v*N+c]==16000)continue;
              int q=now[c]+cost[v*N+c];
              if(q<best){best=q;from=c;}
            }
            next[v]=best;prev[v]=from;
          }
        }
        if(trace)history[i]=prev;
        now=next;
      }
    }
    auto it=min_element(now.begin(),now.end());
    AxisTrace r;r.total=*it;
    if(trace){
      int next=it-now.begin();
      for(int i=M-1;i>=0;--i){
        if(h.pre[i][token]>=0){
          assert(next==get(h.post[i][token]));next=get(h.pre[i][token]);
        }else if(h.op[i]>=0&&h.op[i]%3==token){
          r.to[i]=next;next=history[i][next];r.from[i]=next;
        }
      }
      r.initial=next;
    }
    return r;
  }
  int charge(const Scheduling& h,int token){
    return tune_axis(h,token,0,false).total+tune_axis(h,token,1,false).total;
  }
  int fixed(const Scheduling& h)const{
    int cost=h.lock_cost;
    for(int i=0;i<M;++i)if(!h.locked[i]){
      cost+=h.op[i]<0?md(p[i],p[i+1]):1+(h.op[i]>=3);
    }
    return cost;
  }
  Plan build(const Scheduling& h){
    Plan r{fixed(h),{},vector<Step>(M)};
    for(int i=0;i<M;++i)if(h.locked[i])r.legs[i]=h.base[i];
    for(int k=0;k<K;++k){
      auto u=tune_axis(h,k,0,true),v=tune_axis(h,k,1,true);
      r.cost+=u.total+v.total;r.initial[k]=point(u.initial,v.initial);
      for(int i=0;i<M;++i)if(h.op[i]>=0&&h.op[i]%3==k){
        int c=point(u.from[i],v.from[i]),n=point(u.to[i],v.to[i]);
        if(h.op[i]<3)r.legs[i]={(int16_t)n,(int16_t)c};
        else{
          auto [_,y]=reuse_pinned(p[i]>>7,p[i+1]>>7,u.from[i],u.to[i]);
          auto [ignored_col,x]=reuse_pinned(p[i]&127,p[i+1]&127,v.from[i],v.to[i]);
          int launch=point(y,x);
          r.legs[i]={(int16_t)launch,(int16_t)c,(int16_t)n,(int16_t)launch,0,1};
        }
      }
    }
    return r;
  }
  void pinned_repair(Plan& a){
    if constexpr(!ENABLE_PIN)return;
    for(int i=0;i<M;++i){
      auto f=a.legs[i];
      if(f.u<0||f.d>=0||f.repeat)continue;
      const auto [cost_y,y]=reuse_pinned(p[i]>>7,p[i+1]>>7,f.c>>7,f.u>>7);
      const auto [cost_x,x]=reuse_pinned(p[i]&127,p[i+1]&127,f.c&127,f.u&127);
      const int val=cost_y+cost_x+2;
      const int before=1+md(p[i],f.u)+md(reflected(f.u,f.c),p[i+1]);
      ++st.repair_checked;
      if(val<before){
        int u=point(y,x);
        a.legs[i]={(int16_t)u,f.c,f.u,(int16_t)u,0,1};
        a.cost+=val-before;
        ++st.repair_kept;st.repair_gain+=before-val;
      }
    }
  }
  Plan strategy(Plan seed,Clock::time_point end,int mode){
    const auto init=Clock::now();
    auto h=decode_schedule(seed),take=h;
    if(mode==1||mode==2||mode==4){
      // The seed comes from a one-jump/distinct-two-jump beam; no
      // free reused legs have been assigned before this search.
      for(int i=0;i<M;++i)if(!h.locked[i]&&h.op[i]>=3)h.op[i]-=3;
      take=h;
    }
    array<int,K> old{};
    for(int k=0;k<K;++k)old[k]=charge(h,k);
    int current=old[0]+old[1]+old[2]+fixed(h),best=current;
    mt19937 rng(753371);
    vector<int> leads;
    for(int i=0;i<M;++i)if(!h.locked[i])leads.push_back(i);
    while(Clock::now()<end&&!leads.empty()){
      const int f=leads[rng()%leads.size()];
      int action=rng()%8;
      int g=f;
      if(action==0)g=leads[rng()%leads.size()];
      if(action==1){
        int trial=clamp(f+int(rng()%23)-11,0,M-1);
        if(!h.locked[trial])g=trial;
      }
      const int of=h.op[f],og=h.op[g];
      if(f!=g)swap(h.op[f],h.op[g]);
      else if(action==2)h.op[f]=-1;
      else if(action==3&&(mode==3||mode==5)&&of>=0)h.op[f]=(of+3)%6;
      else {
        int q=rng()%3;
        if(mode==3||mode==5){
          if(of>=3||rng()%12==0)q+=3;
        }
        h.op[f]=q;
      }
      if(h.op[f]==of&&h.op[g]==og)continue;
      uint8_t bits=0;
      for(int q:{of,og,int(h.op[f]),int(h.op[g])})if(q>=0)bits|=1<<(q%3);
      auto val=old;
      for(int k=0;k<K;++k)if(bits>>k&1)val[k]=charge(h,k);
      int cost=val[0]+val[1]+val[2]+fixed(h);
      const double frac=double((Clock::now()-init).count())/max(1.,double((end-init).count()));
      const double heat=max(.25,9.0*(1-frac));
      ++st.strategy_attempt;
      if(cost<=current||(cost<current+50&&uniform_real_distribution<double>(0,1)(rng)<exp((current-cost)/heat))){
        ++st.strategy_accept;current=cost;old=val;
        if(cost<best){best=cost;take=h;}
      }else{h.op[f]=of;h.op[g]=og;}
    }
    auto refined=build(take);assert(refined.cost==best);
    if(refined.cost<seed.cost)seed=move(refined);
    if(mode==2||mode==4||mode==5){
      auto copy=seed;pinned_repair(copy);if(copy.cost<seed.cost)seed=move(copy);
    }
    return seed;
  }


  struct TokenRole{int first=-1,second=-1;};
  using Roles=array<TokenRole,M>;
  Roles label(const Plan& a)const{
    Roles ret;auto r=a.initial;
    for(int s=0;s<M;++s){
      auto q=a.legs[s];
      if(q.u<0)continue;
      int id=find(r.begin(),r.end(),q.c)-r.begin();assert(id<K);
      ret[s].first=id;
      if(q.repeat){r[id]=chain_place(q.u,q.c,q.repeat-1);continue;}
      if(q.d<0){r[id]=q.u;continue;}
      if(q.type==1){ret[s].second=id;r[id]=q.v;continue;}
      int d=-1;for(int j=0;j<K;++j)if(j!=id&&r[j]==q.d){d=j;break;}
      assert(d>=0);ret[s].second=d;r[id]=q.u;r[d]=q.v;
    }
    return ret;
  }
  int actual_cost(const Plan& a)const{
    int val=0;
    for(int s=0;s<M;++s){
      auto q=a.legs[s];
      if(q.u<0){val+=md(p[s],p[s+1]);continue;}
      val+=md(p[s],q.u);
      if(q.repeat){val+=q.repeat+md(chain_place(q.u,q.c,q.repeat),p[s+1]);continue;}
      int q1=reflected(q.u,q.c);++val;
      if(q.d<0)val+=md(q1,p[s+1]);
      else val+=md(q1,q.v)+1+md(reflected(q.v,q.d),p[s+1]);
    }
    return val;
  }
  void unlock_axis(Plan& plan,const Roles& role,int token,int dim){
    const int shift=dim?0:7;
    const auto get=[&](int x){return (x>>shift)&127;};
    const auto put=[&](int16_t& z,int v){z=int16_t((z&~(127<<shift))|(v<<shift));};
    array<int,N> cur{},next;
    vector<array<uint8_t,N>> link(M);
    for(int i=0;i<M;++i){
      if(role[i].first!=token&&role[i].second!=token)continue;
      auto& f=plan.legs[i];
      if(f.repeat){
        assert(role[i].first==token);
        const int before=get(f.c),after=get(chain_place(f.u,f.c,f.repeat-1));
        const int w=cur[before];cur.fill(INF_COORD);cur[after]=w;continue;
      }
      if(f.type==1){
        const auto& q=pins(i,dim);
        for(int v=0;v<N;++v){
          int best=INF_COORD,from=0;
          for(int c=0;c<N;++c){
            if(q[v*N+c]==16000)continue;
            int w=cur[c]+q[v*N+c];
            if(w<best){best=w;from=c;}
          }
          next[v]=best;link[i][v]=from;
        }
      }else{
        int a=get(p[i]),b=get(p[i+1]);
        if(f.d>=0){
          if(role[i].first==token)b=get(f.v);
          else a=get(reflected(f.u,f.c));
        }
        one_sweep(cur,next,link[i],a,b);
      }
      cur=next;
    }
    int current=min_element(cur.begin(),cur.end())-cur.begin();
    for(int i=M-1;i>=0;--i){
      if(role[i].first!=token&&role[i].second!=token)continue;
      auto& f=plan.legs[i];
      if(f.repeat){current=get(f.c);continue;}
      const int v=current;current=link[i][v];
      if(f.type==1){
        auto [cost,u]=reuse_pinned(get(p[i]),get(p[i+1]),current,v);
        assert(cost<INF_COORD);put(f.c,current);put(f.v,v);put(f.u,u);put(f.d,u);
      }else if(role[i].first==token){
        put(f.c,current);put(f.u,v);
      }else{
        put(f.d,current);put(f.v,v);
      }
    }
    plan.initial[token]=uint16_t((plan.initial[token]&~(127<<shift))|(current<<shift));
  }
  void unlock(Plan& a,Clock::time_point end){
    for(int pass=0;pass<12&&Clock::now()<end;++pass){
      const auto roles=label(a);const int before=a.cost;
      for(int i=0;i<3&&Clock::now()<end;++i){
        auto before=a.cost;
        int token=pass%2?2-i:i;
        unlock_axis(a,roles,token,0);unlock_axis(a,roles,token,1);
        a.cost=actual_cost(a);
        assert(a.cost<=before);
        ++st.unlock_sweeps;
        st.unlock_gain+=before-a.cost;
      }
      if(pass%3==0)pinned_repair(a);
      if(a.cost==before&&pass>=2)break;
    }
  }


  Plan solve(Clock::time_point deadline){
    auto initial=starts(0);Plan best{t,initial,vector<Step>(M)};
    const auto offer=[&](Plan a){if(a.cost<best.cost)best=move(a);};
    offer(search(initial,24,deadline,0,DIAGNOSTIC==1));
    offer(search(initial,64,deadline,0));
    offer(search(initial,24,deadline,1));
    st.warmed=best.cost;
    if constexpr(DIAGNOSTIC){
      if constexpr(DIAGNOSTIC==2){
        auto r=best.initial;
        for(int i=0;i<M;++i){
          diagnose(r,i);
          auto f=best.legs[i];
          if(f.u<0)continue;
          auto x=find(r.begin(),r.end(),f.c);assert(x!=r.end());
          *x=f.u;
          if(f.d>=0){
            auto z=find(r.begin(),r.end(),f.d);assert(z!=r.end());
            *z=f.v;
          }
        }
      }
      return best;
    }
    for(int run=0;FIXED_REPEATS?run<FIXED_REPEATS:Clock::now()<deadline;++run){
      static constexpr int widths[]={64,104,144,80,176,128,216,168};
      int w=widths[run%size(widths)];
      if constexpr(GEOMETRY>=2)w=max(22,w*3/5);
      int mode=GEOMETRY;
      if(GEOMETRY==7)mode=run%3==1?5:2;
      auto r=search(starts(run,0),w,deadline,mode);
      if(r.cost==INT_MAX)break;
      if(r.cost<best.cost)++st.front;
      offer(move(r));
    }
    return best;
  }
};
}
int main(){
  auto start=Clock::now();
  ios::sync_with_stdio(false);cin.tie(nullptr);
  auto p=make_unique<Problem>();p->read();
  auto end=start+chrono::milliseconds(BUDGET_MS);
  auto warm_end=TUNE_MODE?start+chrono::milliseconds(BUDGET_MS*(100-TUNE_SHARE)/100):end;
  auto best=p->solve(warm_end);
  p->st.pin_before=best.cost;
  if constexpr(TUNE_MODE){
    auto tun_end=(TUNE_MODE>=4)?end-chrono::milliseconds(BUDGET_MS/12):end;
    best=p->strategy(move(best),tun_end,TUNE_MODE);
    if constexpr(TUNE_MODE>=4)p->unlock(best,end);
  }
  p->write(best);
  auto& s=p->st;
  cerr<<"moves="<<best.cost<<" warm="<<s.warmed<<" runs="<<s.runs<<" viable="<<s.front
      <<" probes="<<s.probes<<" dups="<<s.dups<<" expanded="<<s.expanded
      <<" reuse_axis="<<s.axis_trials<<" diffs="<<s.diffs<<" two="<<s.chose_two
      <<" reused_coord="<<s.chose_reuse<<" chain="<<s.chose_chain<<" middle_walk="<<s.walk_between
      <<" diag_total="<<s.diag_total<<" diag_reuse="<<s.diag_reuse<<" diag_reuse_gain="<<s.diag_reuse_gain
      <<" diag_distinct="<<s.diag_walkdiff<<" diag_distinct_gain="<<s.diag_walkdiff_gain
      <<" tune_before="<<s.pin_before<<" tune_trials="<<s.strategy_attempt<<" tune_kept="<<s.strategy_accept
      <<" pin_trials="<<s.repair_checked<<" pin_kept="<<s.repair_kept<<" pin_gain="<<s.repair_gain
      <<" usec="<<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
  return 0;
}

