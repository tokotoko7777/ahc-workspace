#define AHC054_FAST_REPLAY 1
#define AHC054_REPLAY_STATS 1
struct FastFictional {
  static constexpr int CAP=42*42;
  const Problem& p;
  int w,area,start,goal;
  int16_t dist[CAP],q[CAP],blocked[CAP],pad[CAP];
  char known[CAP],open[CAP],ray_done[CAP];
  long long visits=0,ray_visits=0;
  array<int,4> delta;
  explicit FastFictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1} {
    for(int u=0;u<p.n*p.n;++u)pad[u]=(u/p.n+1)*w+(u%p.n+1);
    start=pad[p.start];goal=pad[p.goal];
  }
  void from(int dest,int source=-1) {
    memcpy(dist,blocked,area*sizeof(dist[0]));
    dist[dest]=0;q[0]=dest;
    int tail=1;
    for(int i=0;i<tail;++i) {
      int v=q[i],d=dist[v]+1;
      if(v==source)break;
      if constexpr(AHC054_REPLAY_STATS)++visits;
#define AHC054_FIC(z) if(dist[z]==-1){dist[z]=d;q[tail++]=z;}
      AHC054_FIC(v-w) AHC054_FIC(v+w) AHC054_FIC(v-1) AHC054_FIC(v+1)
#undef AHC054_FIC
    }
  }
  struct MotionTrace {vector<int> seen_at,position,target,cursor;};
  struct Checkpoint {int turn=-1,pos=-1,goal=-1,ptr=-1; vector<char> public_cells;};
  int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline,
               const vector<char>* initial=nullptr,int initial_pos=-1,int initial_target=-1,
               Checkpoint* snapshot=nullptr,int at_step=-1,bool fast=AHC054_FAST_REPLAY,MotionTrace* trace=nullptr,int cursor=0) {
    fill_n(known,area,3);fill_n(blocked,area,-2);fill_n(open,area,0);
    for(int i=0;i<p.n*p.n;++i){known[pad[i]]=0;blocked[pad[i]]=-1;open[pad[i]]=cells[i];}
    known[start]=1;
    if(fast)fill_n(ray_done,area,0);
    int pos=start,target=-1,at=cursor;
    if(trace){trace->seen_at.assign(area,INT_MAX);trace->seen_at[start]=-1;}
    if(initial){
      pos=pad[initial_pos];target=initial_target>=0?pad[initial_target]:-1;
      for(int i=0;i<p.n*p.n;++i){
        known[pad[i]]=(*initial)[i];
        if((*initial)[i]==2)blocked[pad[i]]=-2;
        if((*initial)[i])assert(cells[i]==((*initial)[i]==1));
      }
      if(target>=0)from(target,fast?pos:-1);
    }
    for(int step=0;step<60000;++step) {
      if(pos==goal)return step;
      if(snapshot&&step==at_step){
        snapshot->turn=step;snapshot->ptr=at;
        for(int i=0;i<p.n*p.n;++i){
          if(pad[i]==pos)snapshot->pos=i;
          if(pad[i]==target)snapshot->goal=i;
          snapshot->public_cells.push_back(known[pad[i]]);
        }
      }
      if(step%64==0&&Clock::now()>=deadline)return -1;
      bool changed=false;
      if(trace){trace->position.push_back(pos);trace->target.push_back(target);trace->cursor.push_back(at);}
      if(!fast||!ray_done[pos]){
        ray_done[pos]=1;
        for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv) {
          if constexpr(AHC054_REPLAY_STATS)++ray_visits;
          if(trace&&trace->seen_at[u]==INT_MAX)trace->seen_at[u]=step;
          if(open[u])known[u]=1;
          else {if(known[u]!=2){changed=true;known[u]=2;blocked[u]=-2;}break;}
        }
      }
      if(known[goal]){
        if(changed||target!=goal){target=goal;from(target,fast?pos:-1);}
      } else {
        if(changed&&target>=0&&(!fast||!known[target]))from(target,fast?pos:-1);
        if(target<0||known[target]||dist[pos]<0) {
          from(pos);
          while(at<int(order.size())&&(known[pad[order[at]]]||dist[pad[order[at]]]<0))++at;
          if(at==int(order.size()))return -2;
          target=pad[order[at++]];from(target,fast?pos:-1);
        }
      }
      int next=-1,d=INT_MAX;
      for(int dv:delta) {
        const int u=pos+dv;
        if(dist[u]>=0&&dist[u]<d)d=dist[next=u];
      }
      if(next<0||!open[next]||d>=dist[pos])return -2;
      pos=next;
    }
    return -1;
  }
};
