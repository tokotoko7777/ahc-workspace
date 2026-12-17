#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
// Independent replay from the exact statement, not the controller's BFS,
// visibility, posterior or plan routines.
int main(int argc,char** argv) {
    if(argc!=3)return 2;
    ifstream in(argv[1]),out(argv[2]);
    int n,ty,tx;assert(in>>n>>ty>>tx);
    int W=n+2, sz=W*W;
    const auto at=[&](int y,int x){return (y+1)*W+x+1;};
    const int S=at(0,n/2),T=at(ty,tx);
    vector<int> delta{-W,W,-1,1},todo(sz);
    vector<int> grid(sz,3),seen(sz,1),goal_order,dist(sz);
    for(int y=0;y<n;++y){
      string row;assert(in>>row);assert(int(row.size())==n);
      for(int x=0;x<n;++x){grid[at(y,x)]=row[x]=='T';seen[at(y,x)]=0;}
    }
    int y,x;
    while(in>>y>>x){assert(0<=y&&y<n&&0<=x&&x<n);goal_order.push_back(at(y,x));}
    assert(int(goal_order.size())==n*n-1);
    auto check=goal_order;ranges::sort(check);
    assert(adjacent_find(check.begin(),check.end())==check.end());
    int pos=S, target=-1, draws=0,moves=0,trees=0,live=0;
    const bool trace=bool(getenv("AHC054_REPLAY_METRICS"));
    vector<pair<int,int>> edges;
    int goal_reveal=-1,old_draw=-1,longest_run=0;
    int reverses=0,prev_pos=-1;
    bool autozero=false;
    seen[S]=1;
    auto flood=[&](int root,bool physical){
      ranges::fill(dist,-1);dist[root]=0;todo[0]=root;int back=1;
      for(int front=0;front<back;++front){
        const int v=todo[front];
        for(int dv:delta){const int u=v+dv;
          if(dist[u]<0&&(!grid[u]||(!physical&&!seen[u]))){
            todo[back++]=u;dist[u]=dist[v]+1;
          }
        }
      }
    };
    auto protocol_error=[&](const char* why){cerr<<"Invalid replay at turn "<<moves<<": "<<why<<'\n';exit(1);};
    const bool protocol=bool(getenv("AHC054_REPLAY_PROTOCOL"));
    int spine_distance=-1,flow_changes=0;
    while(pos!=T){
      int count=0;
      if(!autozero) {
        string line;
        if(!getline(out,line))protocol_error("missing command");
        istringstream linein(line);
        if(!(linein>>count)||count < -1||count>n*n)protocol_error("bad command size");
        if(count<0){autozero=true;count=0;}else ++live;
        for(int k=0;k<count;++k){
          if(!(linein>>y>>x)||y<0||y>=n||x<0||x>=n)protocol_error("bad coordinate");
          int u=at(y,x);
          if(grid[u]||seen[u]||u==T)protocol_error("illegal obstruction");
          grid[u]=2;++trees;
        }
        string extra;if(linein>>extra)protocol_error("extra token");
        if(count){auto tentative=dist;flood(S,true);if(dist[T]<0)protocol_error("blocked true flower path");spine_distance=dist[T];dist.swap(tentative);}
      }
      bool wall=false;
      vector<pair<int,int>> changed;
      for(int dv:delta) for(int u=pos+dv;grid[u]!=3;u+=dv){
        if(!seen[u]){seen[u]=1;wall|=grid[u]!=0;if(protocol)changed.push_back({u,grid[u]!=0?2:1});}
        if(grid[u])break;
      }
      if(protocol) {
        auto dump=[&](int v){return (v/W-1)*n+v%W-1;};
        cerr<<"P "<<moves<<' '<<dump(pos);
        for(auto [u,k]:changed)cerr<<' '<<dump(u)<<':'<<k;
        cerr<<'\n';
      }
      if(seen[T]){
        if(goal_reveal<0)goal_reveal=moves;
        if(target!=T||wall){target=T;flood(T,false);}
      } else {
        if(target!=-1&&wall)flood(target,false);
        if(target==-1||seen[target]||dist[pos]<0){
          flood(pos,false);target=-1;
          for(;draws<int(goal_order.size());) {
            int v=goal_order[draws++];
            if(!seen[v]&&dist[v]>=0){target=v;break;}
          }
          if(target<0)protocol_error("no tentative targets");
          flood(target,false);++flow_changes;
          if(old_draw>=0)longest_run=max(longest_run,moves-old_draw);
          old_draw=moves;
        }
      }
      int choice=-1,best=INT_MAX;
      for(int dv:delta){int u=pos+dv;if(dist[u]>=0&&dist[u]<best){choice=u;best=dist[u];}}
      if(choice<0||grid[choice]||best>=dist[pos])protocol_error("bad official step");
      if(trace)edges.emplace_back(min(pos,choice),max(pos,choice));
      reverses+=prev_pos==choice;prev_pos=pos;
      pos=choice;
      // At least one new cell is revealed or distance to a fixed target falls
      // each non-drawing step. This generous guard stops malformed runaway logs.
      if(++moves>(n*n+1)*(n*n+1))protocol_error("turn cap");
    }
    string extra;if(out>>extra)protocol_error("commands after finish");
    flood(S,true);
    assert(dist[T]>=0);
    assert(spine_distance<0||spine_distance==dist[T]);
    if(trace){
      set<pair<int,int>> spine;
      vector<int> start_dist=dist;
      flood(T,true);
      const int path=dist[S];
      for(int y=0;y<n;++y)for(int x=0;x<n;++x){
        const int v=at(y,x);
        if(start_dist[v]<0||dist[v]<0||start_dist[v]+dist[v]!=path)continue;
        for(int dv:delta){
          const int u=v+dv;
          if(u>v&&start_dist[u]>=0&&dist[u]>=0&&start_dist[u]+dist[u]==path)spine.emplace(v,u);
        }
      }
      map<pair<int,int>,int> histogram;
      int max_spine=0,spine_steps=0;
      for(auto key:edges){
        int& z=histogram[key];++z;
        if(spine.contains(key)){++spine_steps;max_spine=max(max_spine,z);}
      }
      cerr<<"D "<<goal_reveal<<' '<<spine_steps<<' '<<max_spine<<' '<<histogram.size()<<' '<<longest_run<<' '<<reverses<<'\n';
      dist.swap(start_dist);
    }
    cout<<moves<<' ' <<trees<<' '<<dist[T]<<' '<<live<<' '<<flow_changes<<'\n';
}
