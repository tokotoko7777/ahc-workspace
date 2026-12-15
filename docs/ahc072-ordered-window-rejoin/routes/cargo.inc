  static uint32_t reversed_stack(uint32_t x,int n){
     x=((x&0x0f0f0f0fu)<<4)|((x&0xf0f0f0f0u)>>4);
     return __builtin_bswap32(x)>>(4*(8-n));
  }
  ParityReach event_reach(int p,const Sheet& g,int n,uint32_t word,const array<uint8_t,V>& home,int left)const{
     ParityReach r;r.dist.fill(-1);
     const int top=word>>(4*(n-1)),bottom=word&15u;
     int16_t q[2*V];q[0]=2*p;r.dist[2*p]=0;int size=1;
     for(int i=0;i<size;++i){
        const int u=q[i],v=u/2,par=u&1,steps=r.dist[u];
        if(steps>=left)break;
        // On meeting a home that can desummon the upper run, the entire
        // state changes; this is an event, not a traversable BFS vertex.
        if(steps&&int(home[v])==(par?bottom:top))continue;
        const int stride=1+int(g[v]>=0);
        for(int d=0;d<4;++d)for(int s0=0;s0<stride;++s0){
           const int w=ray[v][d][s0];
           if(w<0||(n==8&&g[w]>=0))continue;
           const int key=2*w+(par^1);
           if(r.dist[key]>=0)continue;
           r.dist[key]=steps+1;r.prev[key]=u;r.dir[key]=d;r.len[key]=s0+1;q[size++]=key;
        }
     }
     return r;
  }
  vector<Move> cargo_beam(const Route& points,const Sheet& before,int bound,Clock::time_point end,
                          Stats& st,int width=16)const{
     const unsigned n=points.size();
     if(n<2||n>8||bound<2)return {};
     const unsigned all=(1u<<n)-1;
     array<uint8_t,V> home{};
     bitset<12> colors;
     for(int q:points){assert(before[q]>=0);colors[before[q]]=true;}
     vector<int> hs;
     for(int c=0;c<K;++c)if(colors[c]){hs.push_back(homes[c]);home[homes[c]]=c+1;}
     if(hs.size()>3)return {};
     struct Node {
        uint32_t word=0;
        int p=-1,cost=0,lower=0;
        unsigned used=0;
        vector<Move> path;
        uint64_t sig()const{return word|(uint64_t(used)<<32)|(uint64_t(p+1)<<40);}
     };
     array<vector<Node>,17> layers;layers[0].emplace_back();
     vector<Move> answer;
     for(int grade=0;grade<int(2*n);++grade){
        if(Clock::now()>=end)break;
        auto& tab=layers[grade];
        auto order=[](const Node& a,const Node& b){return tuple{a.lower,a.cost,a.sig()}<tuple{b.lower,b.cost,b.sig()};};
        sort(tab.begin(),tab.end(),order);
        unordered_set<uint64_t> considered;considered.reserve(width*2);
        int expanded=0;
        for(auto& a:tab){
           if(expanded>=width||Clock::now()>=end)break;
           if(a.cost+1>=bound||!considered.insert(a.sig()).second)continue;
           ++expanded;++st.cargo_states;
           auto ground=before;
           for(unsigned q=a.used;q;q&=q-1)ground[points[countr_zero(q)]]=-1;
           auto push=[&](uint32_t w,int p,unsigned mask,const vector<Move>& m0,optional<Move> last={}){
              int cost=a.cost+m0.size()+last.has_value();
              if(cost>=bound)return;
              Node z{w,w?p:-1,cost,0,mask,{}};
              int estimate=0;
              if(w){
                 int h=level(w);
                 const int v1=(w&15u)-1,v2=(w>>(4*(h-1)))-1;
                 estimate+=3*min(d0[v1][p],d0[v2][p]);
              }
              for(unsigned rest=all^mask;rest;rest&=rest-1){
                 int q=points[countr_zero(rest)];
                 estimate+=max(0,int(d0[before[q]][q]))/(n<=4?2:4);
              }
              z.lower=cost*10+estimate;
              int rank=2*popcount(mask)-level(w);assert(rank>grade&&rank<=int(2*n));
              z.path=a.path;z.path.insert(z.path.end(),m0.begin(),m0.end());if(last)z.path.push_back(*last);
              if(rank==int(2*n)){bound=cost;answer=move(z.path);return;}
              layers[rank].push_back(move(z));
           };
           if(!a.word){
               for(unsigned q=all^a.used;q;q&=q-1){
                  int j=countr_zero(q),p=points[j];
                  push(ground[p]+1,p,a.used|(1u<<j),{});
               }
               continue;
           }
           int height=level(a.word);
           const auto r=event_reach(a.p,ground,height,a.word,home,bound-a.cost-1);
           const uint32_t flips[2]={a.word,reversed_stack(a.word,height)};
           if(height<8)for(unsigned q=all^a.used;q;q&=q-1){
              int j=countr_zero(q),p=points[j];
              for(int k=0;k<2;++k){
                 int dst=2*p+k;if(r.dist[dst]<0||a.cost+r.dist[dst]>=bound)continue;
                 auto path=parity_route(a.p,dst,r,ground);
                 push((flips[k]<<4)|(ground[p]+1),p,a.used|(1u<<j),path);
              }
           }
           for(int h:hs)for(int k=0;k<2;++k){
              const int dst=2*h+k;if(r.dist[dst]<0||a.cost+r.dist[dst]>=bound)continue;
              auto w=flips[k],u=unwrap(w,home[h]);
              if(u!=w){
                 const auto x=parity_route(a.p,dst,r,ground);
                 push(u,h,a.used,x);continue;
              }
              int keep=0;for(auto x=w;x&&int(x&15)==home[h];x>>=4)++keep;
              if(!keep||keep>=height)continue;
              const auto x=parity_route(a.p,dst,r,ground);
              const auto flying=reversed_stack(w>>(4*keep),height-keep);
              for(int d=0;d<4;++d)for(int l=1;l<=keep+1;++l){
                 const int q=take_step(h,d,l);if(q<0)break;
                 if(height-keep+int(ground[q]>=0)>8)continue;
                 push(unwrap(flying,home[q]),q,a.used,x,Move{short(h),uint8_t(keep),uint8_t(d),uint8_t(l)});
              }
           }
        }
     }
     return answer;
  }
