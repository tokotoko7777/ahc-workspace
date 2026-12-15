  /*FLAT_SET*/
  using Packed=array<uint32_t,V>;
  using LongArc=array<array<short,8>,4>;
  using PatchMap=array<LongArc,V>;
  static int level(uint32_t v){return (bit_width(v)+3)/4;}
  static uint32_t unwrap(uint32_t a,int c){
     if(c)while(a>0&&int(a>>(4*(level(a)-1)))==c)
        a&=(uint32_t(1)<<(4*(level(a)-1)))-1;
     return a;
  }
  static pair<uint32_t,uint32_t> flip_move(uint32_t a,uint32_t b,int k,int ca,int cb){
     int d=level(b)*4;
     if constexpr(PATCH_SPEED&1){
        const int h=level(a),sh=4*(8-h+k);
        uint32_t u=a>>(4*k);
        u=((u&0x0f0f0f0fu)<<4)|((u&0xf0f0f0f0u)>>4);
        b|=(__builtin_bswap32(u)>>sh)<<d;
     }else for(int i=level(a)-1;i>=k;--i,d+=4)
        b|=((a>>(4*i))&15u)<<d;
     a&=(uint32_t(1)<<(k*4))-1;
     return {unwrap(a,ca),unwrap(b,cb)};
  }
  PatchMap patch_map()const{
     PatchMap z;
     for(int p=0;p<s;++p)for(int d=0;d<4;++d)
        for(int l=0;l<8;++l)z[p][d][l]=(l==0?ray[p][d][0]:(z[p][d][l-1]<0?-1:ray[z[p][d][l-1]][d][0]));
     return z;
  }
  void actual_apply(Packed& x,Move m,const PatchMap& ar,const array<int8_t,V>& home)const{
     assert(m.p>=0&&m.p<s&&m.k<level(x[m.p])&&m.d<4&&m.z>0&&m.z<=m.k+1);
     int q=ar[m.p][m.d][m.z-1];
     assert(q>=0&&level(x[q])+level(x[m.p])-m.k<=8);
     tie(x[m.p],x[q])=flip_move(x[m.p],x[q],m.k,home[m.p],home[q]);
  }
  static optional<pair<uint32_t,uint32_t>> predecessor(uint32_t u,uint32_t v,int z,int cu,int cv,
                                                        int removed_u,int removed_v,int moved){
     const int ku=level(u),gv=level(v),k=ku+removed_u,end=gv+removed_v;
     if(removed_u<0||removed_v<0||(!cu&&removed_u)||(!cv&&removed_v)
        ||end>8||k+moved>8||moved>end||moved<max(1,removed_v)||z>k+1)return nullopt;
     uint32_t a=u,b=v;
     for(int i=0;i<removed_u;++i)a|=uint32_t(cu)<<(4*(ku+i));
     for(int i=0;i<removed_v;++i)b|=uint32_t(cv)<<(4*(gv+i));
     for(int i=0;i<moved;++i)a|=((b>>(4*(end-i-1)))&15u)<<(4*(k+i));
     const int stay=end-moved;
     b&=(uint32_t(1)<<(4*stay))-1;
     if((cu&&int(a>>(4*(k+moved-1)))==cu)
        ||(cv&&stay&&int(b>>(4*(stay-1)))==cv))return nullopt;
     return pair{a,b};
  }
  vector<Move> path_bridge(const Packed& root,const Packed& goal,const vector<int>& points,
                           int cap,const PatchMap& ar,const array<int8_t,V>& home,
                           Clock::time_point stop,Stats& st,int width=48,span<const Packed> earlier={},int* chosen=nullptr)const{
     constexpr int Q=24,R=13;
     assert(points.size()<=Q&&cap>=1&&cap<R);
     const int n0=points.size();
     array<int8_t,V> ids;ids.fill(-1);
     for(int i=0;i<n0;++i)ids[points[i]]=i;
     int8_t jhome[Q];
     array<array<array<int8_t,8>,4>,Q> ed;
     array<uint32_t,Q> expect{};
     struct Node{array<uint32_t,Q> board{};int score=0,md=0,from=0;Move m{};uint64_t key=0;};
     Node init;
     int8_t need[Q][13]{},piece[Q][13]{};
     constexpr int INF=90;
     for(int i=0;i<n0;++i){
        int q=points[i];jhome[i]=home[q];
        init.board[i]=root[q];expect[i]=goal[q];
        fill(piece[i],piece[i]+13,INF);
        for(unsigned x=expect[i];x;x>>=4)++need[i][x&15];
        for(int d=0;d<4;++d)for(int l=0;l<8;++l)
           ed[i][d][l]=ar[q][d][l]<0?-1:ids[ar[q][d][l]];
     }
     if(init.board==expect)return {};
     // Estimating moves to a color target is only a beam ordering score.
     // The admissible prune is the number of mismatched cells / 2.
     for(int i=0;i<n0;++i)for(int j=0;j<n0;++j){
        int q=points[i],z=points[j];
        int dv=abs(q/n-z/n)+abs(q%n-z%n);
        int d=(dv+1)/2;
        for(int c=1;c<=K;++c)if(need[j][c]||home[z]==c)piece[i][c]=min(int(piece[i][c]),d);
     }
     const auto hash=[](uint32_t data,int q){
        uint64_t x=(uint64_t(data)<<9)+q;
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;
        x=(x^(x>>27))*0x94d049bb133111ebull;
        return x^(x>>31);
     };
     auto local_metric=[&](uint32_t w,int j){
        if(w==expect[j])return 0;
        int val=16;
        uint32_t x=w,y=expect[j];
        while(x&&y&&(x&15)==(y&15)){x>>=4;y>>=4;}
        for(uint32_t a=x;a;a>>=4)val+=3+min(15,int(piece[j][a&15]));
        return val+level(y)*3;
     };
     struct Exit {array<uint32_t,Q> board;int length,discrepancy;};
     unordered_map<uint64_t,Exit> exits;
     if(!earlier.empty()){
        assert(chosen);
        for(int j=0;j<int(earlier.size());++j){
           const auto& e=earlier[j];
           Exit z{};z.length=3+j;
           uint64_t k=0;
           for(int i=0;i<n0;++i){
              z.board[i]=e[points[i]];z.discrepancy+=z.board[i]!=expect[i];k^=hash(z.board[i],i);
           }
           exits[k]=z;
        }
     }
     int mismatch=0;
     for(int i=0;i<n0;++i){
        init.key^=hash(init.board[i],i);
        mismatch+=init.board[i]!=expect[i];
        init.score+=local_metric(init.board[i],i);
     }
     init.md=mismatch;
     vector<Node> layers[R];layers[0].push_back(init);
     /*REVERSE_LAYERS*/
     unordered_set<uint64_t> expanded;
     if constexpr(PATCH_MODE>=3)expanded.reserve(width*cap+4);
     unordered_set<uint64_t> seen[2];
     for(auto& t:seen)t.reserve(width*35);
     StampSet fast_seen((PATCH_SPEED&2)?width*32:0);
     vector<Node> pending;pending.reserve(width*25);
     for(int dep=0;dep<cap;++dep){
        if(Clock::now()>=stop)break;
        auto& fresh=seen[dep&1];
        if constexpr(PATCH_SPEED&2)fast_seen.clear(); else fresh.clear();
        pending.clear();
        int allowed_gap=2*(cap-1-dep);
        for(const auto& [_,z]:exits)if(z.length>dep+1)
            allowed_gap=max(allowed_gap,z.discrepancy+2*(z.length-2-dep));
        for(int j=0;j<int(layers[dep].size());++j){
           const Node& a=layers[dep][j];
           if constexpr(PATCH_MODE>=3)expanded.insert(a.key);
           int fast_cost[Q]; 
           if constexpr(PATCH_SPEED&4)
              for(int i=0;i<n0;++i)fast_cost[i]=local_metric(a.board[i],i);
           for(int i=0;i<n0;++i){
              const int h=level(a.board[i]);
              if(!h)continue;
              for(int d=0;d<4;++d)for(int l=0;l<h;++l){
                 int q=ed[i][d][l];if(q<0)continue;
                 const int g=level(a.board[q]);
                 for(int k=max(l,h+g-8);k<h;++k){
                    const auto [u,v]=flip_move(a.board[i],a.board[q],k,jhome[i],jhome[q]);
                    int gap=a.md-int(a.board[i]!=expect[i])-int(a.board[q]!=expect[q])
                              +int(u!=expect[i])+int(v!=expect[q]);
                    if(gap>allowed_gap)continue;
                    const Move m{short(points[i]),uint8_t(k),uint8_t(d),uint8_t(l+1)};
                    if(gap==0){
                        vector<Move> out{m};int ix=j;
                        for(int back=dep;back>0;--back){auto& x=layers[back][ix];out.push_back(x.m);ix=x.from;}
                        reverse(out.begin(),out.end());return out;
                    }
                    const uint64_t h0=a.key^hash(a.board[i],i)^hash(a.board[q],q)^hash(u,i)^hash(v,q);
                    if constexpr(PATCH_MODE>=5){
                       if(auto it=exits.find(h0);it!=exits.end()&&it->second.length>dep+1){
                          const auto& qt=it->second.board;
                          bool matches=true;
                          for(int j0=0;j0<n0;++j0)
                             if(qt[j0]!=(j0==i?u:j0==q?v:a.board[j0])){matches=false;break;}
                          if(matches){
                             vector<Move> out{m};int ix=j;
                             for(int back=dep;back>0;--back){auto& x=layers[back][ix];out.push_back(x.m);ix=x.from;}
                             reverse(out.begin(),out.end());*chosen=it->second.length;
                             ++st.patch_alt_exit;return out;
                          }
                       }
                    }
                    if constexpr(PATCH_MODE>=3){
                       if(auto it=backward.states.find(h0);it!=backward.states.end()&&it->second.first+dep+1<=cap){
                           const auto& qt=backward.layer[it->second.first][it->second.second].board;
                           bool matches=true;
                           for(int x=0;x<n0;++x)if(qt[x]!=(x==i?u:x==q?v:a.board[x])){matches=false;break;}
                           if(matches){
                              vector<Move> out{m};int ix=j;
                              for(int back=dep;back>0;--back){auto& x=layers[back][ix];out.push_back(x.m);ix=x.from;}
                              reverse(out.begin(),out.end());
                              auto b=unpack_reverse(it->second);out.insert(out.end(),b.begin(),b.end());
                              ++st.patch_reverse;return out;
                           }
                       }
                       if(expanded.contains(h0))continue;
                    }
                    if constexpr(PATCH_SPEED&2){if(!fast_seen.insert(h0))continue;}
                    else if(!fresh.insert(h0).second)continue;
                    const int cost=a.score-((PATCH_SPEED&4)?fast_cost[i]:local_metric(a.board[i],i))
                                          -((PATCH_SPEED&4)?fast_cost[q]:local_metric(a.board[q],q))
                                  +local_metric(u,i)+local_metric(v,q);
                    Node b=a;b.board[i]=u;b.board[q]=v;b.score=cost;b.md=gap;b.key=h0;b.m=m;b.from=j;
                    pending.push_back(b);++st.patch_states;
                 }
              }
           }
           if((j&7)==0&&Clock::now()>=stop)break;
        }
        if(pending.empty())break;
        auto less=[](const Node& a,const Node& b){return tie(a.score,a.key)<tie(b.score,b.key);};
        if(int(pending.size())>width){
           nth_element(pending.begin(),pending.begin()+width,pending.end(),less);pending.resize(width);
        }
        sort(pending.begin(),pending.end(),less);
        layers[dep+1]=pending;
     }
     return {};
  }
  vector<Move> patch_retime(vector<Move> plan,Clock::time_point stop,Stats& st,int fixed=-1,uint32_t seed=722553)const{
     if(plan.size()<3)return plan;
     const auto ar=patch_map();
     array<int8_t,V> h{};for(int c=0;c<K;++c)h[homes[c]]=c+1;
     Packed start{};for(int i=0;i<s;++i)if(g0[i]>=0)start[i]=g0[i]+1;
     mt19937 rng(seed);
     vector<Packed> states;
     vector<int> events;
     vector<Move> best_plan;
     if constexpr(PATCH_NEUTRAL)best_plan=plan;
     int last_gain=0;
     struct MergeHash {
        size_t operator()(const vector<uint32_t>& e) const {
           size_t v=32747473;
           for(auto x:e)v=(v^x)*998243399u+(v>>23);
           return v;
        }
     };
     unordered_set<vector<uint32_t>,MergeHash> failures;
     for(int it=0;Clock::now()<stop&&(fixed<0||it<fixed);++it){
        if(states.empty()){
           states.push_back(start);events.clear();
           for(int i=0;i<int(plan.size());++i){
              const Move m=plan[i];const int q=ar[m.p][m.d][m.z-1];
              auto a=states.back();
              if(a[q]||h[q]||h[m.p])events.push_back(i);
              actual_apply(a,m,ar,h);states.push_back(a);
           }
        }
        if(events.empty())break;
        if(plan.size()<4)break;
        if constexpr(PATCH_NEUTRAL){
           if(it-last_gain>56 && it%7==0){
              struct Probe {int a,b,steps;};
              const int e=int(rng()%(plan.size()-1));
              const auto &m=plan[e], &z=plan[e+1];
              if(!(tie(m.p,m.k,m.d,m.z)==tie(z.p,z.k,z.d,z.z))){
                auto x=states[e];
                auto legal=[&](Move op){
                  if(op.k>=level(x[op.p])||!op.z||op.z>op.k+1)return false;
                  int q=ar[op.p][op.d][op.z-1];
                  if(q<0||level(x[q])+level(x[op.p])-op.k>8)return false;
                  actual_apply(x,op,ar,h);return true;
                };
                if(legal(z)&&legal(m)&&x==states[e+2]){
                   swap(plan[e],plan[e+1]);++st.patch_neutral;
                   states.clear();continue;
                }
              }
           }
        }
        int e=events[rng()%events.size()];
        int size=4+rng()%8;
        size=min(size,int(plan.size()));
        int l=clamp(e-int(rng()%size),0,int(plan.size())-size), r=l+size;
        vector<int> points;array<bool,V> on{};
        auto add=[&](int p){if(p>=0&&!on[p]&&points.size()<24){points.push_back(p);on[p]=true;}};
        for(int i=l;i<r;++i){
           const auto m=plan[i];add(m.p);add(ar[m.p][m.d][m.z-1]);
        }
        if(points.size()<3)continue;
        const int fixed_n=points.size();
        // Additional locations are only temporary buffers; their original
        // ordered stacks must be restored before reusing the untouched suffix.
        if(it%3!=0)for(int j=0;j<fixed_n&&points.size()<17;++j)
           for(int d=0;d<4&&points.size()<17;++d)
              add(ar[points[j]][d][0]);
        const bool eq_eligible=PATCH_NEUTRAL==2&&it-last_gain>42&&it%5==0;
        vector<uint32_t> key;
        if constexpr(PATCH_SPEED&8){
           key.reserve(2+size+points.size()*2);
           key.push_back(2*size+eq_eligible);
           for(int i=l;i<r;++i){
              const auto m=plan[i];key.push_back(m.p+(uint32_t(m.k)<<9)+(uint32_t(m.d)<<13)+(uint32_t(m.z)<<15));
           }
           for(int p:points){key.push_back(p);key.push_back(states[l][p]);}
           if(failures.contains(key)){++st.patch_duplicate;continue;}
        }
        ++st.patch_attempts;
        int use_size=size;
        span<const Packed> others;
        if constexpr(PATCH_MODE>=5)if(size>3)others=span<const Packed>(states).subspan(l+3,size-3);
        vector<Move> a;
        if constexpr(SINGLE_BRIDGE)if(!eq_eligible){
           const auto quick=min(stop,Clock::now()+chrono::microseconds(380));
           a=solitary_bridge(states[l],states[r],size-1,ar,h,quick,st);
           if(!a.empty())st.single_saved+=size-a.size();
        }
        if(a.empty())a=path_bridge(states[l],states[r],points,size-1+eq_eligible,ar,h,stop,st,PATCH_MODE==2?96:40,others,&use_size);
        r=l+use_size;
        if(a.empty()&&states[l]!=states[r]){
           if constexpr(PATCH_SPEED&8)if(failures.size()<16000 && Clock::now()<stop)
              failures.insert(move(key));
           continue;
        }
        assert(a.size()<=unsigned(use_size));
        if(a.size()==unsigned(use_size)){
           const bool same=equal(a.begin(),a.end(),plan.begin()+l,[](Move a,Move b){
              return tie(a.p,a.k,a.d,a.z)==tie(b.p,b.k,b.d,b.z);
           });
           if(same)continue;
           ++st.patch_neutral;
        }
        auto scratch=states[l];
        for(auto m:a)actual_apply(scratch,m,ar,h);
        if(scratch!=states[r])abort();
        if(a.size()<unsigned(use_size)){++st.patch_accept;st.patch_gains+=use_size-a.size();last_gain=it;}
        plan.erase(plan.begin()+l,plan.begin()+r);plan.insert(plan.begin()+l,a.begin(),a.end());
        if constexpr(PATCH_NEUTRAL)if(plan.size()<best_plan.size())best_plan=plan;
        states.clear();
     }
     if constexpr(PATCH_NEUTRAL)return best_plan;
     return plan;
  }
