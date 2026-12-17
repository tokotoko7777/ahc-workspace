  vector<char> after_rays(int pos,const vector<char>& old,const vector<char>& a) const {
    auto buf=old;
    const int y0=pos/n,x0=pos%n;
    constexpr int dy[]={-1,1,0,0},dx[]={0,0,-1,1};
    for(int d=0;d<4;++d)
      for(int y=y0+dy[d],x=x0+dx[d];0<=y&&y<n&&0<=x&&x<n;y+=dy[d],x+=dx[d]){
        int u=y*n+x;buf[u]=a[u]?1:2;
        if(!a[u])break;
      }
    return buf;
  }
  struct Projection {
    vector<char> visible;
    array<vector<int>,4> by_dir;
  };
  Projection project(int pos,const vector<char>& visible,const vector<int>& before) {
    // before.empty() means unrestricted or uninitialised, not zero support.
    Projection ans;
    ans.visible=after_rays(pos,visible,plan);
    if(ans.visible[p.goal]==1)return ans;
    int reach=public_bfs.run(pos,ans.visible);
    const bool refill=before.empty()||any_of(before.begin(),before.end(),[&](int u){
      return ans.visible[u]||public_bfs.tag[u]!=public_bfs.stamp;
    });
    const auto add=[&](int u) {
      const int edge=public_bfs.first[u];
      auto it=find(p.adj[pos].begin(),p.adj[pos].end(),edge);
      assert(it!=p.adj[pos].end() && plan[edge]);
      ans.by_dir[it-p.adj[pos].begin()].push_back(u);
    };
    if(refill){
      for(int i=1;i<reach;++i){
        int u=public_bfs.queue[i];
        if(!ans.visible[u])add(u);
      }
    }else for(int u:before)add(u);
    return ans;
  }
  int horizon(int pos,const vector<char>& known,const vector<int>& before,int depth,int& nodes,
              Clock::time_point until){
    const int r=goal_ray(pos,plan);
    if(r)return r;
    if(depth<=0 || nodes<=0 || actual_goal_dist[pos]>depth+n-1 || Clock::now()>=until)return INF;
    --nodes;
    auto projected=project(pos,known,before);
    array<int,4> order{0,1,2,3};
    const int count=p.adj[pos].size();
    sort(order.begin(),order.begin()+count,[&](int a,int b){
      return actual_goal_dist[p.adj[pos][a]]>actual_goal_dist[p.adj[pos][b]];
    });
    int U=0;
    for(int i=0;i<count;++i){
      int j=order[i];
      auto& part=projected.by_dir[j];
      if(part.empty())continue;
      int next=p.adj[pos][j];
      int m=horizon(next,projected.visible,part,depth-1,nodes,until);
      if(m==INF)return INF;
      U=max(U,m+1);
    }
    assert(U>0);
    return U;
  }
  void reset_dist() {
    origin.run(p,p.goal,[&](int v){return plan[v];});
    actual_goal_dist=origin.d;
  }
  void update_from_previous(int pos){
    pending.clear();
    if(track_start>=0){
      auto it=find(p.adj[prev_pos].begin(),p.adj[prev_pos].end(),pos);
      assert(it!=p.adj[prev_pos].end());
      pending.swap(prev.by_dir[it-p.adj[prev_pos].begin()]);
      // Keeping every possible destination is exact whenever this is not an
      // initialisation; a conservative reset also cannot remove a true one.
      if(pending.empty())track_start=-1;
    }
    if(actual_goal_dist[pos]>45){track_start=-1;pending.clear();}
  }
  void remember(int pos){
    if(actual_goal_dist[pos]>45){track_start=-1;return;}
    if(track_start<0)track_start=met.turns;
    prev=project(pos,seen,pending);
    prev_pos=pos;
  }
