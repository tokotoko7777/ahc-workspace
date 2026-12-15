#define main project_entry
#include "candidate.cpp"
#undef main

int literal(const Problem& p,int c,const vector<int>& group){
  // 0-1 shortest paths. No metric arcs: actual cell-by-cell signed
  // cost, and zero-cost pickup and choosing the next caravan's source.
  const int m=group.size(),q=1<<m,n=p.s;
  const int home=p.homes[c];
  const int INF=1<<25,K=CAP+1;
  vector<int> idx(n,-1);
  for(int i=0;i<m;++i)idx[group[i]]=i;
  vector<int>d(q*(n+1)*K,INF);
  deque<array<int,3>> todo;
  const auto rank=[&](int o,int v,int k){return (o*(n+1)+v)*K+k;};
  auto add=[&](int o,int v,int k,int value,bool step){
    if(value>=d[rank(o,v,k)])return;
    d[rank(o,v,k)]=value;
    if(step)todo.push_back({o,v,k});else todo.push_front({o,v,k});
  };
  add(0,n,0,0,false);
  while(!todo.empty()){
    auto [mask,at,k]=todo.front();todo.pop_front();
    const int cost=d[rank(mask,at,k)];
    if(at==n){
      for(int i=0;i<m;++i)if(!(mask>>i&1))add(mask|(1<<i),group[i],1,cost,false);
      continue;
    }
    const auto support=[&](int pos){
      return p.g0[pos]>=0&&(idx[pos]<0||!(mask>>idx[pos]&1));
    };
    if(support(at)&&idx[at]>=0&&k<CAP)add(mask|(1<<idx[at]),at,k+1,cost,false);
    for(int z=0;z<4;++z)for(int stride=1;stride<=1+int(support(at));++stride){
      int b=p.ray[at][z][stride-1];if(b<0)break;
      if(k+int(support(b))>8)continue;
      if(b==home)add(mask,n,0,cost+1,true);
      else add(mask,b,k,cost+1,true);
    }
  }
  return d[rank(q-1,n,0)];
}

void tiny(Problem& p,int n,int k,const vector<string>& f){
  p.n=n;p.s=n*n;p.K=k;p.g0.fill(-1);p.homes.fill(-1);
  constexpr int y[]={-1,1,0,0},x[]={0,0,-1,1};
  for(int i=0;i<p.s;++i){
    auto q=f[i/n][i%n];
    if(q>='a'&&q<'a'+k)p.g0[i]=q-'a';
    if(q>='A'&&q<'A'+k)p.homes[q-'A']=i;
    for(int j=0;j<4;++j){
      p.ray[i][j].fill(-1);
      if(q=='#')continue;
      for(int d=1;d<=2;++d){
        int a=i/n+y[j]*d,b=i%n+x[j]*d;
        if(a<0||b<0||a>=n||b>=n||f[a][b]=='#')break;
        p.ray[i][j][d-1]=a*n+b;
      }
    }
  }
  for(int j=0;j<k;++j)p.d0[j]=p.search(p.homes[j],p.homes[j],p.g0,false).dist;
}
int main(){
  std::mt19937 r(723179);
  for(int z=0;z<420;++z){
    int n=4+r()%2,m=1+r()%6;
    vector<string> f(n,string(n,'.'));
    vector<int> place(n*n);iota(place.begin(),place.end(),0);shuffle(place.begin(),place.end(),r);
    f[place[0]/n][place[0]%n]='A';f[place[1]/n][place[1]%n]='B';
    vector<int> group(place.begin()+2,place.begin()+2+m);
    for(int p:group)f[p/n][p%n]='a';
    for(int j=2+m;j<n*n;++j)if(r()%3==0)f[place[j]/n][place[j]%n]='b';
    for(int j=2+m;j<n*n;++j)if(r()%7==0&&f[place[j]/n][place[j]%n]=='.'){
      auto [a,b]=pair{place[j]/n,place[j]%n};
      f[a][b]='#';
      Problem p;tiny(p,n,2,f);
      bool ok=true;
      for(int q=0;q<n*n;++q)if(f[q/n][q%n]!='#'&&p.d0[0][q]<0)ok=false;
      if(!ok)f[a][b]='.';
    }
    Problem p;tiny(p,n,2,f);
    auto [seq,obj]=p.physical_partition(p.g0,0,group,Clock::now()+chrono::seconds(5));
    assert(obj==literal(p,0,group));
    Problem::Dist t{m,p.homes[0],group,{},{}};
    Stats st;
    auto ans=p.execute(p.g0,0,t,move(seq),st,false,3,r);
    assert(int(ans.size())==obj);
    auto d=p.metric(p.g0,0,group,z%2);
    int brute=UN;
    vector<int> order(m);iota(order.begin(),order.end(),0);
    do{
      int best[8];fill(best,best+m+1,UN);best[0]=0;
      for(int i=0;i<m;++i){
        int path=0;
        for(int j=i;j<m&&j-i<CAP;++j){
          if(j>i)path+=d.d[order[j-1]][order[j]];
          best[j+1]=min(best[j+1],best[i]+path+d.home[order[j]]);
        }
      }
      brute=min(brute,best[m]);
    }while(next_permutation(order.begin(),order.end()));
    assert(Problem::planned_cost(d,Problem::partition_exact(d,CAP))==brute);
  }
  {
    vector<string> f(5,string(5,'.'));
    f[4][4]='A';f[0][0]='B';
    vector<int> path{1,2,3,4,9,8,7,6};
    for(int t:path)f[t/5][t%5]='a';
    Problem p;tiny(p,5,2,f);
    Sheet g=p.g0;vector<Move> ops;
    assert(p.packet_path(path,g,ops));
    f[0][0]='B';f[3][4]=f[4][3]='b';
    tiny(p,5,2,f);g=p.g0;ops.clear();
    assert(!p.packet_path(path,g,ops)); // full height must fit before the pop
  }
  cout<<"directed_metric_bruteforce=420 live_walls_literal=420 full_height_boundary=2\n";
}

