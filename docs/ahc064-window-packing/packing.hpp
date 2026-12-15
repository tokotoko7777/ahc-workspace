#pragma once
#include <bits/stdc++.h>
using namespace std;
constexpr int R=10, MAXN=520;
struct Move{int type,i,j,k;};
using Schedule=vector<vector<Move>>;
using Layer=vector<vector<int>>;
struct DAG {
  int n; int px[MAXN][2],nx[MAXN][2],early[MAXN],tail[MAXN],a[MAXN],b[MAXN],root[10],nr=0;
  explicit DAG(const vector<Move>& v):n(v.size()){
    assert(n<=MAXN);int dl[R],sl[R];fill_n(dl,R,-1);fill_n(sl,R,-1);
    for(int p=0;p<n;++p){
      auto m=v[p]; int i=m.i,j=m.j;a[p]=i;b[p]=j;
      px[p][0]=dl[i];px[p][1]=sl[j];
      nx[p][0]=nx[p][1]=-1;early[p]=1;tail[p]=1;
      if(dl[i]>=0)nx[dl[i]][0]=p,early[p]=max(early[p],1+early[dl[i]]);
      if(sl[j]>=0)nx[sl[j]][1]=p,early[p]=max(early[p],1+early[sl[j]]);
      if(early[p]==1)root[nr++]=p;
      dl[i]=sl[j]=p;
    }
    for(int p=n-1;p>=0;--p)for(int r:nx[p])if(r>=0)tail[p]=max(tail[p],1+tail[r]);
  }
  int pack(int mode,Layer* out=nullptr,int cap=INT_MAX) const {
    int left[MAXN]; int ready[R]; fill_n(ready,R,-1);
    for(int p=0;p<n;++p)left[p]=(px[p][0]>=0)+(px[p][1]>=0);
    for(int z=0;z<nr;++z){ int p=root[z]; ready[a[p]]=p; }
    if(out)out->clear();
    int turn=0,done=0,ids[R],weight[R],prev[R],picked[R];
    while(done<n){
      if(++turn>=cap&&!out)return cap;
      int nr=0,wmax=-1,best=-1;
      for(int i=0;i<R;++i)if(ready[i]>=0){
        int p=ready[i], j=b[p], vv=1;
        if(mode==1)vv+=tail[p]*tail[p];
        if(mode==2)vv+=tail[p];
        if(mode==3)vv+=tail[p]*tail[p]*tail[p];
        int from=-1, high=0;
        for(int t=0;t<nr;++t)if(b[ids[t]]<j&&weight[t]>high)high=weight[t],from=t;
        ids[nr]=p;weight[nr]=vv+high;prev[nr]=from;
        if(weight[nr]>wmax)wmax=weight[nr],best=nr;
        ++nr;
      }
      assert(best!=-1);
      int cnt=0;for(int t=best;t>=0;t=prev[t])picked[cnt++]=ids[t];
      done+=cnt;
      for(int k=0;k<cnt;++k)ready[a[picked[k]]]=-1;
      if(out)out->emplace_back(picked,picked+cnt),reverse(out->back().begin(),out->back().end());
      for(int k=0;k<cnt;++k)for(int r:nx[picked[k]])if(r>=0&&--left[r]==0)ready[a[r]]=r;
    }
    return turn;
  }
  int paired(Layer* out=nullptr,int cap=INT_MAX)const{
    int v1=pack(0,nullptr,cap),v2=pack(1,nullptr,min(cap,v1));
    if(out)pack(v2<v1,out);
    return min(v1,v2);
  }
  int plain_lb()const {
    int x=0, ct[R][R]{};
    for(int p=0;p<n;++p)ct[a[p]][R-1-b[p]]++,x=max(x,early[p]);
    return max(x,width(ct));
  }
  static int width(const int (&ct)[R][R]){
    int f[R+1]{};
    for(int i=0;i<R;++i)for(int j=0;j<R;++j)
      f[j+1]=max(f[j],f[j+1])+ct[i][j];
    return f[R];
  }
  // Endpoints both inclusive. Sort departure up and siding down; computing
  // the LNIS as a maximum-count down/right path also includes multiplicity.
  bool feasible_window_bound(int H)const{
    if(H<=0)return n==0;
    vector<vector<int>> at(H+1);
    for(int p=0;p<n;++p){
      int l=H-tail[p]+1;
      if(early[p]>l)return false;
      at[l].push_back(p);
    }
    for(int s=1;s<=H;++s){
      int grid[R][R]{};
      for(int t=s;t<=H;++t){
        for(int p:at[t])if(early[p]>=s)++grid[a[p]][R-1-b[p]];
        if(width(grid)>t-s+1)return false;
      }
    }
    return true;
  }
  int window_lb(int hi)const{
    int lo=plain_lb();
    while(lo<hi){
      int t=(lo+hi)/2;
      if(feasible_window_bound(t))hi=t;else lo=t+1;
    }
    return lo;
  }
};
struct LocalExact {
  using U=uint64_t;
  int n, limit, visited=0, H;
  bool cutoff=false;
  U all,pre[64]{},block[64]{},force[64]{};
  int early[64]{},last[64]{};
  unordered_map<U,int> fail; vector<U> ans;
  LocalExact(const DAG& d,const vector<int>& ids,int horizon,int budget)
      :n(ids.size()),limit(budget),H(horizon){
    assert(n<=63);
    int idx[MAXN];fill_n(idx,d.n,-1);
    all=(1ULL<<n)-1;
    for(int q=0;q<n;++q)idx[ids[q]]=q;
    for(int q=0;q<n;++q){
      int p=ids[q];early[q]=1; last[q]=H;
      for(int v:d.px[p])if(v>=0&&idx[v]>=0){
        assert(idx[v]<q);pre[q]|=1ULL<<idx[v];early[q]=max(early[q],1+early[idx[v]]);
      }
      for(int s=0;s<n;++s)if(s!=q&&(d.a[p]-d.a[ids[s]])*(d.b[p]-d.b[ids[s]])<=0)block[q]|=1ULL<<s;
    }
    for(int q=n-1;q>=0;--q){
      for(int v:d.nx[ids[q]])if(v>=0&&idx[v]>=0)last[q]=min(last[q],last[idx[v]]-1);
      if(last[q]>0)force[last[q]]|=1ULL<<q;
    }
    for(int t=1;t<=H;++t)force[t]|=force[t-1];
  }
  bool dfs(U todo,int t){
    if(!todo)return true;
    if(t>H)return false;
    if(++visited>limit){cutoff=true;return false;}
    if(auto it=fail.find(todo);it!=fail.end()&&it->second<=t)return false;
    U rdy=0, compulsory=force[t]&todo;
    for(U u=todo;u;u&=u-1){int i=countr_zero(u);if(!(pre[i]&todo))rdy|=1ULL<<i;}
    if(compulsory&~rdy)return false;
    U selectable=rdy&~compulsory;
    for(U u=compulsory;u;u&=u-1){
      int i=countr_zero(u);
      if(block[i]&compulsory)return false;
      selectable&=~block[i];
    }
    pair<int,U> order[1024];int nn=0;
    for(U sub=selectable;;sub=(sub-1)&selectable){
      U s=sub|compulsory,covered=s;int key=0; bool independent=true;
      for(U u=s;u;u&=u-1){
        int i=countr_zero(u);
        if(block[i]&s){independent=false;break;}
        covered|=block[i]; key+=1+(H+1-last[i])*(H+1-last[i]);
      }
      if(independent&&s&&(covered&selectable)==selectable)order[nn++]={key,s};
      if(!sub)break;
    }
    sort(order,order+nn,greater<>());
    for(int z=0;z<nn;++z){
      const U s=order[z].second;
      if(dfs(todo^s,t+1)){ans.push_back(s);return true;}
      if(cutoff)return false;
    }
    auto [it,ins]=fail.emplace(todo,t);if(!ins)it->second=min(it->second,t);
    return false;
  }
  bool solve(const DAG& d,const vector<int>& ids){
    for(int q=0;q<n;++q)if(early[q]>last[q])return false;
    // Necessary contention witness for every interval of forced operations.
    for(int a=1;a<=H;++a){
      int grid[R][R]{};
      for(int b=a;b<=H;++b){
        U u=force[b]^force[b-1];
        for(;u;u&=u-1){
          int z=countr_zero(u),p=ids[z];
          if(early[z]>=a)++grid[d.a[p]][R-1-d.b[p]];
        }
        if(DAG::width(grid)>b-a+1)return false;
      }
    }
    return dfs(all,1);
  }
};
struct PackLog {int query=0,passed=0,nodes=0,cutoff=0,saves=0;};
Layer repair(const DAG& d,Layer s,int maxqueries,int budget,PackLog& log,
             chrono::steady_clock::time_point stop=chrono::steady_clock::time_point::max()){
  // Extract the old turns [start,start+span), fix everything outside.
  // Sorting ids gives the topological order defining the local DAG.
  for(int span:{7,10,5,13}){
    if(int(s.size())<span)continue;
    for(int z=0;z+span<=int(s.size());++z){
      if(log.query>=maxqueries||chrono::steady_clock::now()>=stop)return s;
      vector<int> ids;
      for(int t=z;t<z+span;++t)ids.insert(ids.end(),s[t].begin(),s[t].end());
      if(ids.size()>55)continue;
      sort(ids.begin(),ids.end());++log.query;
      LocalExact ex(d,ids,span-1,budget);
      bool ok=ex.solve(d,ids);
      log.nodes+=ex.visited;log.cutoff+=ex.cutoff;log.passed+=(ex.visited>0);
      if(!ok)continue;
      Layer q;
      for(auto u:ex.ans|views::reverse){
        q.emplace_back();
        for(;u;u&=u-1)q.back().push_back(ids[countr_zero(u)]);
        sort(q.back().begin(),q.back().end(),[&](int a,int b){return d.a[a]<d.a[b];});
      }
      assert(q.size()<size_t(span));
      log.saves+=span-int(q.size());
      s.erase(s.begin()+z,s.begin()+z+span);
      s.insert(s.begin()+z,q.begin(),q.end());
      z=max(-1,z-3);
    }
  }
  return s;
}
Schedule schedule(const vector<Move>& v,const Layer& ids){
  Schedule s;
  for(auto& vv:ids){
    s.emplace_back();
    for(int p:vv)s.back().push_back(v[p]);
  }
  return s;
}
