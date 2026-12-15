  struct ShapeCost {
     const Problem& p;
     bool use_order;
     array<Sheet,12> near;
     vector<array<uint16_t,12>> tour;
     unordered_map<uint64_t,int> memo;
     ShapeCost(const Problem& z,bool ord):p(z),use_order(ord),near(z.d0),tour(ord?0:1u<<z.K) {
        memo.reserve(16384);
        if(ord)return;
        for(int mask=1;mask<(1<<p.K);++mask)for(int c=0;c<p.K;++c){
           int d=30000;
           for(unsigned k=mask;k;k&=k-1){
              int j=countr_zero(k);
              d=min(d,int(tour[mask^(1<<j)][j])+int(near[j][p.homes[c]]));
           }
           tour[mask][c]=d;
        }
     }
     pair<int,uint32_t> first(uint32_t w)const {
        int c=w&15;while(int(w&15)==c)w>>=4;
        return {c-1,w};
     }
     pair<int,uint32_t> last(uint32_t w)const {
        int d=4*(level(w)-1),c=w>>d;
        while(d>=0&&int(w>>d)==c){
           w&=(uint32_t(1)<<d)-1;d-=4;
        }
        return {c-1,w};
     }
     int goal(uint32_t w,int at){
        if(!w)return 0;
        const unsigned h=level(w);
        const uint32_t other=reversed_stack(w,h);
        const uint64_t key=uint64_t(min(w,other))|(uint64_t(at)<<32);
        if(auto it=memo.find(key);it!=memo.end())return it->second;
        int best=30000;
        if(!use_order){
           unsigned mask=0;for(uint32_t x=w;x;x>>=4)mask|=1u<<((x&15)-1);
           for(unsigned k=mask;k;k&=k-1){
              int j=countr_zero(k);
              best=min(best,int(near[j][at])+int(tour[mask^(1u<<j)][j]));
           }
        }else{
           const auto [a,x]=first(w);
           const auto [b,y]=last(w);
           best=min(int(near[a][at])+goal(x,p.homes[a]),int(near[b][at])+goal(y,p.homes[b]));
        }
        if(memo.size()<140000)memo.emplace(key,best);
        return best;
     }
  };
/*FOREST_CLOSE*/
  vector<Move> forest_construct(Clock::time_point end,Stats& st,int kind,uint32_t seed)const{
     const auto ar=patch_map();
     array<int8_t,V> home{};for(int c=0;c<K;++c)home[homes[c]]=c+1;
     Packed board{};for(int p=0;p<s;++p)if(g0[p]>=0)board[p]=g0[p]+1;
     ShapeCost f(*this,kind%2==0);
     array<int,V> load{},version{};
     for(int p=0;p<s;++p)load[p]=f.goal(board[p],p);
     int alive=people;
     mt19937 rng(seed);
     struct Act {
         int priority=0,old_u=0,old_v=0;
         Move m{};
         bool operator<(const Act& a)const{return priority<a.priority;}
     };
     priority_queue<Act> pq;
     auto publish=[&](int p,int d,int l,int first){
         int q=ar[p][d][l];
         int h=level(board[p]);
         if(q<0||h<l+1)return;
         int g=level(board[q]);
         for(int k=max(l,h+g-8);k<h;++k){
            auto [u,v]=flip_move(board[p],board[q],k,home[p],home[q]);
            int delta=load[p]+load[q]-f.goal(u,p)-f.goal(v,q);
            if(delta<=0)continue;
            const int red=h+g-level(u)-level(v);
            int merge=int(u==0&&v&&g>0);
            const int priority=128*delta+48*red+64*merge+int(rng()%64);
            pq.push({priority,version[p],version[q],{short(p),uint8_t(k),uint8_t(d),uint8_t(l+1)}});
         }
     };
     auto pub=[&](int p,bool incoming){
         for(int d=0;d<4;++d)for(int l=0;l<8;++l){
            if(ar[p][d][l]<0)break;
            if(l<level(board[p]))publish(p,d,l,0);
            if(incoming)publish(ar[p][d][l],d^1,l,0);
         }
     };
     for(int p=0;p<s;++p)if(board[p])pub(p,false);
     vector<Move> path;
     for(int work=0;!pq.empty()&&alive>0&&(work&31?true:Clock::now()<end);++work){
        const Act best=pq.top();pq.pop();
        const auto m=best.m;
        int u=m.p,v=ar[u][m.d][m.z-1];
        if(best.old_u!=version[u]||best.old_v!=version[v])continue;
        const int before=level(board[u])+level(board[v]);
        actual_apply(board,m,ar,home);path.push_back(m);
        alive-=before-level(board[u])-level(board[v]);
        ++version[u];++version[v];load[u]=f.goal(board[u],u);load[v]=f.goal(board[v],v);
        pub(u,true);pub(v,true);
        if(pq.size()>500000)break;
     }
     st.forest_prefix+=path.size();st.forest_left+=alive;
     int evacuate=0;
     // Exact legality, only the top from one stack is moving. Traversing a
     // temporary stack preserves all slime underneath except official home pops.
     while(alive&&Clock::now()<end){
        array<int,V> queue;vector<int> starts;
        for(int p=0;p<s;++p)if(board[p]){
            const int c=(board[p]>>(4*(level(board[p])-1)))-1;
            starts.push_back(p);
        }
        sort(starts.begin(),starts.end(),[&](int a,int b){
           int c=(board[a]>>(4*(level(board[a])-1)))-1;
           int d=(board[b]>>(4*(level(board[b])-1)))-1;
           return pair{d0[c][a],-level(board[a])}<pair{d0[d][b],-level(board[b])};
        });
        bool progress=false;
        if(kind>=3){
           auto seq=finish_packets(board,starts,ar,home,end);
           if(!seq.empty()){
              const int old=alive;
              for(auto m:seq){
                 const int s0=m.p,t0=ar[m.p][m.d][m.z-1];
                 const int p=level(board[s0])+level(board[t0]);
                 actual_apply(board,m,ar,home);path.push_back(m);
                 alive-=p-level(board[s0])-level(board[t0]);
              }
              assert(alive<old);
              continue;
           }
        }
        for(int u:starts){
           if(Clock::now()>=end)break;
           const int c=(board[u]>>(4*(level(board[u])-1)))-1,h=homes[c];
           if(level(board[h])>=8)continue;
           Sheet pre;pre.fill(-1);pre[u]=u;
           array<uint8_t,V> direction,length;
           queue[0]=u;int last=1;
           for(int i=0;i<last&&pre[h]<0;++i){
              const int v=queue[i],zmax=level(board[v])+int(v!=u);
              for(int d=0;d<4;++d)for(int l=0;l<zmax;++l){
                 int q=ar[v][d][l];if(q<0)break;
                 if(pre[q]>=0||level(board[q])>=8)continue;
                 pre[q]=v;direction[q]=d;length[q]=l+1;queue[last++]=q;
              }
           }
           if(pre[h]<0)continue;
           vector<Move> seq;
           for(int a=h;a!=u;a=pre[a]){
              const int b=pre[a];
              seq.push_back({short(b),uint8_t(level(board[b])-int(b==u)),direction[a],length[a]});
           }
           for(int j=int(seq.size())-1;j>=0;--j){
              auto m=seq[j];const int s0=m.p,t0=ar[m.p][m.d][m.z-1];
              const int p=level(board[s0])+level(board[t0]);
              actual_apply(board,m,ar,home);path.push_back(m);
              alive-=p-level(board[s0])-level(board[t0]);
           }
           progress=true;break;
        }
        if(!progress){
           if(++evacuate>=10)break;
           for(int u:starts)if(level(board[u])==8&&!progress)for(int d=0;d<4&&!progress;++d){
               int v=ar[u][d][0];if(v<0||level(board[v])==8)continue;
               Move m{short(u),7,uint8_t(d),1};int v0=level(board[u])+level(board[v]);
               actual_apply(board,m,ar,home);path.push_back(m);
               alive-=v0-level(board[u])-level(board[v]);progress=true;
           }
           if(!progress)break;
        }
     }
     if(alive)return {};
     ++st.forest_solved;st.forest_best=min(st.forest_best,int(path.size()));
     return path;
  }
