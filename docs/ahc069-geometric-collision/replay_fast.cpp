#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using W=__uint128_t;
long long fee(int v,int p,int l){
    const W x=W(64)*v*v*p;
    uint64_t low=0,hi=1ULL<<37;
    while(low+1<hi){
      auto m=(low+hi)>>1;
      if(W(m)*m<=x)low=m;else hi=m;
    }
    return (low+l)/(2*l);
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==2);
    ifstream in(argv[1]);int n,m;string r;assert(in>>n>>m>>r);
    auto point=r.find('.');int milli=stoi(r.substr(point+1));
    for(size_t j=r.size()-point-1;j<3;++j)milli*=10;
    vector<int> board(n*n,-1);
    for(int i=0;i<n;++i){string a;in>>a;for(int j=0;j<n;++j)if(a[j]=='#')board[i*n+j]=-2;}
    struct Row{int s,t,p,v,worst=0;vector<int> c;};
    vector<Row> a(m);
    for(int i=0;i<m;++i){int id;in>>id>>a[i].s>>a[i].t>>a[i].p>>a[i].v;assert(id==i);}
    const int shift[4]={-n,n,-1,1};
    vector<vector<int>> adj(n*n);
    for(int u=0;u<n*n;++u)for(int d=0;d<4;++d){
       if((d==0&&u<n)||(d==1&&u+n>=n*n)||(d==2&&u%n==0)||(d==3&&u%n+1==n))continue;
       adj[u].push_back(u+shift[d]);
    }
    auto read=[&](int k){
       vector<int> r;int x,y;
       for(int j=0;j<a[k].p;++j){assert(cin>>x>>y);assert(0<=x&&x<n&&0<=y&&y<n);r.push_back(x*n+y);}
       return r;
    };
    array<int,2500> visit{},part{};
    int epoch=0;
    auto set=[&](int id,vector<int> r){
       ++epoch;vector<int> q{r.front()};visit[r.front()]=epoch;
       int perimeter=0;
       for(int u:r){assert(board[u]==-1);board[u]=id;part[u]=epoch;}
       for(size_t l=0;l<q.size();++l){
          int p=q[l];perimeter+=4;
          for(int v:adj[p])if(part[v]==epoch){--perimeter;if(visit[v]!=epoch)visit[v]=epoch,q.push_back(v);}
       }
       assert(q.size()==r.size()&&perimeter>0);
       a[id].worst=max(a[id].worst,perimeter);
       a[id].c=move(r);
    };
    priority_queue<pair<int,int>,vector<pair<int,int>>,greater<>> ends;
    long long rev=0;int moved=0,accepted=0;
    for(int i=0;i<m;++i){
       while(!ends.empty()&&ends.top().first<a[i].s){
          int j=ends.top().second;ends.pop();
          for(int u:a[j].c)board[u]=-1;
          a[j].c.clear();
          rev+=fee(a[j].v,a[j].p,a[j].worst);
       }
       vector<pair<int,vector<int>>> mv;int k,j;
       assert(cin>>k&&0<=k&&k<=int(ends.size()));
       vector<char> used(m);
       for(int z=0;z<k;++z){
          assert(cin>>j&&0<=j&&j<i&&!a[j].c.empty()&&!used[j]);used[j]=true;
          mv.emplace_back(j,read(j));
       }
       for(auto& [id,v]:mv)for(int u:a[id].c)board[u]=-1;
       for(auto& [id,v]:mv){
          set(id,move(v));rev-=max(1LL,(1LL*a[id].v*milli+500)/1000);++moved;
       }
       string answer;assert(cin>>answer&&(answer=="Yes"||answer=="No"));
       if(answer=="Yes"){set(i,read(i));++accepted;ends.push({a[i].t,i});}
    }
    string end;assert(!(cin>>end));
    while(!ends.empty()){int i=ends.top().second;ends.pop();rev+=fee(a[i].v,a[i].p,a[i].worst);}
    cout<<max(0LL,rev)<<' '<<moved<<' '<<accepted<<'\n';
}
