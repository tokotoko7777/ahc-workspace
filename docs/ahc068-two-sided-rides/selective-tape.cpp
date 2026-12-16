#define AHC068_SUFFIX_STYLE 1
#define AHC068_SUFFIX_REUSE 1
#define AHC068_SUFFIX_AUDIT 0
#define AHC068_SELECTIVE_MARGIN 2
#define AHC068_SELECTIVE_EASY 1
#define AHC068_MEET 1
#define AHC068_SIDE 2
#define AHC068_MASK_FRONTIER 1
#define AHC068_SHIFT_CACHE 1
#define AHC068_TIMING_DIAG 1
#define AHC068_LOOK 3
#define AHC068_ADM_GATE 1
#define AHC068_RIDER 3
#define AHC068_PEEL 0
#define AHC068_PROFILE 0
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
#ifndef AHC068_LOOK
#define AHC068_LOOK 0
#endif
#ifndef AHC068_PEEL
#define AHC068_PEEL 0
#endif
#ifndef AHC068_PROFILE
#define AHC068_PROFILE 0
#endif
#ifndef AHC068_TEST_ROUTES
#define AHC068_TEST_ROUTES 0
#endif
#ifndef AHC068_FAST_METRIC
#define AHC068_FAST_METRIC 0
#endif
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
// At each common freeze frontier, the two chronological half-tapes and
// the active orientation. The real output stores left + reverse(right).
struct SideCuts{
    vector<int> left,right;
    vector<uint8_t> orientation;
};
struct Problem{
  Board initial;
  array<string,N> east;
  array<string,N-1> south;
  array<vector<int>,V> adj;
  array<array<uint32_t,N-1>,2> orth_walls{};
  mutable long long pair_count=0;
  vector<int> order;
  array<int,V> tree_parent{};
  bool adaptive=false,novel=false;
  int home=210;uint32_t ordering_seed=0;
  mutable long long moves=0,layers=0,by_other=0,look_started=0,look_branches=0,look_changed=0,
     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0,
        two_switches=0,two_right=0,two_shorter=0,two_trials=0,two_ties=0,
        meet_count=0,meet_saved_lb=0,meet_visited=0;
  template<class F> static void visit_pairs(const Op& o,F cb){
    int h=o.h,w=o.w,shift;
    if(o.d=='V')h/=2,shift=N*h;else w/=2,shift=w;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
      int p=(o.r+y)*N+o.c+x;
      cb(p,p+shift);
    }
  }
  template<class F> static void places(const Op& o,F cb){
    visit_pairs(o,[&](int a,int b){cb(a);cb(b);});
  }
  struct LeafIndex {
    int ord[V],low[V],size=0;
    bool articulation[V]{};
    const Problem& p;const array<bool,V>& on;
    LeafIndex(const Problem& g,const array<bool,V>& active):p(g),on(active){
       fill_n(ord,V,-1);
       for(int i=0;i<V;++i)if(on[i]){visit(i,-1);break;}
    }
    void visit(int u,int host){
      int children=0;ord[u]=low[u]=size++;
      for(int v:p.adj[u])if(on[v]&&v!=host){
        if(ord[v]>=0)low[u]=min(low[u],ord[v]);
        else{
          ++children;visit(v,u);low[u]=min(low[u],low[v]);
          if(host>=0&&low[v]>=ord[u])articulation[u]=true;
        }
      }
      if(host<0&&children>1)articulation[u]=true;
    }
  };
  int dynamic_target(const Board& at,const Board& pos,const array<bool,V>& active)const{
    LeafIndex test(*this,active);
    int who=-1,high=INT_MIN;
    for(int q:order)if(active[q]&&!test.articulation[q]){
       const int y=q/N,x=q%N;
       int legs[4]{};
       for(int z=q+1;x+legs[0]+1<N&&active[z]&&east[y][z%N-1]=='0';++z)++legs[0];
       for(int z=q-1;x-legs[1]>0&&active[z]&&east[y][z%N]=='0';--z)++legs[1];
       for(int z=q+N;y+legs[2]+1<N&&active[z]&&south[z/N-1][x]=='0';z+=N)++legs[2];
       for(int z=q-N;y-legs[3]>0&&active[z]&&south[z/N][x]=='0';z-=N)++legs[3];
       int ruin=min(legs[0],legs[1])+min(legs[2],legs[3]);
       int deg=0,near=0;for(int v:adj[q])if(active[v]){++deg;near+=pos[v]==v;}
       int trip=gd[q][pos[q]],cargo=gd[q][at[q]];
       int key=5*gd[home][q]-8*ruin-2*deg+3*near-2*trip+min(16,cargo)+((q*0x9e3779b9u^ordering_seed)&7);
       if(pos[q]==q)key+=48-5*ruin;
       if constexpr(AHC068_PEEL==2){
           // Stay near the known connected perimeter; don't remove a correct
           // interior card just because it already happens to match.
           if(pos[q]==q&&ruin==0)key+=55;
           key-=5*ruin;
       }
       if(key>high){high=key;who=q;}
    }
    assert(who>=0);
    return who;
  }
  int arrival_bonus=0;
  void make_order(int root,uint32_t seed,bool adapt){
      adaptive=adapt;home=root;ordering_seed=seed;order.clear();tree_parent.fill(-2);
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
    for(int j=0;j<N-1;++j)for(int i=0;i<N;++i){
      if(east[i][j]=='1')orth_walls[1][j]|=1u<<i;
      if(south[j][i]=='1')orth_walls[0][j]|=1u<<i;
    }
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
  vector<Op> solve(bool strip,Clock::time_point deadline,int wide=0,int cut_from=0,
      const vector<Op>* old_route=nullptr,const SideCuts* old_cut=nullptr,SideCuts* record=nullptr)const{
    Board at=initial,pos{};
    for(int p=0;p<V;++p)pos[at[p]]=p;
    array<bool,V> active;active.fill(true);
    vector<Op> out,right;
    bool backward=false;
    if(record){
       record->left.assign(V+1,0);record->right.assign(V+1,0);record->orientation.assign(V+1,0);
    }
    if(cut_from){
       assert(old_route&&old_cut&&record&&!adaptive);
       const int l=old_cut->left[cut_from],r=old_cut->right[cut_from];
       out.assign(old_route->begin(),old_route->begin()+l);
       right.assign(old_route->rbegin(),old_route->rbegin()+r);
       // Apply ordinary position-side moves first; the position and label
       // compositions commute, so their original interleaving is irrelevant.
       for(const auto& o:out)visit_pairs(o,[&](int a,int b){swap(at[a],at[b]);});
       for(int i=0;i<V;++i)pos[at[i]]=i;
       for(const auto& o:right)visit_pairs(o,[&](int a,int b){
          swap(at[pos[a]],at[pos[b]]);swap(pos[a],pos[b]);
       });
       for(int i=0;i<cut_from;++i){
          const int u=order[i];assert(at[u]==u);active[u]=false;
          record->left[i]=old_cut->left[i];
          record->right[i]=old_cut->right[i];
          record->orientation[i]=old_cut->orientation[i];
       }
       backward=old_cut->orientation[cut_from];
       if(backward)swap(at,pos);
    }
    auto save_boundary=[&](int i){
        if(record){
           record->left[i]=out.size();record->right[i]=right.size();record->orientation[i]=backward;
        }
    };
    const bool both=novel&&wide>=3&&(AHC068_SIDE==3?(ordering_seed%3!=1):true);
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
    array<uint32_t,N> live_row,live_col;
    live_row.fill((1u<<N)-1);live_col.fill((1u<<N)-1);
    for(int i=0;i<cut_from;++i){
       int p=order[i];live_row[p/N]&=~(1u<<(p%N));live_col[p%N]&=~(1u<<(p/N));
    }
    auto freeze=[&](int p){
       assert(active[p]);active[p]=false;
       const int y=p/N,x=p%N;
       live_row[y]&=~(1u<<x);live_col[x]&=~(1u<<y);
       if(!strip)return;
       // Before deletion these slots were exactly the two wall-free active
       // intervals through p. No interval in another lane can change.
       for(int c=lo[p][0];c<x;++c)hi[y*N+c][0]=x;
       for(int c=x+1;c<hi[p][0];++c)lo[y*N+c][0]=x+1;
       for(int r=lo[p][1];r<y;++r)hi[r*N+x][1]=y;
       for(int r=y+1;r<hi[p][1];++r)lo[r*N+x][1]=y+1;
    };

    array<int,V> children{};
    if(adaptive)for(int p:tree_parent)if(p>=0)++children[p];
    for(int ii=cut_from;ii<V;++ii){
      save_boundary(ii);
      int target=order[ii];
      if(AHC068_PEEL&&novel&&wide>=3){target=dynamic_target(at,pos,active);++peel_wrap;}
      else if(adaptive){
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
      if(pos[target]==target){freeze(target);continue;}
      if(strip&&Clock::now()>=deadline)return {};
      int source=pos[target],dual_source=at[target];
      array<int,V> parent,queue,layer;
      layer[target]=0;
      parent.fill(-1);parent[target]=target;queue[0]=target;
      int count=1,middle=-1,match_cost=INT_MAX,match_balance=INT_MAX;
      auto match=[&](int u){
          if(!both)return;
          int v=at[u];
          if(parent[u]<0||parent[v]<0)return;
          const int val=layer[u]+layer[v];
          // Favor a one-sided delivery when its operation count ties. The
          // alternate style splits load amongst nearby routes.
          const int balance=AHC068_MEET==2?max(layer[u],layer[v]):min(layer[u],layer[v]);
          if(val<match_cost||(val==match_cost&&balance<match_balance)){
              match_cost=val;match_balance=balance;middle=u;
          }
      };
      auto unseen_rows=live_row,unseen_cols=live_col;
      if constexpr(AHC068_MASK_FRONTIER){
        unseen_rows[target/N]&=~(1u<<(target%N));
        unseen_cols[target%N]&=~(1u<<(target/N));
      }
      auto one_side=[&]{
          return min(parent[source]<0?V:layer[source],parent[dual_source]<0?V:layer[dual_source]);
      };
      for(int head=0;head<count&&(both?( (!AHC068_SELECTIVE_EASY||one_side()>2)&&
             (match_cost==INT_MAX||layer[queue[head]]<match_cost+AHC068_SELECTIVE_MARGIN-1) ):parent[source]<0);++head){
        ++layers;
        const int p=queue[head];
        auto add=[&](int u){
           if(parent[u]>=0||!active[u])return;
           parent[u]=p;layer[u]=layer[p]+1;queue[count++]=u;
           match(u);match(pos[u]);
           if constexpr(AHC068_MASK_FRONTIER){
             unseen_rows[u/N]&=~(1u<<(u%N));
             unseen_cols[u%N]&=~(1u<<(u/N));
           }
        };
        for(int u:adj[p])add(u);
        if(strip)for(int d=0;d<2;++d){
          const int coord=d?p/N:p%N,step=d?N:1,radius=(hi[p][d]-lo[p][d])/2;
          const int begin=max(lo[p][d],coord-radius),end=min(hi[p][d],coord+radius+1);
          if constexpr(AHC068_MASK_FRONTIER){
            unsigned bits=(d?unseen_cols[p%N]:unseen_rows[p/N])&((1u<<end)-(1u<<begin));
            while(bits){const int z=__builtin_ctz(bits);bits&=bits-1;add(p+(z-coord)*step);}
          }else{
            for(int z=begin;z<end;++z)if(z!=coord)add(p+(z-coord)*step);
          }
        }
      }
      if(both){
          const int known_one=one_side();
          if((AHC068_SELECTIVE_EASY&&known_one<=2)||known_one<match_cost+AHC068_SELECTIVE_MARGIN){
              middle=parent[source]>=0&&layer[source]<=known_one?source:target;
              match_cost=known_one;
          }
          assert(middle>=0&&match_cost>=1);
          ++two_trials;meet_visited+=count;
          meet_saved_lb+=max(0,min(known_one,match_cost+AHC068_SELECTIVE_MARGIN)-match_cost);
      }else{
          assert(parent[source]>=0);
          middle=source;
      }
      int traveler=at[middle];
      const int other=traveler;
      const bool split=other!=target&&middle!=target;
      meet_count+=split;
      auto flip_side=[&]{
          swap(at,pos);backward=!backward;++two_switches;
      };
      int move_number=0,previous_cards[V]{},stamp=0;
      struct MoveEval {int q=-1,merit=INT_MIN;Op op{};};
      auto frontier=[&](int p0,bool top,const int8_t* first_help=nullptr){
        std::array<MoveEval,3> best{};
        auto record=[&](int q,int value,const Op& op){
          if(!top){if(value>best[0].merit)best[0]={q,value,op};return;}
          for(int i=0;i<3;++i){
             if(best[i].q!=q)continue;
             if(value>best[i].merit)best[i]={q,value,op};
             if(i>0&&best[i].merit>best[i-1].merit){swap(best[i],best[i-1]);--i;}
             if(i>0&&best[i].merit>best[i-1].merit)swap(best[i],best[i-1]);
             return;
          }
          for(int j=0;j<3;++j)if(value>best[j].merit){
             for(int k=2;k>j;--k)best[k]=best[k-1];
             best[j]={q,value,op};return;
          }
        };
        const auto delta=[&](int a,int b){
          if constexpr(AHC068_TIMING_DIAG)++pair_count;
          int u=at[a],v=at[b],z;
          if(wide)z=int(gd[a][u])+gd[b][v]-gd[a][v]-gd[b][u];
          else z=int(md[a][u])+md[b][v]-md[a][v]-md[b][u];
          if(first_help){
              const int x=int(gd[a][u])-gd[b][u],y=int(gd[b][v])-gd[a][v];
              auto credit=[&](int card,int gain,int to){
                  if(card==traveler)return 0;
                  const int had=first_help[card];
                  if(had>0&&gain>0)return AHC068_RIDER>=2?3+min(5,min(had,gain)):3;
                  if(had>0&&gain<=-had&&AHC068_RIDER>=3)return -2;
                  if(to==card&&AHC068_RIDER==2)return 2;
                  return 0;
              };
              z+=credit(u,x,b)+credit(v,y,a);
          }
          return z+arrival_bonus*((a==v)+(b==u)-(a==u)-(b==v));
        };
        auto examine=[&](int q){
          ++by_other;
          const int d=(p0/N!=q/N),step=d?N:1;
          const int x=d?p0/N:p0%N,y=d?q/N:q%N,diff=abs(x-y);
          const auto limits=half_swap_interval_starts(strip?lo[p0][d]:min(x,y),
              strip?hi[p0][d]:max(x,y)+1,x,y);
          if(!limits)return;
          const int orth=(d?p0%N:p0/N);
          std::array<uint32_t,7> known{};
          int value[7][N],previous_start[7]{-50,-50,-50,-50,-50,-50,-50},previous_sum[7]{};
          auto line=[&](int j,int l){
            const int base=d?j:j*N;
            auto direct=[&]{
              int result=0;
              for(int i=l;i<l+diff;++i){const int a=base+i*step;result+=delta(a,a+diff*step);}
              return result;
            };
            if(!AHC068_SHIFT_CACHE||diff==1||limits->first==limits->second)return direct();
            const int index=j-orth+3;assert(index>=0&&index<7);
            auto at_shift=[&](int i){
              if(!(known[index]&(1u<<i))){
                const int a=base+i*step;
                known[index]|=1u<<i;
                value[index][i]=delta(a,a+diff*step);
              }
              return value[index][i];
            };
            int sum=0,prev=previous_start[index];
            if(AHC068_SHIFT_CACHE==1&&l>=prev&&l-prev<diff/2+1){
              sum=previous_sum[index];
              for(int i=prev;i<l;++i)sum+=at_shift(i+diff)-at_shift(i);
            }else for(int i=l;i<l+diff;++i)sum+=at_shift(i);
            previous_start[index]=l;previous_sum[index]=sum;
            return sum;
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
                if((orth_walls[d][j-(sign>0)]>>l)&((1u<<(2*diff))-1u))break;
                total+=line(j,l);++work;
                if(total>plus[side]){plus[side]=total;chosen[side]=span;}
              }
            }
            const int value=primary+plus[0]+plus[1];
            const int cross0=orth-(wide>=2?chosen[0]:0);
            const int span=1+(wide>=2?chosen[0]+chosen[1]:0);
            record(q,value,{d?'V':'H',d?l:cross0,d?cross0:l,d?2*diff:span,d?span:2*diff});
          }
        };
        examine(parent[p0]);
        if(wide>=3)for(int d=0;d<2;++d){
          const int coord=d?p0/N:p0%N,step=d?N:1,radius=(hi[p0][d]-lo[p0][d])/2;
          for(int z=max(lo[p0][d],coord-radius);z<min(hi[p0][d],coord+radius+1);++z){
            if(z==coord)continue;
            int q=p0+(z-coord)*step;
            if(q!=parent[p0]&&parent[q]>=0&&layer[q]+1==layer[p0])examine(q);
          }
        }
        return best;
      };
      const auto leg=[&](int begin){
        move_number=0;
      for(int p0=begin;p0!=target;){
        const bool check=AHC068_LOOK&&novel&&wide>=3&&layer[p0]>=2&&
             (AHC068_LOOK==3||(AHC068_LOOK==1?(move_number==0):(layer[p0]&1)==0));
        auto first=frontier(p0,check);
        int selected=0;
        // Geometry only restricts when to buy an extra expansion.
        int close=AHC068_ADM_GATE==2?7:AHC068_ADM_GATE==1?12:22;
        bool turns=first[1].q>=0&&((first[0].q/N==p0/N)!=(first[1].q/N==p0/N));
        bool wide_enough=first[0].op.h*first[0].op.w>=8||first[1].op.h*first[1].op.w>=8;
        if(check&&first[1].q>=0&&first[0].merit-first[1].merit<=close&&
            (AHC068_ADM_GATE!=2||turns||wide_enough)){
          ++look_started;
          int value=INT_MIN;
          for(int i=0;i<(AHC068_LOOK==1?2:3)&&first[i].q>=0;++i){
            if(first[0].merit-first[i].merit>20&&i>0)continue;
            auto step=first[i];
            array<int8_t,V> mark{};
            visit_pairs(step.op,[&](int a,int b){
               if constexpr(AHC068_RIDER){
                   int u=at[a],v=at[b];
                   mark[u]=clamp(int(gd[a][u])-gd[b][u],-100,100);
                   mark[v]=clamp(int(gd[b][v])-gd[a][v],-100,100);
               }
               swap(at[a],at[b]);
            });
            const auto follow=frontier(step.q,false,AHC068_RIDER?mark.data():nullptr)[0];
            assert(follow.q>=0);
            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;
            if(AHC068_PROFILE>0){
              // The second operation sees the corrected first board. Give
              // credit to truly arriving nearby passengers, not simply area.
              int arrivals=0,co_riders=0;
              if(AHC068_PROFILE>=2){
                  visit_pairs(follow.op,[&](int a,int b){
                     arrivals+=(at[a]==b)+(at[b]==a);
                     co_riders+=(abs(a/N-b/N)+abs(a%N-b%N)>1)*((at[a]==b)+(at[b]==a));
                  });
              }
              score=step.merit+follow.merit+arrivals*3+co_riders;
            }
            visit_pairs(step.op,[&](int a,int b){swap(at[a],at[b]);});
            ++look_branches;look_cost+=follow.merit;
            if(score>value){value=score;selected=i;}
          }
          look_changed+=selected!=0;
        }
        const auto [q_final,merit,op]=first[selected];
        assert(q_final>=0);
        if(backward){right.push_back(op);++two_right;}else out.push_back(op);
        ++moves;
        assert(!wide||layer[q_final]+1==layer[p0]);
        widened+=(op.d=='V'?op.w:op.h)>1;
        ++stamp;
        visit_pairs(op,[&](int a,int b){
          assert(active[a]&&active[b]);
          if constexpr(AHC068_TIMING_DIAG)for(auto [cell,from]:array<pair<int,int>,2>{{{a,b},{b,a}}}){
            int v=at[from];
            if(v!=traveler){
              onside+=gd[cell][v]<gd[from][v];
              same_rider+=previous_cards[v]==stamp-1&&stamp>1;
            }
          }
          if constexpr(AHC068_TIMING_DIAG){previous_cards[at[a]]=stamp;previous_cards[at[b]]=stamp;}
          swap(at[a],at[b]);pos[at[a]]=a;pos[at[b]]=b;
        });
        assert(pos[traveler]==q_final);p0=q_final;
        ++move_number;
      }
      };
      if(both&&((AHC068_MEET==3&&split&&layer[other]>layer[middle])||middle==target)){
          // Same matching edge in the inverse residual, other endpoint first.
          flip_side();
          traveler=middle;
          leg(other);
          if(middle!=target){
             flip_side();
             traveler=target;
             const int begin=pos[target];
             assert(begin==middle);
             leg(begin);
          }
      }else{
          leg(middle);
          if(other!=target){
             flip_side();
             traveler=target;
             const int begin=pos[target];
             assert(begin==other);
             leg(begin);
          }
      }
      assert(at[target]==target);
      freeze(target);
    }
    for(int i=0;i<V;++i)assert(at[i]==i&&pos[i]==i);
    save_boundary(V);
    out.insert(out.end(),right.rbegin(),right.rend());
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
struct Metrics{int warm=0,sweeps=0,finishes=0,escapes=0,chosen_prefix=0,good_before_route=0;};
void emit(const vector<Op>& p){
    for(auto [d,r,c,h,w]:p)cout<<d<<' '<<r<<' '<<c<<' '<<h<<' '<<w<<'\n';
}
}
struct ScheduleTape {
    vector<int> order;
    SideCuts cut;
    array<int,V> parent{};
    vector<Op> route;
    int root=-1;
};
namespace suffix68 {
struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0;};
bool rearrange(ScheduleTape& o,Random& rng,const Problem& p,int steps){
    array<int,V> rank{};for(int i=0;i<V;++i)rank[o.order[i]]=i;
    bool any=false;
    for(int j=0;j<steps;++j){
       bool moved=false;
       for(int rep=0;rep<24&&!moved;++rep){
          const int a=rng.next()%(V-1);
          const int span=1+int(rng.next()%((steps>1)?20:9));
          const int b0=a+((rng.next()&1)?span:-span),b=(b0<0?0:b0>=V?V-1:b0);
          if(a==b)continue;
          const int u=o.order[a],v=o.order[b];
          if(AHC068_SUFFIX_STYLE==1&&p.gd[o.root][u]!=p.gd[o.root][v])continue;
          rank[u]=b;rank[v]=a;
          bool valid=true;
          for(int x:{u,v}){
             const int par=o.parent[x];
             if(par>=0&&rank[x]>=rank[par])valid=false;
             for(int z:p.adj[x])if(o.parent[z]==x&&rank[z]>=rank[x])valid=false;
          }
          if(valid){swap(o.order[a],o.order[b]);any=true;moved=true;}
          else {rank[u]=a;rank[v]=b;}
       }
    }
    return any;
}
void search(Problem& p,const Board& initial,Clock::time_point stop,Random& rng,
            vector<Op>& best,Metrics& measures,SearchStats& stats) {
    vector<ScheduleTape> pool;
    int noImprove=0;
    p.novel=true;p.initial=initial;
    const int diversify=AHC068_SUFFIX_STYLE==1?5:7;
    for(int i=0;AHC068_TEST_ROUTES?i<AHC068_TEST_ROUTES:Clock::now()<stop;++i){
        ScheduleTape t;
        bool fresh=pool.empty()||i%diversify==0;
        int pick=-1,cut=0;
        if(!fresh){
            if(pool.size()==1||i%4!=0)pick=0;else pick=rng.next()%pool.size();
            t.order=pool[pick].order;t.parent=pool[pick].parent;t.root=pool[pick].root;
            // Simpler fixed-layer moves versus mixing order across any
            // dependency-safe portion of the spanning tree.
            const int changes=AHC068_SUFFIX_STYLE==1?1:(noImprove>35?3:1+int(rng.next()%2));
            if(!rearrange(t,rng,p,changes))fresh=true;
            if(!fresh){
                const auto& prior=pool[pick];
                while(cut<V&&t.order[cut]==prior.order[cut])++cut;
                if(cut==V)continue;
                ++stats.attempt;stats.changed+=V-cut;
                p.order=t.order;p.tree_parent=t.parent;p.home=t.root;p.adaptive=false;
            }
        }
        if(fresh){
            const int root=i==0?210:rng.next()%V;
            const auto key=rng.next();
            p.make_order(root,i==0?12:key,false);
            t.order=p.order;t.parent=p.tree_parent;t.root=root;
            ++stats.full;
        }
        int from=0;
        const ScheduleTape* seed=nullptr;
        if(!fresh&&AHC068_SUFFIX_REUSE&&cut){
            const auto& base=pool[pick];
            seed=&base;from=cut;
            stats.reused+=cut;stats.loaded_ops+=base.cut.left[cut]+base.cut.right[cut];
        }
        ++measures.finishes;
        if(from>0)p.order=t.order;
        t.route=p.solve(true,stop,3,from,seed?&seed->route:nullptr,seed?&seed->cut:nullptr,&t.cut);
        if(t.route.empty())continue;
        static constexpr bool AUDIT=AHC068_SUFFIX_AUDIT;
        if constexpr(AUDIT)if(from){
            SideCuts pure_cut;
            auto pure=p.solve(true,Clock::time_point::max(),3,0,nullptr,nullptr,&pure_cut);
            assert(pure_cut.left==t.cut.left&&pure_cut.right==t.cut.right&&pure_cut.orientation==t.cut.orientation&&pure.size()==t.route.size());
            for(size_t j=0;j<pure.size();++j){
               auto x=pure[j],y=t.route[j];assert(x.d==y.d&&x.r==y.r&&x.c==y.c&&x.h==y.h&&x.w==y.w);
            }
            ++stats.retied;
        }
        ++stats.generations;++noImprove;
        if(t.route.size()<best.size()){best=t.route;noImprove=0;}
        // Preserve a genuinely different peel order while continuing the best.
        if(!fresh&&pick>=0){
            if(t.route.size()<pool[pick].route.size()||
                (t.route.size()==pool[pick].route.size()&&(rng.next()%7)==0)){
               pool[pick]=move(t);++stats.kept;
            }
        }else{
            int same=-1;for(int j=0;j<int(pool.size());++j)if(pool[j].root==t.root)same=j;
            if(same>=0){
                if(t.route.size()<pool[same].route.size())pool[same]=move(t);
            }else if(pool.size()<3||t.route.size()<pool.back().route.size()){
               if(pool.size()==3)pool.pop_back();
               pool.push_back(move(t));
            }
        }
        stable_sort(pool.begin(),pool.end(),[](const auto& a,const auto& b){return a.route.size()<b.route.size();});
    }
}
}

int main(){
  auto begun=Clock::now();
  auto hard=begun+chrono::milliseconds(AHC068_MS);
  if constexpr(AHC068_TEST_ROUTES)hard=Clock::time_point::max();
  auto stop=hard-chrono::milliseconds(AHC068_FUSION?30:0);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  const Board initial=p.initial;
  const auto oldstop=Clock::time_point::max();
  auto best=p.solve(false,oldstop);
  auto accept=[&](vector<Op>& q){if(!q.empty()&&q.size()<best.size())best=move(q);};
  auto q=p.solve(true,oldstop);accept(q);
  p.graph_metric();
  q=p.solve(true,oldstop,2);accept(q);
  Metrics m;m.warm=best.size();
  if constexpr(AHC068_FIXED==1){
      emit(best);cerr<<"turns="<<best.size()<<" warm="<<m.warm<<"\n";return 0;
  }
  Random r;
  auto route=[&](const Board& b,const vector<int>& prefix,const Plans* sr,bool adapt,int round){
    if(Clock::now()>=stop)return;
    ++m.finishes;
    p.initial=b;
    p.novel=AHC068_PEEL?round%2==1:AHC068_LOOK!=0;
    if(round==0&&!adapt)p.make_order(210,12,false);
    else p.make_order(round==0?210:r.next()%V,r.next(),adapt);
    vector<Op> q;
    int good=0;for(int i=0;i<V;++i)good+=(b[i]==i);
    if constexpr(AHC068_ARM==11||AHC068_ARM==12){
       if(AHC068_ARM==11)p.arrival_bonus=0;
       else p.arrival_bonus=(round%3==0?4:round%3==1?12:24);
    }
    if(good<V)q=p.solve(true,stop,AHC068_ARM>=11?3:2);
    if(q.empty()&&good<V)return;
    if(prefix.size()+q.size()<best.size()){
      vector<Op> ans;ans.reserve(prefix.size()+q.size());
      if(sr)for(int i:prefix)ans.push_back(sr->rect[i].op);
      ans.insert(ans.end(),q.begin(),q.end());
      best=move(ans);m.chosen_prefix=prefix.size();m.good_before_route=good;
    }
  };
  suffix68::SearchStats reuse_stats;
  suffix68::search(p,initial,stop,r,best,m,reuse_stats);
  int nf=0,nc=0;
  if constexpr(AHC068_FUSION){
     Plans sr(p);Fusion f(sr);
     if constexpr(AHC068_FUSION==1)f.compact(best,8,hard);
     else f.compact_both(best,24,hard);
     nf=f.fused;nc=f.canceled;
  }
  emit(best);
  cerr<<"turns="<<best.size()<<" warm="<<m.warm<<" sweeps="<<m.sweeps<<" finishes="<<m.finishes
      <<" moves="<<p.moves<<" layers="<<p.layers<<" landings="<<p.by_other<<" look="<<p.look_started
      <<" branches="<<p.look_branches<<" changed="<<p.look_changed<<" ride="<<p.onside<<" repeat_ride="<<p.same_rider
      <<" pair_delta="<<p.pair_count<<" restarts="<<reuse_stats.full<<" suffix_attempt="<<reuse_stats.attempt
      <<" suffix_reused="<<reuse_stats.reused<<" suffix_ops="<<reuse_stats.loaded_ops
      <<" suffix_kept="<<reuse_stats.kept<<" suffix_audited="<<reuse_stats.retied<<" two_sides="<<p.two_trials<<" side_flips="<<p.two_switches
      <<" side_short="<<p.two_shorter<<" side_ties="<<p.two_ties<<" side_right="<<p.two_right
      <<" meet="<<p.meet_count<<" meet_saved_lb="<<p.meet_saved_lb<<" meet_nodes="<<p.meet_visited<<" stripes="<<p.work<<" wide="<<p.widened<<" peels="<<p.peel_wrap
      <<" escapes="<<m.escapes<<" prefix="<<m.chosen_prefix<<" exact_before="<<m.good_before_route<<" fused="<<nf<<" canceled="<<nc<<"\n";
  return 0;
}

