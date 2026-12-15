#ifndef AHC054_VARIANT
#define AHC054_VARIANT 1
#endif
#ifndef AHC054_PORT_MS
#define AHC054_PORT_MS 1100
#endif
#ifndef AHC054_WORK
#define AHC054_WORK 28
#endif
// Research variants: 0 expanded identical-shape portfolio,
// 1 residual paired branches, 2 matched far-tip branches, 3 dynamic suffix (separate).
namespace fold54 {
struct Report {int possible=0,near=0,pairs=0,trials=0,simulations=0,selected=0,length=0,detour=0;};
struct Pair {
  vector<int> left,right;
  int anchor_l=-1,anchor_r=-1,wall=-1,md=0,key=-1;
};
int md(const Problem& p,int v,int u){return abs(v/p.n-u/p.n)+abs(v%p.n-u%p.n);}
bool attached(const Problem& p,vector<char>& graph,const vector<int>& track,int at,bool add) {
  int used=0;
  if(add){
    for(int v:track){
      int count=0;
      for(int u:p.adj[v])count+=graph[u];
      if(!p.empty[v]||graph[v]||count!=1||(used==0&&find(p.adj[v].begin(),p.adj[v].end(),at)==p.adj[v].end()))break;
      graph[v]=1;++used;
    }
    if(used==int(track.size()))return used>0;
  }else used=track.size();
  for(int i=0;i<used;++i)graph[track[i]]=0;
  return false;
}
bool tree(const Problem& p,const vector<char>& cells,int spine_length){
  vector<int> d(p.n*p.n,-1),q{p.start};
  d[p.start]=0;int twice=0;
  for(size_t t=0;t<q.size();++t){
    int v=q[t];if(!p.empty[v]||!cells[v])return false;
    for(int u:p.adj[v])if(cells[u]){
      ++twice;
      if(d[u]<0){d[u]=d[v]+1;q.push_back(u);}
    }
  }
  return q.size()==size_t(count(cells.begin(),cells.end(),1))&&twice==2*(int(q.size())-1)&&d[p.goal]==spine_length;
}
Pair build_pair(const Problem& p,const vector<int>& spine,vector<char>& layout,
                int style,bool nearby,Report& met) {
  const int n=p.n*p.n,len=spine.size();
  vector<int> dist(n,-1),prev(n,-1),owner(n,-1),sp_at(n,-1),q,ports;
  vector<char> touching(n);
  for(int i=0;i<len;++i)sp_at[spine[i]]=i;
  for(int v=0;v<n;++v)if(layout[v])for(int u:p.adj[v])++touching[u];
  int period[]={5,8,12,17,3,23};
  const int s=period[style%6], phase=(style/6+3*style)%s;
  const int first=min(len/5,15);
  for(int v=0;v<n;++v)if(p.empty[v]&&!layout[v]&&touching[v]==1){
    int a=-1;
    for(int u:p.adj[v])if(layout[u])a=sp_at[u];
    if(a<0||a>=len-1||(a+phase)%s>=(style%3==2?2:1))continue;
    if(style%4==2&&a>len*4/5)continue;
    if(style%4==1&&a<first/2)continue;
    ports.push_back(v);owner[v]=a;dist[v]=1;
  }
  mt19937 mix(540013+style*7919+int(layout.size()));
  shuffle(ports.begin(),ports.end(),mix);
  q=ports;
  constexpr int lim=40;
  for(size_t i=0;i<q.size();++i){
    const int v=q[i];
    if(dist[v]>=lim)continue;
    for(int u:p.adj[v])if(p.empty[u]&&!layout[u]&&touching[u]==0&&dist[u]<0){
      dist[u]=dist[v]+1;prev[u]=v;owner[u]=owner[v];q.push_back(u);
    }
  }
  auto route=[&](int v){
    vector<int> pt;
    for(;v!=-1;v=prev[v])pt.push_back(v);
    reverse(pt.begin(),pt.end());return pt;
  };
  vector<array<int,5>> choices;
  auto propose=[&](int v,int u,int block,bool is_near){
    if(v==u||dist[v]<3||dist[u]<3||owner[v]==owner[u])return;
    const int a=min(owner[v],owner[u]),b=max(owner[v],owner[u]),space=dist[v]+dist[u];
    if(b-a<max(34,len/7)||a>len*3/4||(style%4==3&&b>=len*9/10))return;
    ++met.possible;if(is_near)++met.near;
    int shade=0;
    if(block>=0)for(int x:p.adj[block])shade+=!layout[x]&&touching[x]==0;
    int worth=4*space+2*(b-a)+3*shade+int(mix()%70);
    if(style%3==1)worth+=6*min(dist[v],dist[u])-a;
    if(style%3==2)worth+=(b-a)/2+space;
    choices.push_back({worth,v,u,block,b-a});
  };
  if(nearby) {
    // O(grid): an unused cell is the common, still opaque, direction
    // between the ends. Not assumed to be an empty cell in the physical maze.
    for(int b=0;b<n;++b)if(!layout[b]){
      int x[4],cnt=0;
      for(int v:p.adj[b])if(dist[v]>=3)x[cnt++]=v;
      for(int i=0;i<cnt;++i)for(int j=i+1;j<cnt;++j)propose(x[i],x[j],b,true);
    }
    // Same qualitative constraint, wider 3–6 Manhattan aperture.
    if(style%3>0 && choices.size()<80){
      for(int v:q)if(dist[v]>=3){
        int y=v/p.n,x=v%p.n;
        for(int dy=0;dy<=5;++dy)for(int dx=-5;dx<=5;++dx)
          if((dy!=0||dx>0)&&abs(dx)+dy>=3&&abs(dx)+dy<=5&&0<=x+dx&&x+dx<p.n&&y+dy<p.n){
            int u=(y+dy)*p.n+x+dx;
            propose(v,u,-1,true);
          }
      }
    }
  }else if(q.size()>2) {
    for(int i=0;i<max(128,int(q.size()));++i){
      int u=q[mix()%q.size()],v=q[mix()%q.size()];
      if(md(p,u,v)>=9)propose(v,u,-1,false);
    }
  }
  const size_t cap=min<size_t>(36,choices.size());
  partial_sort(choices.begin(),choices.begin()+cap,choices.end(),greater<>());
  for(size_t j=0;j<cap;++j){
    auto [wert,v,u,wall,separator]=choices[j];++met.trials;
    if(v==wall||u==wall)continue;
    auto a=route(v),b=route(u);
    if(wall>=0&&(find(a.begin(),a.end(),wall)!=a.end()||find(b.begin(),b.end(),wall)!=b.end()))continue;
    if(!attached(p,layout,a,spine[owner[v]],true))continue;
    if(!attached(p,layout,b,spine[owner[u]],true)){attached(p,layout,a,-1,false);continue;}
    ++met.pairs;
    return {move(a),move(b),owner[v],owner[u],wall,md(p,u,v),wert};
  }
  return {};
}
static void fill_board(const Problem& p,const vector<int>& spine,vector<char>& layout,int style,bool long_mode) {
  auto order=spine;
  if(style%2)reverse(order.begin(),order.end());
  if(style%4==2)rotate(order.begin(),order.begin()+order.size()/3,order.end());
  if(style%5==3)rotate(order.begin(),order.begin()+2*order.size()/3,order.end());
  if(style%5==4){mt19937 rot(543115+style);shuffle(order.begin(),order.end(),rot);}
  if(!long_mode){p.spurs(order,layout);return;}
  Setter w(p,move(layout));
  const int limit=(style%3==0?p.n+12:p.n/2+12);
  vector<int> subseq;
  auto fill=[&](const vector<int>& places,bool recurse){
    for(int v:places)if(v!=p.goal){
      vector<int> best;
      for(int u:p.adj[v]){
        auto a=w.chain(v,u,style,recurse?limit/2:limit);
        if(a.size()>best.size())best=move(a);
      }
      for(int u:best)w.saved[u]=1;
      if(!recurse)for(int j=2;j+1<int(best.size());j+=2)subseq.push_back(best[j]);
    }
  };
  fill(order,false);fill(subseq,true);
  layout=move(w.saved);
}
struct Entry{
  vector<char> cells;vector<int> scores;
  int style,kind,len,detour;double rank=0;
};
static vector<char> choose(Problem& p,const vector<int>& spine,const vector<char>& short_base,
                           Clock::time_point cutoff,Report& met) {
  const int z=p.n*p.n;
  vector<vector<int>> order(16,vector<int>(z));
  mt19937 rng(54781319);
  for(auto& tape:order){iota(tape.begin(),tape.end(),0);tape.erase(tape.begin()+p.start);shuffle(tape.begin(),tape.end(),rng);}
  vector<char> base(z);
  for(int v:spine)base[v]=1;
  Fictional sim(p);
  vector<Entry> all;
  auto eval=[&](Entry& e,int stop){
    while(int(e.scores.size())<stop){
      const int i=e.scores.size();
      int x=sim.evaluate(e.cells,order[i],cutoff);
      if(x<0)return false;
      e.scores.push_back(x);++met.simulations;
    }
    return true;
  };
  auto put=[&](vector<char> board,int style,int kind,int len,int detour) {
    for(auto& e:all)if(e.cells==board)return false;
    if(!tree(p,board,int(spine.size())-1))abort();
    Entry e{move(board),{},style,kind,len,detour};
    if(!eval(e,3))return false;
    all.push_back(move(e));
    return true;
  };
  if(!put(short_base,-1,0,0,0))return short_base;
  // Reserve the previous frozen selected plan as the first common comparator,
  // not just the simple short-spur board.
  int tc=0,sc=0;
  const auto prior_cutoff=min(cutoff,Clock::now()+chrono::milliseconds(220));
  auto prev=static_portfolio(p,spine,short_base,prior_cutoff,tc,sc,true);
  met.simulations+=sc;
  put(move(prev),0,0,0,0);
  auto bounded_clock=cutoff-chrono::milliseconds(170);
  const int style_max=2*AHC054_WORK;
  int kinds_added=0;
  for(int s=0;s<style_max&&Clock::now()<bounded_clock&&all.size()<size_t(AHC054_WORK);++s){
    auto board=base;
    int kind=0,total_pair=0,detour=0;
    if(AHC054_VARIANT!=0 && s%4>=2){
      for(int iter=0;iter<1+(s%5>=3);++iter){
        auto pair=build_pair(p,spine,board,s+iter*11,AHC054_VARIANT!=2,met);
        if(pair.left.empty())continue;
        total_pair+=pair.left.size()+pair.right.size();
        detour=max(detour,abs(pair.anchor_l-pair.anchor_r)+int(pair.left.size()+pair.right.size())-pair.md);
      }
      // The no-pair fallback is counted as an ordinary candidate, not a folded board.
      if(total_pair>0)kind=AHC054_VARIANT;
    }
    fill_board(p,spine,board,s+1,s%3!=0);
    if(put(move(board),s+1,kind,total_pair,detour))kinds_added+=kind>0;
  }
  auto order_index=vector<int>(all.size());
  iota(order_index.begin(),order_index.end(),0);
  // Matched tapes; first eliminate the candidates using only early tapes.
  auto rank_by=[&](int count){
    for(int i:order_index){
      double sum=0.;
      for(int j=0;j<count;++j)sum+=all[i].scores[j];
      all[i].rank=sum/count;
    }
    stable_sort(order_index.begin(),order_index.end(),[&](int u,int v){return all[u].rank>all[v].rank;});
  };
  rank_by(3);
  order_index.resize(min<size_t>(9,order_index.size()));
  auto ensure=[&](int x){if(x<int(all.size())&&find(order_index.begin(),order_index.end(),x)==order_index.end())order_index.push_back(x);};
  ensure(0);ensure(1);
  auto finish=[&](int m){
    vector<int> next;
    for(int i:order_index)if(eval(all[i],m))next.push_back(i);
    if(next.empty())return false;
    order_index=move(next);
    rank_by(m);
    return true;
  };
  int win=order_index.front();
  if(finish(8)){
    win=order_index.front();
    if(Clock::now()+chrono::milliseconds(50)<cutoff){
      order_index.resize(min<size_t>(4,order_index.size()));
      if(finish(16))win=order_index.front();
    }
  }
  const auto& e=all[win];
  met.selected=e.kind;met.length=e.len;met.detour=e.detour;
  return e.cells;
}
}
