#define AHC068_COMPRESS_BASE 2
#define AHC068_TRIPLE_AREA 60
#pragma GCC optimize("O3")
// engine.hpp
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

// sweep.hpp
#ifndef AHC068_MS
#define AHC068_MS 1680
#endif
#ifndef AHC068_ARM
#define AHC068_ARM 11
#endif
#ifndef AHC068_FUSION
#define AHC068_FUSION 2
#endif
#ifndef AHC068_FIXED
#define AHC068_FIXED 0
#endif
struct Random {uint32_t x=68121991;
  uint32_t next(){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
};
namespace {
constexpr int D=N/2,P=N+1,S=P*P;
struct Plans {
  struct Move {Op op;uint8_t plane,pairs;uint16_t a,b,c,d;};
  const Problem& p;
  vector<Move> rect;
  using Grid=array<int,S>;
  using Planes=array<Grid,2*D>;
  static int sub(const Grid& z,int r,int c,int y,int x){return z[y*P+x]+z[r*P+c]-z[y*P+c]-z[r*P+x];}
  static void prefix(Grid& g){
    for(int y=1;y<P;++y)for(int x=1;x<P;++x){int i=y*P+x;g[i]+=g[i-1]+g[i-P]-g[i-P-1];}
  }
  explicit Plans(const Problem& q):p(q){
    Grid e{},s{};
    for(int y=0;y<N;++y)for(int x=0;x<N;++x){
       int i=(y+1)*P+x+1;
       e[i]=(x<N-1&&p.east[y][x]=='1');
       s[i]=(y<N-1&&p.south[y][x]=='1');
    }
    prefix(e);prefix(s);
    for(int r=0;r<N;++r)for(int c=0;c<N;++c)
      for(int y=r+1;y<=N;++y)for(int x=c+1;x<=N;++x){
        int h=y-r,w=x-c;
        if(((h|w)&1)&&((h&w)&1))continue;
        if(sub(e,r,c,y,x-1)||sub(s,r,c,y-1,x))continue;
        if(h%2==0)add({'V',r,c,h,w},0,h/2,r,c,r+h/2,x);
        if(w%2==0)add({'H',r,c,h,w},1,w/2,r,c,y,c+w/2);
      }
  }
  void add(Op a,int axis,int shift,int r,int c,int y,int x){
     rect.push_back({a,uint8_t(axis*D+shift-1),uint8_t((y-r)*(x-c)),
        uint16_t(y*P+x),uint16_t(r*P+c),uint16_t(y*P+c),uint16_t(r*P+x)});
  }
  void apply(Board& b,int i)const{
    const auto a=rect[i].op;
    int h=a.h,w=a.w,d=0;
    if(a.d=='V')h/=2,d=h*N;else w/=2,d=w;
    for(int j=0;j<h;++j)for(int k=0;k<w;++k){
       int at=(a.r+j)*N+a.c+k;swap(b[at],b[at+d]);
    }
  }
  Planes compute(const Board& b,int lambda,int prof)const{
    Planes a{};
    auto cost=[&](int p0,int card){
       const int v=(prof==3?p.md[p0][card]:p.gd[p0][card]);
       if(prof>=4){
          const int side=prof==4?10:prof==5?5:4;
          const bool miss=p0/N/side!=card/N/side||p0%N/side!=card%N/side;
          return 6*v+100*miss+(v?lambda:0);
       }
       return v*(prof==1?7:10)+(v?lambda:0)+(prof==2?min(12,v)*3:0);
    };
    for(int axis=0;axis<2;++axis)for(int d=1;d<=D;++d){
       auto& g=a[D*axis+d-1];
       const int shift=axis?d:d*N, yr=N-(axis?0:d),xr=N-(axis?d:0);
       for(int y=0;y<yr;++y)for(int x=0;x<xr;++x){
          int u=y*N+x,v=u+shift,cu=b[u],cv=b[v];
          g[(y+1)*P+x+1]=cost(u,cu)+cost(v,cv)-cost(u,cv)-cost(v,cu);
       }
       prefix(g);
    }
    return a;
  }
  pair<int,int> best(const Board& b,int lambda,int prof,int mode,uint32_t seed,
                     int prev=-1,vector<pair<int,int>>* shortlist=nullptr)const{
    auto a=compute(b,lambda,prof);
    int at=-1,maxval=INT_MIN,raw=INT_MIN;
    for(int i=0;i<int(rect.size());++i){
       if(i==prev)continue;
       auto& t=rect[i];
       if(mode==1&&min(t.op.d=='V'?t.op.w:t.op.h,2)>1)continue;
       auto& g=a[t.plane];
       int v=g[t.a]+g[t.b]-g[t.c]-g[t.d];
       const int rank=32*v+int(((i*0x9e3779b9u)^seed)&31);
       if(rank>maxval)maxval=rank,at=i,raw=v;
       if(shortlist&&v>=-60){
           auto score=pair{rank,i};
           if(shortlist->size()<7||score>shortlist->back()){
             auto it=lower_bound(shortlist->begin(),shortlist->end(),score,greater<>());
             shortlist->insert(it,score);
             if(shortlist->size()>7)shortlist->pop_back();
           }
       }
    }
    return {raw,at};
  }
};
struct Fusion{
   vector<char> legal;
   int fused=0,canceled=0;
   static int code(const Op& o){return ((((o.r*20+o.c)*21+o.h)*21+o.w)<<1)|(o.d=='V');}
   explicit Fusion(const Plans& p):legal(2*20*20*21*21){
      for(auto x:p.rect)legal[code(x.op)]=1;
   }
   template<class F> static void pairs(const Op& o,F cb){
      int h=o.h,w=o.w,shift;
      if(o.d=='V')h/=2,shift=N*h;else w/=2,shift=w;
      for(int y=0;y<h;++y)for(int x=0;x<w;++x){
         int p=(o.r+y)*N+o.c+x;cb(p,p+shift);
      }
   }
   pair<int,Op> unit(const array<uint16_t,V>& p)const{
      int minr=N,minc=N,maxr=-1,maxc=-1,count=0;
      for(int i=0;i<V;++i)if(p[i]!=i){
         int y=i/N,x=i%N;
         minr=min(minr,y);maxr=max(maxr,y);minc=min(minc,x);maxc=max(maxc,x);
         ++count;
      }
      if(!count)return {2,{}};
      int h=maxr+1-minr,w=maxc+1-minc;
      if(h*w!=count)return {0,{}};
      for(char z:{'H','V'}){
         if((z=='H'?w:h)&1)continue;
         Op o{z,minr,minc,h,w};
         if(!legal[code(o)])continue;
         bool ok=true;pairs(o,[&](int a,int b){ok&=(p[a]==b&&p[b]==a);});
         if(ok)return {1,o};
      }
      return {0,{}};
   }
   pair<int,Op> sparse_unit(const array<uint16_t,V>& p,const int* used,int n)const{
      int minr=N,minc=N,maxr=-1,maxc=-1,count=0;
      for(int k=0;k<n;++k){
         int i=used[k];if(p[i]==i)continue;
         int y=i/N,x=i%N;
         minr=min(minr,y);maxr=max(maxr,y);minc=min(minc,x);maxc=max(maxc,x);
         ++count;
      }
      if(!count)return {2,{}};
      int h=maxr+1-minr,w=maxc+1-minc;
      if(h*w!=count)return {0,{}};
      for(char d:{'H','V'}){
         if((d=='H'?w:h)&1)continue;
         Op o{d,minr,minc,h,w};
         if(!legal[code(o)])continue;
         bool ok=true;pairs(o,[&](int a,int b){ok&=(p[a]==b&&p[b]==a);});
         if(ok)return {1,o};
      }
      return {0,{}};
   }
   void compact_both(vector<Op>& op,int width,Clock::time_point until){
      array<uint16_t,V> id{};iota(id.begin(),id.end(),0);
      auto p=id;int mark[V]{},stamp=0,used[V];
      for(int i=0;i+1<int(op.size());++i){
         if((i%8)==0&&Clock::now()>=until)return;
         auto f=id,iv=id;
         vector<pair<int,int>> early;
         pairs(op[i],[&](int a,int b){early.emplace_back(a,b);});
         for(int j=i+1;j<int(op.size())&&j<=i+width;++j){
            int type=0;
            Op candidate{};
            for(int side=0;side<2;++side){
               int n=0;++stamp;
               auto swap_in=[&](int a,int b) {
                   if(mark[a]!=stamp)mark[a]=stamp,used[n++]=a;
                   if(mark[b]!=stamp)mark[b]=stamp,used[n++]=b;
                   swap(p[a],p[b]);
               };
               if(side==0){
                 for(auto [a,b]:early)swap_in(f[a],f[b]);
                 pairs(op[j],swap_in);
               }else{
                 for(auto [a,b]:early)swap_in(a,b);
                 pairs(op[j],[&](int a,int b){swap_in(iv[a],iv[b]);});
               }
               auto [yes,w]=sparse_unit(p,used,n);
               for(int z=0;z<n;++z)p[used[z]]=used[z];
               if(yes){type=side+1;candidate=w;if(yes==2)type=3;break;}
            }
            if(type){
               if(type==3){
                 op.erase(op.begin()+j);op.erase(op.begin()+i);
                 ++canceled;
               }else if(type==1){
                 op[j]=candidate;op.erase(op.begin()+i);++fused;
               }else{
                 op[i]=candidate;op.erase(op.begin()+j);++fused;
               }
               i=max(-1,i-width-1);
               break;
            }
            pairs(op[j],[&](int a,int b){swap(f[iv[a]],f[iv[b]]);swap(iv[a],iv[b]);});
         }
      }
   }
   void compact(vector<Op>& op,int width,Clock::time_point until) {
      array<uint16_t,V> id{};iota(id.begin(),id.end(),0);
      for(int i=0;i+1<int(op.size());++i){
         if((i%8)==0&&Clock::now()>=until)return;
         auto f=id,iv=id;
         for(int j=i+1;j<int(op.size())&&j<=i+width;++j){
            auto p=id;
            pairs(op[i],[&](int a,int b){swap(p[f[a]],p[f[b]]);});
            pairs(op[j],[&](int a,int b){swap(p[a],p[b]);});
            auto [yes,w]=unit(p);
            if(yes){
               if(yes==1)op[j]=w,++fused;
               else op.erase(op.begin()+j),++canceled;
               op.erase(op.begin()+i);
               i=max(-1,i-width-1);
               break;
            }
            pairs(op[j],[&](int a,int b){swap(f[iv[a]],f[iv[b]]);swap(iv[a],iv[b]);});
         }
      }
   }
};
// A rectangle is an involution. Let P be the final source-label permutation
// of the old three operations. If X is a legal first replacement, Y=X∘P.
// Alter the labels of P at their inverse images to index Y, then verify all cells.
struct Triple68 {
    using Small=array<uint16_t,V>;
    using Hash=uint64_t;
    const Plans& plans;
    vector<Hash> table;
    unordered_multimap<Hash,int> catalogue;
    vector<int> code_to_rect;
    int tested=0,eligible=0,replacements=0,checks=0,probes=0,seen_rects=0;
    static Hash mix(Hash x) {
        x+=0x9e3779b97f4a7c15ULL;
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
        x=(x^(x>>27))*0x94d049bb133111ebULL;
        return x^(x>>31);
    }
    static void apply(Small& p,const Op& o){
        Fusion::pairs(o,[&](int a,int b){swap(p[a],p[b]);});
    }
    Hash term(int cell,int label)const{return table[cell*V+label];}
    explicit Triple68(const Plans& sr,Clock::time_point deadline):plans(sr),
           table(V*V),code_to_rect(2*N*N*(N+1)*(N+1),-1){
        for(size_t i=0;i<table.size();++i)table[i]=mix(i+10978816356ULL);
        catalogue.reserve(sr.rect.size());
        for(int i=0;i<int(sr.rect.size());++i){
            if((i&255)==0&&Clock::now()>=deadline)break;
            const auto& op=sr.rect[i].op;
            Hash h=0;
            Fusion::pairs(op,[&](int a,int b){ h^=term(a,a)^term(b,b)^term(a,b)^term(b,a);});
            catalogue.emplace(h,i);code_to_rect[Fusion::code(op)]=i;++seen_rects;
        }
    }
    bool find(const Small& wanted,int r0,int c0,int r1,int c1,Op& a,Op& b){
        if(r1<=r0||c1<=c0||(r1-r0)*(c1-c0)>AHC068_TRIPLE_AREA)return false;
        ++eligible;
        Small inverse{};
        Hash start=0;
        unsigned mask[2]{};
        for(int i=0;i<V;++i){
            const int to=wanted[i];
            inverse[to]=i;
            if(to==i)continue;
            start^=term(i,i)^term(i,to);
            if(int x=abs(i%N-to%N))mask[0]|=1u<<x;
            if(int y=abs(i/N-to/N))mask[1]|=1u<<y;
        }
        unsigned shifts[2]{};
        if(mask[0]&&mask[1]){
            if(__builtin_popcount(mask[0])!=1||__builtin_popcount(mask[1])!=1)return false;
            // One horizontal and one vertical; each nonzero projection
            // preserves that operation's exact scalar shift.
            shifts[0]=mask[0];shifts[1]=mask[1];
        }else if(mask[0]||mask[1]){
            int axis=mask[1]!=0;
            // Both operations parallel. Every affected displacement must
            // be s, t, s+t, or abs(s-t); never rely on the hash for pruning.
            for(int s=1;s<=N/2;++s)for(int t=1;t<=N/2;++t){
                unsigned possible=(1u<<s)|(1u<<t)|(1u<<(s+t))|(1u<<abs(s-t));
                if(!(mask[axis]&~possible)){shifts[axis]|=1u<<s;break;}
            }
        }
        if(!shifts[0]&&!shifts[1])return false;
        for(int r=r0;r<r1;++r)for(int c=c0;c<c1;++c)
          for(int h=1;h+r<=r1;++h)for(int w=1;w+c<=c1;++w)for(char axis:{'H','V'}){
            const int d=(axis=='V'),len=d?h:w;
            if((len&1)||!(shifts[d]&(1u<<(len/2))))continue;
            Op first{axis,r,c,h,w};
            const int k=code_to_rect[Fusion::code(first)];
            if(k<0)continue;
            ++probes;
            Hash moved=start;
            Fusion::pairs(first,[&](int x,int y){
                const int u=inverse[x],v=inverse[y];
                moved^=term(u,x)^term(v,y)^term(u,y)^term(v,x);
            });
            auto [lo,hi]=catalogue.equal_range(moved);
            for(;lo!=hi;++lo){
                ++checks;
                Small test;iota(test.begin(),test.end(),0);
                const Op second=plans.rect[lo->second].op;
                apply(test,first);apply(test,second);
                if(wanted==test){a=first;b=second;return true;}
            }
          }
        return false;
    }
    void compress(vector<Op>& ops,Clock::time_point stop){
        for(int i=0;i+2<int(ops.size());++i){
            if((i%8)==0&&Clock::now()>=stop)return;
            ++tested;
            int r0=N,c0=N,r1=0,c1=0;
            for(int j=i;j<i+3;++j){
                const auto& x=ops[j];r0=min(r0,x.r);c0=min(c0,x.c);r1=max(r1,x.r+x.h);c1=max(c1,x.c+x.w);
            }
            if((r1-r0)*(c1-c0)>AHC068_TRIPLE_AREA)continue;
            Small p;iota(p.begin(),p.end(),0);
            for(int j=i;j<i+3;++j)apply(p,ops[j]);
            Op a{},b{};
            if(!find(p,r0,c0,r1,c1,a,b))continue;
            ops[i]=a;ops[i+1]=b;ops.erase(ops.begin()+i+2);++replacements;
            i=max(-1,i-3);
        }
    }
};

// Direction 0 is horizontal; the transition key is undirected because every
// legal operation is an involution.
struct ExactTriple68 : Triple68 {
    array<vector<uint16_t>,V> by_cell;
    vector<vector<uint16_t>> by_transition;
    long long pivot_trials=0,pivot_reject=0,outside=0;
    static constexpr int stride=N*N*N;
    static int edge(int a,int b){
        if(a/N==b/N)return (a/N)*N*N+(a%N)*N+b%N;
        if(a%N==b%N)return stride+(a%N)*N*N+(a/N)*N+b/N;
        return -1;
    }
    static int point(const Op& o,int x) {
        const int r=x/N,c=x%N;
        if(r<o.r||r>=o.r+o.h||c<o.c||c>=o.c+o.w)return x;
        if(o.d=='V'){const int k=o.h/2;return r<o.r+k?x+k*N:x-k*N;}
        const int k=o.w/2;return c<o.c+k?x+k:x-k;
    }
    explicit ExactTriple68(const Plans& sr):Triple68(sr,Clock::time_point::max()),by_transition(2*stride){
        assert(sr.rect.size()<65536);
        for(int i=0;i<int(sr.rect.size());++i){
            Fusion::pairs(sr.rect[i].op,[&](int a,int b){
                by_cell[a].push_back(i);by_cell[b].push_back(i);
                by_transition[edge(a,b)].push_back(i);by_transition[edge(b,a)].push_back(i);
            });
        }
    }
    bool exact(const Small& p,Op& x,Op& y){
        Small inv{};
        int pivot=-1;
        size_t choice=~size_t(0);
        Hash root=0;
        unsigned mask[2]{};
        for(int i=0;i<V;++i){
            const int q=p[i];
            inv[q]=i;
            if(q==i)continue;
            root^=term(i,i)^term(i,q);
            if(int d=abs(i%N-q%N))mask[0]|=1u<<d;
            if(int d=abs(i/N-q/N))mask[1]|=1u<<d;
            const int t=edge(i,q);
            const size_t size=by_cell[i].size()+(t<0?0:by_transition[t].size());
            if(size<choice){choice=size;pivot=i;}
        }
        if(pivot<0)return false;
        unsigned shifts[2]{};
        if(mask[0]&&mask[1]){
            if(__builtin_popcount(mask[0])!=1||__builtin_popcount(mask[1])!=1)return false;
            shifts[0]=mask[0];shifts[1]=mask[1];
        }else{
            const int axis=mask[1]!=0;
            for(int a=1;a<=N/2;++a)for(int b=1;b<=N/2;++b){
                unsigned pss=(1u<<a)|(1u<<b)|(1u<<(a+b))|(1u<<abs(a-b));
                if(!(mask[axis]&~pss)){shifts[axis]|=1u<<a;break;}
            }
        }
        if(!shifts[0]&&!shifts[1])return false;
        ++eligible;
        auto find=[&](const vector<uint16_t>& choices,bool second_first){
            for(const int i:choices){
                const auto& t=plans.rect[i].op;
                const int d=t.d=='V',delta=(d?t.h:t.w)/2;
                if(!(shifts[d]&(1u<<delta)))continue;
                ++pivot_trials;
                auto residual=[&](int u){
                    return second_first?p[point(t,u)]:point(t,p[u]);
                };
                if(residual(residual(pivot))!=pivot){
                   ++pivot_reject;continue;
                }
                Hash query=root;
                Fusion::pairs(t,[&](int u,int v){
                    if(second_first)query^=term(u,p[u])^term(v,p[v])^term(u,p[v])^term(v,p[u]);
                    else{
                        const int a=inv[u],b=inv[v];
                        query^=term(a,u)^term(b,v)^term(a,v)^term(b,u);
                    }
                });
                auto [a,b]=catalogue.equal_range(query);
                for(;a!=b;++a){
                    Op partner=plans.rect[a->second].op;
                    x=second_first?partner:t;y=second_first?t:partner;
                    Small witness;iota(witness.begin(),witness.end(),0);
                    apply(witness,x);apply(witness,y);++checks;
                    if(witness==p)return true;
                }
            }
            return false;
        };
        if(find(by_cell[pivot],true))return true; // second Y moves pivot
        const int t=edge(pivot,p[pivot]); // if Y fixes pivot, first X takes pivot here
        return t>=0&&find(by_transition[t],false);
    }
    void compact_indexed(vector<Op>& ops,Clock::time_point deadline){
        for(int i=0;i+2<int(ops.size());++i){
            if((i&7)==0&&Clock::now()>=deadline)return;
            ++tested;
            Small p;iota(p.begin(),p.end(),0);
            int r0=N,c0=N,r1=0,c1=0;
            for(int j=i;j<i+3;++j){
                const auto& o=ops[j];apply(p,o);
                r0=min(r0,o.r);c0=min(c0,o.c);r1=max(r1,o.r+o.h);c1=max(c1,o.c+o.w);
            }
            Op x{},y{};
            if(!exact(p,x,y))continue;
            auto wide=[&](const Op& z){return z.r<r0||z.c<c0||z.r+z.h>r1||z.c+z.w>c1;};
            outside+=wide(x)||wide(y);
            ops[i]=x;ops[i+1]=y;ops.erase(ops.begin()+i+2);++replacements;
            i=max(-1,i-3);
        }
    }
};

struct Metrics{int warm=0,sweeps=0,finishes=0,escapes=0,chosen_prefix=0,good_before_route=0;};
void emit(const vector<Op>& p){
    for(auto [d,r,c,h,w]:p)cout<<d<<' '<<r<<' '<<c<<' '<<h<<' '<<w<<'\n';
}
}
int main(int argc,char** argv){
    assert(argc==2);ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();ifstream in(argv[1]);Op o;vector<Op> ops;
    while(in>>o.d>>o.r>>o.c>>o.h>>o.w)ops.push_back(o);
    assert(!ops.empty());auto initial=ops.size();
    const auto stop=Clock::time_point::max();
    Plans sr(p);
    if constexpr(AHC068_COMPRESS_BASE>0){
       Fusion f(sr); f.compact_both(ops,24,stop);
    }
    int once=ops.size();
    if constexpr(AHC068_COMPRESS_BASE!=1){
       ExactTriple68 tr(sr);tr.compact_indexed(ops,stop);
       cerr<<" checked3="<<tr.tested<<" eligible3="<<tr.eligible<<" saved3="<<tr.replacements
           <<" probes3="<<tr.pivot_trials<<" rejected3="<<tr.pivot_reject<<" confirms3="<<tr.checks
           <<" outside3="<<tr.outside<<" indexed="<<tr.seen_rects;
    }
    emit(ops);cerr<<" turns="<<ops.size()<<" initial="<<initial<<" intermediate="<<once<<'\n';
}
