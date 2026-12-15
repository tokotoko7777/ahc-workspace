  using Levels=array<uint8_t,V>;
  Reach tower_reach(int source,int home,int target,int count,const Levels& g,const PatchMap& ar)const{
     Reach r;r.dist.fill(-1);r.dist[source]=0;
     short q[V];q[0]=source;int size=1;
     for(int i=0;i<size;++i){
        int p=q[i];if(p==home&&p!=source)continue;
        const int stride=min(8,1+int(g[p]));
        for(int d=0;d<4;++d)for(int z=0;z<stride;++z){
           const int v=ar[p][d][z];if(v<0)break;
           if(r.dist[v]>=0||g[v]+count>8)continue;
           r.dist[v]=r.dist[p]+1;r.pre[v]=p;r.dir[v]=d;r.len[v]=z+1;
           if(v==target)return r;
           q[size++]=v;
        }
     }
     return r;
  }
  bool tower_path(int src,const Route& nodes,int offset,int count,int home,Levels& g,const PatchMap& ar,
                  vector<Move>& out,Clock::time_point bound)const{
     auto leg=[&](int to){
        if(to==src)return true;
        auto r=tower_reach(src,home,to,count,g,ar);
        if(r.dist[to]<0)return false;
        const int old=out.size();
        out.resize(old+r.dist[to]);
        for(int p=to,j=int(out.size())-1;p!=src;p=r.pre[p],--j){
           int u=r.pre[p];out[j]={short(u),g[u],r.dir[p],r.len[p]};
        }
        src=to;return true;
     };
     for(int i=offset;i<int(nodes.size());++i){
        const int q=nodes[i];
        if(Clock::now()>=bound||g[q]!=1||!leg(q))return false;
        g[q]=0;++count;
     }
     return leg(home);
  }
  Window park_neighbor(const Sheet& before,const Sheet& after,const vector<Unit>& packets,
                       int l,int r,int old,int best_now,Clock::time_point end,Stats& st)const{
     const auto &a=packets[l],&b=packets[r];Window best;
     if(a.nodes.size()<2||a.ops.size()<3)return best;
     const int ha=homes[g0[a.nodes[0]]],hb=homes[g0[b.nodes[0]]];
     if(ha==hb)return best;
     const auto ar=patch_map();
     Levels g{};for(int p=0;p<s;++p)g[p]=before[p]>=0;
     bitset<V> member;for(int q:b.nodes)member[q]=true;
     int picked=0;vector<Move> prefix;
     for(int i=0;i<int(a.ops.size())-1;++i){
        if(Clock::now()>=end)break;
        auto m=a.ops[i];
        if(m.k==0&&g[m.p]){
           assert(picked<int(a.nodes.size())&&m.p==a.nodes[picked]);
           ++picked;g[m.p]=0;
        }
        prefix.push_back(m);
        const int p=ar[m.p][m.d][m.z-1];
        if(picked<2||picked+g[p]>=8||p==ha||p==hb||member[p])continue;
        if(i%2!=0&&a.ops.size()>=14)continue;
        // B may borrow this higher tower, but must leave it untouched.
        auto height_g=g;height_g[p]+=picked;
        vector<Move> q;
        const int at=b.nodes[0];height_g[at]=0;
        ++st.park_tried;
        if(!tower_path(at,b.nodes,1,1,hb,height_g,ar,q,end))continue;
        if(!any_of(q.begin(),q.end(),[&](Move m){return m.p==p&&m.z>=3;}))continue;
        ++st.park_rides;
        if(int(q.size()+prefix.size())>=old-max(best.gain,best_now))continue;
        height_g[p]-=picked;
        auto z=prefix;z.insert(z.end(),q.begin(),q.end());
        if(!tower_path(p,a.nodes,picked,picked,ha,height_g,ar,z,end))continue;
        Sheet residue=before;for(int p:a.nodes)residue[p]=-1;for(int p:b.nodes)residue[p]=-1;
        Route used=a.nodes;used.insert(used.end(),b.nodes.begin(),b.nodes.end());
        vector<Unit> whole;
        int sum=z.size();
        whole.push_back({move(used),move(z),true,0});
        bool okay=true;
        for(int j=l+1;j<r;++j){
           Unit u{packets[j].nodes,{}};
           if(!packet_path(u.nodes,residue,u.ops)){okay=false;break;}
           sum+=u.ops.size();whole.push_back(move(u));
        }
        if(!okay||old-sum<=max(best.gain,best_now))continue;
        vector<Move> out;
        for(const auto& x:whole)out.insert(out.end(),x.ops.begin(),x.ops.end());
        if(!boundary_ok(before,after,out))abort();
        best={move(whole),old-sum,0,4};
     }
     return best;
  }
