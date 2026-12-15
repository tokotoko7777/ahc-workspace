#include <bits/stdc++.h>
#ifndef AHC_HALF_SWAP_INTERVAL_HPP
#define AHC_HALF_SWAP_INTERVAL_HPP
#include <algorithm>
#include <optional>
#include <utility>

// In usable half-open range [lo,hi), list all starts of length 2*|a-b|
// intervals whose equal-half swap exchanges slots a and b. Return inclusive
// endpoints of the contiguous start interval, or nullopt (including a==b).
inline std::optional<std::pair<int,int>> half_swap_interval_starts(int lo,int hi,int a,int b){
  if(a>b)std::swap(a,b);
  if(a<lo||b>=hi||a==b)return std::nullopt;
  const int delta=b-a;
  const int first=std::max(lo,a-delta+1),last=std::min(a,hi-2*delta);
  if(first>last)return std::nullopt;
  return std::pair{first,last};
}
#endif

using namespace std;
#ifndef AHC068_STRIPS
#define AHC068_STRIPS 1
#endif
#ifndef AHC068_WIDEN
#define AHC068_WIDEN 2
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=20,V=N*N;
using Board=array<int,V>;
struct Op{char d;int r,c,h,w;};
struct Problem{
  Board initial;
  array<string,N> east;
  array<string,N-1> south;
  array<vector<int>,V> adj;
  vector<int> order;
  array<int,V> tree_parent{};
  bool adaptive=false;
  int arrival_bonus=0;
  void make_order(int root,uint32_t seed,bool adapt){
      adaptive=adapt;order.clear();tree_parent.fill(-2);
      tree_parent[root]=-1;order.push_back(root);
      for(int j=0;j<int(order.size());++j){
        int p=order[j];auto v=adj[p];
        for(int t=v.size()-1;t>0;--t){
          seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
          swap(v[t],v[seed%(t+1)]);
        }
        for(int q:v)if(tree_parent[q]==-2)tree_parent[q]=p,order.push_back(q);
      }
      assert(order.size()==V);
      ranges::reverse(order);
  }
  array<array<uint8_t,V>,V> md{};
  array<array<int16_t,V>,V> gd{};
  mutable long long work=0,widened=0;
  void graph_metric(){
    for(int p=0;p<V;++p){
      gd[p].fill(-1);
      array<int,V> q{};q[0]=p;gd[p][p]=0;int end=1;
      for(int i=0;i<end;++i){
        const int v=q[i];
        for(int u:adj[v])if(gd[p][u]<0){gd[p][u]=gd[p][v]+1;q[end++]=u;}
      }
    }
  }
  void read(){
    int n;cin>>n;assert(n==N);
    for(int& x:initial)cin>>x;
    for(auto& s:east)cin>>s;
    for(auto& s:south)cin>>s;
    auto edge=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
    for(int y=0;y<N;++y)for(int x=0;x<N;++x){
      if(x+1<N&&east[y][x]=='0')edge(N*y+x,N*y+x+1);
      if(y+1<N&&south[y][x]=='0')edge(N*y+x,N*(y+1)+x);
    }
    for(int p=0;p<V;++p)for(int q=0;q<V;++q)
      md[p][q]=abs(p/N-q/N)+abs(p%N-q%N);
    array<bool,V> seen{};
    const int root=(N/2)*N+N/2;
    seen[root]=true;order.push_back(root);
    for(int i=0;i<int(order.size());++i)for(int u:adj[order[i]])if(!seen[u]){
      seen[u]=true;order.push_back(u);
    }
    assert(order.size()==V);ranges::reverse(order);
  }
  vector<Op> solve(bool strip,Clock::time_point deadline,int wide=0)const{
    Board at=initial,pos{};
    for(int p=0;p<V;++p)pos[at[p]]=p;
    array<bool,V> active;active.fill(true);
    vector<Op> out;
    array<int,V> children{};
    if(adaptive)for(int p:tree_parent)if(p>=0)++children[p];
    for(int ii=0;ii<V;++ii){
      int target=order[ii];
      if(adaptive){
        int key=-1;target=-1;
        for(int p:order)if(active[p]&&!children[p]){
           int q=pos[p],value=(q==p?4096:80-3*int(gd[p][q]));
           if(q!=p){
             // Prefer cheap leaves that are themselves holding a card with
             // a difficult remaining trip; that card will ride the placement.
             value+=min(22,int(gd[p][at[p]]));
           }
           if(value>key||target<0)key=value,target=p;
        }
        assert(target>=0);
        const int p=tree_parent[target];if(p>=0)--children[p];
      }
      if(pos[target]==target){active[target]=false;continue;}
      if(strip&&Clock::now()>=deadline)return {};
      array<array<int,2>,V> lo,hi;
      if(strip){
        for(int p=0;p<V;++p){
          int y=p/N,x=p%N;
          lo[p][0]=x;lo[p][1]=y;
          if(active[p]&&x&&active[p-1]&&east[y][x-1]=='0')lo[p][0]=lo[p-1][0];
          if(active[p]&&y&&active[p-N]&&south[y-1][x]=='0')lo[p][1]=lo[p-N][1];
        }
        for(int p=V-1;p>=0;--p){
          int y=p/N,x=p%N;
          hi[p][0]=x+1;hi[p][1]=y+1;
          if(active[p]&&x+1<N&&active[p+1]&&east[y][x]=='0')hi[p][0]=hi[p+1][0];
          if(active[p]&&y+1<N&&active[p+N]&&south[y][x]=='0')hi[p][1]=hi[p+N][1];
        }
      }
      const int source=pos[target];
      array<int,V> parent,queue,layer;
      layer[target]=0;
      parent.fill(-1);parent[target]=target;queue[0]=target;
      int count=1;
      for(int head=0;head<count&&parent[source]<0;++head){
        const int p=queue[head];
        auto add=[&](int u){if(parent[u]<0&&active[u]){parent[u]=p;layer[u]=layer[p]+1;queue[count++]=u;}};
        for(int u:adj[p])add(u);
        if(strip)for(int d=0;d<2;++d){
          const int coord=d?p/N:p%N,step=d?N:1,radius=(hi[p][d]-lo[p][d])/2;
          for(int z=max(lo[p][d],coord-radius);z<min(hi[p][d],coord+radius+1);++z)
            if(z!=coord)add(p+(z-coord)*step);
        }
      }
      assert(parent[source]>=0);
      for(int p=source;p!=target;){
        int q_final=-1;Op op{};int merit=INT_MIN;
        const auto delta=[&](int a,int b){
          int u=at[a],v=at[b],z;
          if(wide)z=int(gd[a][u])+gd[b][v]-gd[a][v]-gd[b][u];
          else z=int(md[a][u])+md[b][v]-md[a][v]-md[b][u];
          return z+arrival_bonus*((a==v)+(b==u)-(a==u)-(b==v));
        };
        auto examine=[&](int q){
          const int d=(p/N!=q/N),step=d?N:1;
          const int x=d?p/N:p%N,y=d?q/N:q%N,diff=abs(x-y);
          const auto limits=half_swap_interval_starts(strip?lo[p][d]:min(x,y),
              strip?hi[p][d]:max(x,y)+1,x,y);
          if(!limits)return;
          const int orth=(d?p%N:p/N);
          auto line=[&](int j,int l){
            const int start=d?l*N+j:j*N+l;
            int result=0;
            for(int i=0;i<diff;++i){
              const int a=start+i*step;result+=delta(a,a+diff*step);
            }
            return result;
          };
          for(int l=limits->first;l<=limits->second;++l){
            const int primary=line(orth,l);
            int plus[2]{},chosen[2]{};
            if(wide)for(int side=0;side<2;++side){
              int total=0;const int sign=side?1:-1;
              for(int span=1;span<=3;++span){
                int j=orth+sign*span;
                if(j<0||j>=N)break;
                int top=d?l*N+j:j*N+l;
                if(!active[top]||lo[top][d]>l||hi[top][d]<l+2*diff)break;
                bool cross=true;
                for(int x=l;x<l+2*diff&&cross;++x)
                  cross=(d?east[x][j-(sign>0)]:south[j-(sign>0)][x])=='0';
                if(!cross)break;
                total+=line(j,l);++work;
                if(total>plus[side]){plus[side]=total;chosen[side]=span;}
              }
            }
            const int value=primary+plus[0]+plus[1];
            if(value>merit){
              merit=value;q_final=q;
              const int cross0=orth-(wide>=2?chosen[0]:0);
              const int span=1+(wide>=2?chosen[0]+chosen[1]:0);
              op={d?'V':'H',d?l:cross0,d?cross0:l,d?2*diff:span,d?span:2*diff};
            }
          }
        };
        examine(parent[p]);
        if(wide>=3)for(int d=0;d<2;++d){
          const int coord=d?p/N:p%N,step=d?N:1,radius=(hi[p][d]-lo[p][d])/2;
          for(int z=max(lo[p][d],coord-radius);z<min(hi[p][d],coord+radius+1);++z){
             if(z==coord)continue;
             int q=p+(z-coord)*step;
             if(q!=parent[p]&&parent[q]>=0&&layer[q]+1==layer[p])examine(q);
          }
        }
        assert(q_final>=0);out.push_back(op);
        int h=op.h,w=op.w,s;
        if(op.d=='V')h/=2,s=h*N;else w/=2,s=w;
        widened+=(op.d=='V'?op.w:op.h)>1;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
          int a=(op.r+y)*N+op.c+x,b=a+s;
          assert(active[a]&&active[b]);
          swap(at[a],at[b]);pos[at[a]]=a;pos[at[b]]=b;
        }
        assert(pos[target]==q_final);p=q_final;
      }
      assert(at[target]==target);
      active[target]=false;
    }
    for(int i=0;i<V;++i)assert(at[i]==i);
    assert(out.size()<=100000);
    return out;
  }
};
}
