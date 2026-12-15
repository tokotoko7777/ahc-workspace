  // State (picked A, picked B). The ordered stacks are identical for every
  // history arriving at one such state, so independent legs compose exactly.
  Window interleaved(const Sheet& before,const Sheet& after,const vector<Unit>& unit,
                     int l,int r,int old,int more,Clock::time_point end,Stats& st)const{
     const auto &a=unit[l].nodes,&b=unit[r].nodes;
     const int ca=g0[a[0]],cb=g0[b[0]];
     const int m=a.size(),n=b.size(),ha=homes[ca],hb=homes[cb];
     if(ca==cb||m+n<3)return {};
     const auto ar=patch_map();
     Levels ground{};
     for(int p=0;p<s;++p)ground[p]=before[p]>=0;
     int dp[10][10];int8_t prev[10][10];
     for(int i=0;i<10;++i)fill(dp[i],dp[i]+10,33000);
     dp[0][0]=0;
     const auto state=[&](int u,int v){
        auto g=ground;
        for(int i=0;i<min(m,u);++i)g[a[i]]=0;
        for(int i=0;i<min(n,v);++i)g[b[i]]=0;
        return g;
     };
     st.interleave_trials++;
     for(int u=0;u<=m+1;++u)for(int v=0;v<=n+1;++v){
        if(Clock::now()>=end)return {};
        const int base=dp[u][v];if(base>=old-more)continue;
        if(u==m+1&&v==n+1)break;
        auto g=state(u,v);
        auto update=[&](int k,bool isA,int j,int &cost){
           if(k>=((isA?m:n)+1))return;
           if(k==0){
              if(base<cost){cost=base;prev[u+isA][v+!isA]=isA;}
              return;
           }
           auto aug=g;
           const auto &side=isA?a:b,&other=isA?b:a;
           if(j>0&&j<=int(other.size()))aug[other[j-1]]+=j;
           const int home=isA?ha:hb;
           const int q=k<int(side.size())?side[k]:home;
           auto reach=tower_reach(side[k-1],home,q,k,aug,ar);
           if(reach.dist[q]>=0&&base+reach.dist[q]<cost){
              cost=base+reach.dist[q];prev[u+isA][v+!isA]=isA;
           }
        };
        if(u<=m)update(u,true,v,dp[u+1][v]);
        if(v<=n)update(v,false,u,dp[u][v+1]);
     }
     if(dp[m+1][n+1]>=old-more)return {};
     ++st.interleave_relaxed;
     vector<int> way;
     for(int u=m+1,v=n+1;u||v;){
        const bool w=prev[u][v];
        way.push_back(w);u-=w;v-=!w;
     }
     reverse(way.begin(),way.end());
     vector<Move> ops;
     int rides=0;
     for(int u=0,v=0,j=0;j<int(way.size());++j){
        auto base=state(u,v);
        const bool go=way[j];
        const int l0=go?u:v,other=go?v:u;
        if(go)++u;else ++v;
        if(l0==0)continue;
        const auto &nodes=go?a:b,&other_nodes=go?b:a;
        const int h=go?ha:hb;
        int parked=-1;
        if(other>0&&other<=int(other_nodes.size()))parked=other_nodes[other-1],base[parked]+=other;
        const int src=nodes[l0-1],q=l0<int(nodes.size())?nodes[l0]:h;
        auto rr=tower_reach(src,h,q,l0,base,ar);
        assert(rr.dist[q]>=0);
        int oldn=ops.size();
        ops.resize(oldn+rr.dist[q]);
        for(int p=q,k=int(ops.size())-1;p!=src;p=rr.pre[p],--k){
           int v0=rr.pre[p];
           ops[k]={short(v0),base[v0],rr.dir[p],rr.len[p]};
           rides+=v0==parked&&ops[k].z>=3;
        }
     }
     assert(int(ops.size())==dp[m+1][n+1]);
     if(!rides)return {};
     const int ops_cost=ops.size();
     auto g=before;
     Route removed=a;removed.insert(removed.end(),b.begin(),b.end());
     for(int p:removed)g[p]=-1;
     vector<Unit> out{{removed,move(ops),true,0}};
     int total=ops_cost;
     for(int j=l+1;j<r;++j){
        Unit x{unit[j].nodes,{}};
        if(!packet_path(x.nodes,g,x.ops))return {};
        total+=x.ops.size();out.push_back(move(x));
     }
     if(old-total<=more)return {};
     vector<Move> check;for(auto& z:out)check.insert(check.end(),z.ops.begin(),z.ops.end());
     if(!boundary_ok(before,after,check))abort();
     st.interleave_rides+=rides;
     return {move(out),old-total,0,5};
  }
