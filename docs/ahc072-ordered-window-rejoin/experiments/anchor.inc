  struct AnchorStats{int valued=0, tried=0, wins=0, gain=0, predicted=0, real_riding=0;};
  vector<Move> anchor_lending(const vector<Move>& org,Clock::time_point stop,AnchorStats& st)const{
     auto a=dissect(org);
     for(int round=0;round<3&&Clock::now()<stop;++round){
        const int n=a.size();
        vector<Sheet> before{g0};
        array<int,V> owner;owner.fill(-1);
        vector<int> coords;
        for(int i=0;i<n;++i){
           Sheet g=before.back();
           for(int q:a[i].nodes){g[q]=-1;owner[q]=i;coords.push_back(q);}
           before.push_back(g);
        }
        vector<vector<int>> benefits(s,vector<int>(n+1));
        for(int i=0;i<n&&Clock::now()<stop;++i){
           const Route &u=a[i].nodes;
           const int h=homes[g0[u[0]]];
           auto g=before[i];
           for(int j=0;j<int(u.size())&&j<7;++j){
              const int src=u[j],dst=j+1<int(u.size())?u[j+1]:h;
              g[src]=-1;
              const auto d=search(src,h,g);
              if(d.dist[dst]<=1)continue;
              Sheet rev;rev.fill(-1);rev[dst]=0;
              short q[V];q[0]=dst;int last=1;
              for(int k=0;k<last;++k){
                 const int p=q[k];
                 for(int d0=0;d0<4;++d0)for(int z=0;z<2;++z){
                    int v=ray[p][d0][z];
                    if(v<0||v==h||rev[v]>=0||(z&&g[v]<0))continue;
                    rev[v]=rev[p]+1;q[last++]=v;
                 }
              }
              for(int p:coords)if(owner[p]<i&&d.dist[p]>=0&&d.dist[p]+2<=d.dist[dst]){
                 int best=d.dist[dst];
                 for(int k=0;k<4;++k){
                    int q=ray[p][k][1];
                    if(q>=0&&rev[q]>=0)best=min(best,d.dist[p]+1+rev[q]);
                 }
                 const int score=d.dist[dst]-best;
                 if(score>0){benefits[p][i]+=score;++st.valued;}
              }
           }
        }
        for(int p:coords)partial_sum(benefits[p].begin(),benefits[p].end(),benefits[p].begin());
        sort(coords.begin(),coords.end(),[&](int x,int y){return benefits[x].back()>benefits[y].back();});
        int bgain=0,begin=0,end=-1;
        vector<Packet> best;
        for(int p:coords){
           if(Clock::now()>=stop||benefits[p].back()<=bgain)break;
           const int l=owner[p];
           vector<int> tail;
           for(int j=l+1;j<n;++j)if(g0[a[j].nodes[0]]==g0[p]&&a[j].nodes.size()<8&&benefits[p][j]>0)tail.push_back(j);
           tail.push_back(n);
           for(int r:tail){
              if(Clock::now()>=stop)break;
              const int pred=benefits[p][r];
              if(pred<=bgain)continue;
              auto order=a; // no write to surviving plan until exact replay passes
              auto& initial=order[l].nodes;
              initial.erase(find(initial.begin(),initial.end(),p));
              if(r==n)order.push_back({{p},{}});
              else{
                 auto& v=order[r].nodes;int sel=0,cost=INT_MAX;
                 auto distance=[&](int a,int b){return abs(a/this->n-b/this->n)+abs(a%this->n-b%this->n);};
                 for(int q=0;q<=int(v.size());++q){
                    int u=q>0?v[q-1]:-1,w=q<int(v.size())?v[q]:homes[g0[p]];
                    int d1=distance(p,w)+(u<0?0:distance(u,p)-distance(u,w));
                    if(d1<cost)cost=d1,sel=q;
                 }
                 v.insert(v.begin()+sel,p);
              }
              auto g=before[l];const int end_orig=min(n-1,r);
              int prev=0,next=0;bool ok=true;
              vector<Move> proof;
              ++st.tried;
              for(int q=l;q<=r;++q){
                 if(q<n)prev+=a[q].moves.size();
                 auto& u=order[q];u.moves.clear();
                 if(!packet_path(u.nodes,g,u.moves)){ok=false;break;}
                 next+=u.moves.size();proof.insert(proof.end(),u.moves.begin(),u.moves.end());
              }
              if(!ok||prev-next<=bgain)continue;
              if(!boundary_ok(before[l],before[end_orig+1],proof))abort();
              best=move(order);bgain=prev-next;begin=l;end=r;
           }
        }
        if(best.empty())break;
        st.gain+=bgain;++st.wins;
        best.erase(remove_if(best.begin(),best.end(),[](const Packet& q){return q.nodes.empty();}),best.end());
        a=move(best);
     }
     vector<Move> out;
     for(const auto& u:a)out.insert(out.end(),u.moves.begin(),u.moves.end());
     assert(out.size()<=org.size());
     return out;
  }
