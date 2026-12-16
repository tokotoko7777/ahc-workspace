from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('output',type=Path)
p.add_argument('--look',type=int,default=0)
p.add_argument('--peel',type=int,default=0)
p.add_argument('--profile',type=int,default=0)
p.add_argument('--definitions',default='')
a=p.parse_args()
h=Path(__file__).resolve().parent
s=(h/'frozen.cpp').read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('using namespace std;','''using namespace std;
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
#endif''')
put('''  bool adaptive=false;''','''  bool adaptive=false,novel=false;
  int home=210;uint32_t ordering_seed=0;
  mutable long long moves=0,layers=0,by_other=0,look_started=0,look_branches=0,look_changed=0,
     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0;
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
  }''')
put('''      adaptive=adapt;order.clear();tree_parent.fill(-2);''','''      adaptive=adapt;home=root;ordering_seed=seed;order.clear();tree_parent.fill(-2);''')
put('''      int target=order[ii];
      if(adaptive){''','''      int target=order[ii];
      if(AHC068_PEEL&&novel&&wide>=3){target=dynamic_target(at,pos,active);++peel_wrap;}
      else if(adaptive){''')
put('''      for(int head=0;head<count&&parent[source]<0;++head){''','''      for(int head=0;head<count&&parent[source]<0;++head){
        ++layers;''')
start=s.index('      for(int p=source;p!=target;){')
end=s.index('      assert(at[target]==target);',start)
s=s[:start]+'''      int move_number=0,previous_cards[V]{},stamp=0;
      struct MoveEval {int q=-1,merit=INT_MIN;Op op{};};
      auto frontier=[&](int p0,bool top){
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
          int u=at[a],v=at[b],z;
          if(wide)z=int(gd[a][u])+gd[b][v]-gd[a][v]-gd[b][u];
          else z=int(md[a][u])+md[b][v]-md[a][v]-md[b][u];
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
      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK&&novel&&wide>=3&&layer[p0]>=2&&
             (AHC068_LOOK==3||(AHC068_LOOK==1?(move_number==0):(layer[p0]&1)==0));
        auto first=frontier(p0,check);
        int selected=0;
        if(check&&first[1].q>=0&&(AHC068_PROFILE>0||first[0].merit-first[1].merit<=12)){
          ++look_started;
          int value=INT_MIN;
          for(int i=0;i<(AHC068_LOOK==1?2:3)&&first[i].q>=0;++i){
            if(first[0].merit-first[i].merit>20&&i>0)continue;
            auto step=first[i];
            visit_pairs(step.op,[&](int a,int b){swap(at[a],at[b]);});
            const auto follow=frontier(step.q,false)[0];
            assert(follow.q>=0);
            int score=2*step.merit+follow.merit;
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
        assert(q_final>=0);out.push_back(op);++moves;
        assert(!wide||layer[q_final]+1==layer[p0]);
        widened+=(op.d=='V'?op.w:op.h)>1;
        ++stamp;
        visit_pairs(op,[&](int a,int b){
          assert(active[a]&&active[b]);
          for(auto [cell,from]:array<pair<int,int>,2>{{{a,b},{b,a}}}){
            int v=at[from];
            if(v!=target){
              onside+=gd[cell][v]<gd[from][v];
              same_rider+=previous_cards[v]==stamp-1&&stamp>1;
            }
          }
          previous_cards[at[a]]=stamp;previous_cards[at[b]]=stamp;
          swap(at[a],at[b]);pos[at[a]]=a;pos[at[b]]=b;
        });
        assert(pos[target]==q_final);p0=q_final;
        ++move_number;
      }
'''+s[end:]
put('''  auto route=[&](const Board& b,const vector<int>& prefix,const Plans* sr,bool adapt,int round){''','''  auto route=[&](const Board& b,const vector<int>& prefix,const Plans* sr,bool adapt,int round){''')
put('''    p.initial=b;
    if(round==0''','''    p.initial=b;
    p.novel=AHC068_PEEL?round%2==1:AHC068_LOOK!=0;
    if(round==0''')
put('''      }else for(int i=0;Clock::now()<stop;++i)route(initial,{},nullptr,AHC068_ARM==0&&i%2==1,i+1);''',
'''      }else for(int i=0;AHC068_TEST_ROUTES?i<AHC068_TEST_ROUTES:Clock::now()<stop;++i)route(initial,{},nullptr,AHC068_ARM==0&&i%2==1,i+1);''')
put('''  auto stop=hard-chrono::milliseconds(AHC068_FUSION?30:0);''','''  if constexpr(AHC068_TEST_ROUTES)hard=Clock::time_point::max();
  auto stop=hard-chrono::milliseconds(AHC068_FUSION?30:0);''')
put('''<<" escapes="<<m.escapes''','''<<" moves="<<p.moves<<" layers="<<p.layers<<" landings="<<p.by_other<<" look="<<p.look_started
      <<" branches="<<p.look_branches<<" changed="<<p.look_changed<<" ride="<<p.onside<<" repeat_ride="<<p.same_rider
      <<" stripes="<<p.work<<" wide="<<p.widened<<" peels="<<p.peel_wrap
      <<" escapes="<<m.escapes''')
defs=[f'AHC068_LOOK={a.look}',f'AHC068_PEEL={a.peel}',f'AHC068_PROFILE={a.profile}']+a.definitions.split(',')
a.output.write_text(''.join(f'#define {d.replace("="," ",1)}\n' for d in defs if d)+s)
