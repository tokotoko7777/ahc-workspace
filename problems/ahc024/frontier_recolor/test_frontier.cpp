#define AHC024_NO_MAIN
#include "frontier.cpp"

int main(){
  {
    Board b{3,3,{0,1,0,1,1,1,0,0,0}};
    Topology t(b,1);
    assert(t.valid(b));
    LocalBoard s(b,t);
    assert(s.edit(s.index(1,1),0)==EditResult::disconnected);
    assert(s.stats.bfs==1 && s.board().v==b.v);
  }
  {
    Board b{1,3,{1,1,2}};
    Topology t(b,2);
    LocalBoard s(b,t);
    assert(s.edit(s.index(0,1),0)==EditResult::lost_contact);
  }
  {
    Board b{3,3,{1,1,1,1,2,1,1,1,1}};
    Topology t(b,2);
    LocalBoard s(b,t);
    assert(s.edit(s.index(0,1),2)==EditResult::new_contact);
  }
  mt19937 rng(0x24de0095);
  long long count=0,changes=0,checks=0,cert=0,visits=0;
  array<long long,7> results{};
  long long old_us=0,new_us=0;
  for(int rep=0;rep<48;++rep){
    const int h=10+rng()%15,w=10+rng()%15,m=5+rng()%16;
    Board b{h,w,vector<int>(h*w)};
    vector<int> order(h*w);
    iota(order.begin(),order.end(),0);
    shuffle(order.begin(),order.end(),rng);
    queue<int> q;
    for(int j=0;j<m;++j)b.v[order[j]]=j+1,q.push(order[j]);
    const int dy[4]={-1,0,1,0},dx[4]={0,1,0,-1};
    while(!q.empty()){
      int p=q.front();q.pop();
      int offset=rng()%4;
      for(int j=0;j<4;++j){
        int k=(j+offset)%4,y=p/w+dy[k],x=p%w+dx[k];
        if(y<0||y>=h||x<0||x>=w||b.v[y*w+x])continue;
        b.v[y*w+x]=b.v[p];q.push(y*w+x);
      }
    }
    Topology t(b,m);
    assert(t.valid(b));
    b=with_margin(b,max(h,w)+2);
    assert(t.valid(b));
    struct Draw {int y,x,dir,col;};
    vector<Draw> work;
    vector<char> result_old,result_fast;
    for(int k=0;k<1800;++k)
      work.push_back({int(rng()%b.h),int(rng()%b.w),int(rng()%4),
                      rng()%7? -1 : int(rng()%(m+1))});
    Board slow=b;
    auto dt=Clock::now();
    for(auto [y,x,dir,id]:work){
      auto &from=slow.v[y*b.w+x];
      int to=id<0?slow.get(y+dy[dir],x+dx[dir]):id;
      if(from==to){result_old.push_back(0);continue;}
      auto old=from;from=to;
      bool valid=t.valid(slow);
      if(!valid)from=old;
      result_old.push_back(valid);
      checks++;
    }
    old_us+=chrono::duration_cast<chrono::microseconds>(Clock::now()-dt).count();
    LocalBoard s(b,t);
    dt=Clock::now();
    const int off[4]={-s.stride,1,s.stride,-1};
    for(auto [y,x,dir,id]:work){
      int p=s.index(y,x),to=id<0?s.grid[p+off[dir]]:id;
      result_fast.push_back(s.edit(p,to)==EditResult::accept);
    }
    new_us+=chrono::duration_cast<chrono::microseconds>(Clock::now()-dt).count();
    assert(result_old==result_fast);
    assert(s.board().v==slow.v && s.occupied==slow.colored() && t.valid(slow));
    auto ref=LocalBoard(slow,t);
    assert(ref.area==s.area && ref.pair_count==s.pair_count);
    count+=work.size();changes+=s.stats.result[0];
    cert+=s.stats.ring_certificates;visits+=s.stats.bfs;
    for(int j=0;j<7;++j)results[j]+=s.stats.result[j];
  }
  cout<<"Exact same trace, final board, area and edge counts across "<<count
      <<" proposals ("<<checks<<" nontrivial); accepted "<<changes
      <<", ring "<<cert<<", BFS "<<visits<<".\nReject counters (accept / unchanged / vanish / detached / forbidden / rare / disconnected):";
  for(auto x:results)cout<<' '<<x;
  cout<<"\nFull-check microseconds "<<old_us<<", differential microseconds "<<new_us<<'\n';
}
