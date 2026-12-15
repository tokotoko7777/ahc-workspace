     struct ReverseResult {
        array<vector<Node>,4> layer;
        unordered_map<uint64_t,pair<int,int>> states;
     } backward;
     auto unpack_reverse=[&](pair<int,int> v){
        vector<Move> arr;
        while(v.first>0){
           const auto& x=backward.layer[v.first][v.second];
           arr.push_back(x.m);v={v.first-1,x.from};
        }
        return arr;
     };
     if constexpr(PATCH_MODE==3||PATCH_MODE==4||PATCH_MODE==6){
        if(cap>=4&&Clock::now()<stop){
           const int rmax=min(3,1+cap/4),rwidth=PATCH_MODE==4?64:32;
           backward.states.reserve((1+rmax)*rwidth);
           Node end;end.board=expect;
           array<int,13> max_color{};
           for(int i=0;i<n0;++i){
              end.key^=hash(end.board[i],i);
              for(uint32_t a=init.board[i];a;a>>=4)++max_color[a&15];
              end.md+=end.board[i]!=init.board[i];
           }
           backward.states[end.key]={0,0};backward.layer[0].push_back(end);
           auto metric=[&](uint32_t w,int i){
              auto u=init.board[i];
              if(w==u)return 0;
              while(w&&u&&(w&15)==(u&15)){w>>=4;u>>=4;}
              return 15+5*level(w)+4*level(u);
           };
           for(int i=0;i<n0;++i)backward.layer[0][0].score+=metric(end.board[i],i);
           vector<Node> next;next.reserve(1024);
           unordered_set<uint64_t> seen_back;seen_back.reserve(1024);
           for(int depth=0;depth<rmax&&Clock::now()<stop;++depth){
              next.clear();seen_back.clear();
              const auto& layer=backward.layer[depth];
              for(int ix=0;ix<(int)layer.size();++ix){
                 const auto& a=layer[ix];
                 auto missing=max_color;
                 for(int cell=0;cell<n0;++cell)for(uint32_t w=a.board[cell];w;w>>=4)--missing[w&15];
                 for(int i=0;i<n0;++i){
                    const int hu=level(a.board[i]),cu=jhome[i],max_u=(cu?missing[cu]:0);
                    for(int ra=0;ra<=min(7-hu,max_u);++ra){
                       const int k=hu+ra;
                       for(int d=0;d<4;++d)for(int l=0;l<=k;++l){
                          const int j=ed[i][d][l];if(j<0)continue;
                          const int hv=level(a.board[j]),cv=jhome[j],max_v=(cv?missing[cv]:0);
                          for(int rb=0;rb<=min(8-hv,max_v);++rb)for(int x=max(1,rb);x<=min(8-k,hv+rb);++x){
                             auto uv=predecessor(a.board[i],a.board[j],l+1,cu,cv,ra,rb,x);
                             if(!uv)continue;
                             const auto [u,v]=*uv;
                             int md=a.md-(a.board[i]!=init.board[i])-(a.board[j]!=init.board[j])
                                   +(u!=init.board[i])+(v!=init.board[j]);
                             if(md>2*(cap-1-depth))continue;
                             const uint64_t h0=a.key^hash(a.board[i],i)^hash(a.board[j],j)^hash(u,i)^hash(v,j);
                             if(backward.states.contains(h0)||!seen_back.insert(h0).second)continue;
                             Node b=a;b.board[i]=u;b.board[j]=v;b.from=ix;b.m={short(points[i]),uint8_t(k),uint8_t(d),uint8_t(l+1)};
                             b.score=a.score-metric(a.board[i],i)-metric(a.board[j],j)+metric(u,i)+metric(v,j);
                             b.key=h0;b.md=md;
                             next.push_back(b);++st.patch_rstates;
                          }
                       }
                    }
                 }
                 if((ix&3)==0&&Clock::now()>=stop)break;
              }
              auto less=[](const Node& a,const Node& b){return tie(a.score,a.key)<tie(b.score,b.key);};
              if(next.empty())break;
              if(int(next.size())>rwidth){
                 nth_element(next.begin(),next.begin()+rwidth,next.end(),less);next.resize(rwidth);
              }
              sort(next.begin(),next.end(),less);
              backward.layer[depth+1]=next;
              for(int j=0;j<int(next.size());++j)backward.states[next[j].key]={depth+1,j};
           }
           if(auto it=backward.states.find(init.key);it!=backward.states.end()&&
              backward.layer[it->second.first][it->second.second].board==init.board){
              ++st.patch_reverse;return unpack_reverse(it->second);
           }
        }
     }
