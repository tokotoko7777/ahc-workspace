  // A packet is a converging tree, not necessarily a single pickup chain.
  // The subset DP is exact on frozen external footprints. Our reconstruction
  // may touch other branches early, so the full physical boundary is priced.
  vector<Move> tree_packet(const Route& nodes,const Sheet& before,int bound,Clock::time_point end,
                           Stats& st)const{
     const int m=nodes.size();if(m<3||m>8||bound<=m||Clock::now()>=end)return {};
     const int all=(1<<m)-1,h=homes[before[nodes[0]]],color=before[nodes[0]];
     const int inf=bound;
     if(bound>=2000)return {};
     auto base=before;for(int q:nodes)base[q]=-1;
     vector<short> dp((all+1)*s,inf),choice((all+1)*s);
     for(int i=0;i<m;++i)dp[(1<<i)*s+nodes[i]]=0;
     struct Ticket{short p;int next;};
     vector<Ticket> entries;entries.reserve(s*8);
     vector<int> queue(bound);
     for(int mask=1;mask<=all;++mask){
        if((mask&3)==0&&Clock::now()>=end)return {};
        auto* dist=dp.data()+mask*s;
        auto* pred=choice.data()+mask*s;
        const int cargo=popcount(unsigned(mask)),anchor=mask&-mask,t=mask^anchor;
        if(t)for(int sub=(t-1)&t;;sub=(sub-1)&t){
           // Non-empty complement and each unordered split once.
           const int a=sub|anchor,b=mask^a;
           for(int p=0;p<s;++p){
              if(cargo==8&&base[p]>=0)continue;
              const int q=dp[a*s+p]+dp[b*s+p];
              if(q<dist[p]){dist[p]=q;pred[p]=a;}
           }
           if(!sub)break;
        }
        fill(queue.begin(),queue.end(),-1);entries.clear();
        auto push=[&](int d,int p){
           const int old=queue[d];queue[d]=entries.size();entries.push_back({short(p),old});
        };
        for(int p=0;p<s;++p)if(dist[p]<inf)push(dist[p],p);
        for(int d=0;d+1<inf;++d)while(queue[d]>=0){
           int at=queue[d],p=entries[at].p;queue[d]=entries[at].next;
           if(dist[p]!=d||p==h)continue;
           const int stride=1+(base[p]>=0);
           for(int v=0;v<4;++v)for(int z=0;z<stride;++z){
              const int q=ray[p][v][z];
              if(q<0||(cargo==8&&base[q]>=0)||dist[q]<=d+1)continue;
              dist[q]=d+1;pred[q]=-p-1;push(d+1,q);
           }
        }
     }
     if(dp[all*s+h]>=bound)return {};
     ++st.tree_relaxed;
     Sheet after=before;for(int q:nodes)after[q]=-1;
     const auto ar=patch_map();
     array<int8_t,V> known{};for(int c=0;c<K;++c)known[homes[c]]=c+1;
     for(int reverse0=0;reverse0<2;++reverse0){
        Packed board{};for(int q=0;q<s;++q)if(before[q]>=0)board[q]=before[q]+1;
        vector<Move> out;
        auto schedule=[&](auto&& go,int mask,int at)->bool{
           const int parent=choice[mask*s+at];
           if(!parent)return level(board[at])>0&&(board[at]&15)==unsigned(color+1);
           if(parent>0){
              const int a=parent,b=mask^parent;
              return reverse0?go(go,b,at)&&go(go,a,at):go(go,a,at)&&go(go,b,at);
           }
           const int p=-parent-1;
           if(!go(go,mask,p))return false;
           const int count=popcount(unsigned(mask)),height=level(board[p]);
           if(height<count||level(board[at])+count>8)return false;
           const int k=height-count;
           for(uint32_t t=board[p]>>(4*k);t;t>>=4)if((t&15)!=unsigned(color+1))return false;
           for(int d=0;d<4;++d)for(int z=0;z<min(2,k+1);++z)if(ar[p][d][z]==at){
              const Move x{short(p),uint8_t(k),uint8_t(d),uint8_t(z+1)};
              actual_apply(board,x,ar,known);out.push_back(x);return true;
           }
           return false;
        };
        if(schedule(schedule,all,h)&&int(out.size())<bound && boundary_ok(before,after,out)){
           ++st.tree_legal;return out;
        }
     }
     return {};
  }
  vector<Move> tree_sweep(const vector<Move>& solution,Clock::time_point end,Stats& st,int max_m)const{
     vector<Packet> a=dissect(solution);
     vector<Sheet> before{g0};
     vector<int> index;
     for(int i=0;i<int(a.size());++i){
        auto g=before.back();
        for(int p:a[i].nodes)g[p]=-1;
        before.push_back(g);
        if(a[i].nodes.size()>=3&&int(a[i].nodes.size())<=max_m)index.push_back(i);
     }
     sort(index.begin(),index.end(),[&](int i,int j){
        const auto rank=[&](int i){
           const auto& u=a[i].nodes;
           // Favor scattered packets rather than pouring budget into mostly
           // one-jump chains which are already close to the pickup lower bound.
           return int(40*(a[i].moves.size()-u.size())/(2+u.size()));
        };
        return pair{rank(i),i}>pair{rank(j),j};
     });
     for(int i:index){
        if(Clock::now()>=end)break;
        const int m=a[i].nodes.size(),old=a[i].moves.size();
        const auto cap=min(end,Clock::now()+chrono::microseconds(m<=5?3600:m==6?7800:12000));
        ++st.tree_trials;
        auto x=tree_packet(a[i].nodes,before[i],old,cap,st);
        if(!x.empty()){st.tree_gain+=old-x.size();a[i].moves=move(x);}
     }
     vector<Move> out;
     for(const auto& q:a)out.insert(out.end(),q.moves.begin(),q.moves.end());
     return out;
  }
