struct FictionalReference {
  const Problem& p;
  vector<int> dist,q,nb;
  vector<char> known;
  explicit FictionalReference(const Problem& p):p(p),dist(p.n*p.n),q(p.n*p.n),nb(p.n*p.n*4,-1),known(p.n*p.n) {
    for(int v=0;v<p.n*p.n;++v) {
      const int y=v/p.n,x=v%p.n;
      if(y)nb[4*v]=v-p.n;
      if(y+1<p.n)nb[4*v+1]=v+p.n;
      if(x)nb[4*v+2]=v-1;
      if(x+1<p.n)nb[4*v+3]=v+1;
    }
  }
  void from(int target) {
    ranges::fill(dist,-1);dist[target]=0;q[0]=target;
    int tail=1;
    for(int i=0;i<tail;++i) {
      int v=q[i];
      for(int d=0;d<4;++d) {
        int u=nb[4*v+d];
        if(u>=0&&dist[u]<0&&known[u]!=2) {
          dist[u]=dist[v]+1;q[tail++]=u;
        }
      }
    }
  }
  int evaluate(const vector<char>& open,const vector<int>& order,Clock::time_point deadline) {
    ranges::fill(known,0);known[p.start]=1;
    int pos=p.start,target=-1,at=0;
    for(int step=0;step<60000;++step) {
      if(pos==p.goal)return step;
      if(step%64==0&&Clock::now()>=deadline)return -1;
      bool changed=false;
      for(int d=0;d<4;++d)for(int u=nb[4*pos+d];u>=0;u=nb[4*u+d]) {
        if(open[u])known[u]=1;
        else {changed|=known[u]!=2;known[u]=2;break;}
      }
      if(known[p.goal]) {
        if(changed||target!=p.goal){target=p.goal;from(target);}
      } else {
        if(changed&&target>=0)from(target);
        if(target<0||known[target]||dist[pos]<0) {
          from(pos);
          while(at<int(order.size())&&(known[order[at]]||dist[order[at]]<0))++at;
          if(at==int(order.size()))return -2;
          target=order[at++];from(target);
        }
      }
      int nxt=-1,w=INT_MAX;
      for(int d=0;d<4;++d) {
        int u=nb[4*pos+d];
        if(u>=0&&dist[u]>=0&&dist[u]<w)w=dist[nxt=u];
      }
      if(nxt<0||!open[nxt]||w>=dist[pos])return -2;
      pos=nxt;
    }
    return -1;
  }
};
