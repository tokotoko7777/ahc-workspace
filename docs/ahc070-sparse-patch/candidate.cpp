#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
#ifndef PATCH_MODE
#define PATCH_MODE 1
#endif
#ifndef RUN_KIND
#define RUN_KIND 2
#endif
#ifndef BUDGET_MS
#define BUDGET_MS 1700
#endif
#ifndef FIXED_WINDOWS
#define FIXED_WINDOWS 0
#endif
#ifndef CHECK_EXACT
#define CHECK_EXACT 0
#endif
#ifndef PATCH_SCHEDULE
#define PATCH_SCHEDULE 0
#endif
#ifndef TARGET_PREFIX
#define TARGET_PREFIX 0
#endif
#ifndef NEUTRAL_PATCH
#define NEUTRAL_PATCH 1
#endif
#ifndef PHASED_PATCH
#define PHASED_PATCH 0
#endif
#ifndef MAX_PROPOSALS
#define MAX_PROPOSALS 10
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=100,S=N*N,M=3,FAR=2*N,MAXK=37;
using Shifts=array<pair<int,int>,M>;
using Moves=array<unsigned char,MAXK>;
using Next=array<array<int,M>,S>;
struct Visit{array<int,S> direction;Shifts shifts;int danger=INT_MAX;};
int attack[S],peso[S][FAR+1];
int md(int p,int q){return abs(p/N-q/N)+abs(p%N-q%N);}
int move(int p,pair<int,int>d){return ((p/N+d.first)%N)*N+(p%N+d.second)%N;}
Next make_next(Shifts shifts){
  Next a;
  for(int p=0;p<S;++p)for(int k=0;k<M;++k)a[p][k]=move(p,shifts[k]);
  return a;
}
struct Field{
  array<short,S> dist,who,q;
  Field(){dist.fill(FAR);who.fill(-1);}
  void add(int source,int t){
    if(!dist[source])return;
    int end=1;q[0]=source;dist[source]=0;who[source]=t;
    for(int i=0;i<end;++i){
      const int u=q[i],x=u%N,v=dist[u]+1;
      auto upd=[&](int w){if(dist[w]>v){dist[w]=v;who[w]=t;q[end++]=w;}};
      if(u>=N)upd(u-N);
      if(u<S-N)upd(u+N);
      if(x)upd(u-1);
      if(x<N-1)upd(u+1);
    }
  }
};
Visit travel(Shifts shifts,int seed){
  Visit ans;ans.shifts=shifts;ans.danger=0;
  Field field;mt19937 rng(seed);auto a=make_next(shifts);
  int pos=0;
  for(int t=0;t<S;++t){
    auto merit=[&](int v,int from,int horizon){
      const int d=field.dist[v];
      if(d==0)return 0;
      int benefit=11*d+80;
      for(int i=from;i<min(S,from+horizon);++i){
        const int q=attack[i],old=field.dist[q],improvement=max(0,old-md(v,q));
        benefit+=(i==from?118:8)*improvement;
      }
      return benefit;
    };
    int best=INT_MIN,pick=0;
    for(int k=0;k<M;++k){
      const int q=a[pos][k];int two=0;
      for(int v:a[q])two=max(two,merit(v,t+1,7));
      const int value=merit(q,t,15)+two/5+int(rng()%24);
      if(value>best){best=value;pick=k;}
    }
    pos=a[pos][pick];ans.direction[t]=pick;field.add(pos,t);
    ans.danger+=peso[t][field.dist[attack[t]]];
  }
  return ans;
}
Shifts triple(int x,int y){return {{{0,1},{1,0},{x,y}}};}
const array<pair<int,int>,8> remote{{{17,39},{31,47},{43,67},{21,52},{27,37},{48,13},{63,83},{72,43}}};
struct Stats{int windows=0, proposals=0, kept=0, rollouts=0;long long indexed=0, probes=0, ex=0, check=0;};
struct Patch{
  const Next a;
  Visit route;
  Stats& st;
  array<int,S> pos,dist,owner,head,nx,pv,excluded,rm_stamp,alt_dist,alt_w,stamp,new_d,new_w,max_rad;
  unique_ptr<array<set<int>,S>> v;
  unique_ptr<array<vector<short>,S>> rev;
  vector<int> removed,changed;
  int left=0,end=0,k=0,mark=0,window_stamp=0;
  Patch(Visit p,Stats& stats):a(make_next(p.shifts)),route(p),st(stats),
      v(make_unique<array<set<int>,S>>()),rev(make_unique<array<vector<short>,S>>()){
    head.fill(-1);stamp.fill(0);rm_stamp.fill(0);max_rad.fill(-1);
    Field f;int z=0,exact=0;
    for(int t=0;t<S;++t){
      z=a[z][p.direction[t]];pos[t]=z;(*v)[z].insert(t);
      f.add(z,t);dist[t]=f.dist[attack[t]];exact+=peso[t][dist[t]];
      link(t,f.who[attack[t]]);
      if constexpr(PATCH_MODE==1)add_radius(t);
    }
    assert(exact==route.danger);
  }
  void link(int t,int w){
    assert(w>=0&&w<=t);
    owner[t]=w;pv[t]=-1;nx[t]=head[w];if(nx[t]>=0)pv[nx[t]]=t;head[w]=t;
  }
  void unlink(int t){
    int w=owner[t];
    if(pv[t]<0){assert(head[w]==t);head[w]=nx[t];}else nx[pv[t]]=nx[t];
    if(nx[t]>=0)pv[nx[t]]=pv[t];
  }
  template<class Read> bool ring(int c,int r,Read&& read) const{
    int y=c/N,x=c%N;
    for(int i=max(0,y-r);i<=min(N-1,y+r);++i){
      int dx=r-abs(i-y),p=x-dx,q=x+dx;
      if(p>=0&&read(i*N+p))return true;
      if(dx&&q<N&&read(i*N+q))return true;
    }
    return false;
  }
  void add_radius(int t){
    if(dist[t]-1<=max_rad[t])return;
    for(int r=max_rad[t]+1;r<dist[t];++r){
      ring(attack[t],r,[&](int p){(*rev)[p].push_back(t);++st.indexed;return false;});
    }
    max_rad[t]=dist[t]-1;
  }
  int first(int p)const{return (*v)[p].empty()?S:*(*v)[p].begin();}
  int outside(int p)const{
    int z=first(p);
    return left<=z&&z<end?excluded[p]:z;
  }
  void prepare(int l,int count){
    left=l;k=count;end=l+k-1;++window_stamp;removed.clear();
    for(int j=left;j<end;++j){
      int p=pos[j];auto q=(*v)[p].lower_bound(end);
      excluded[p]=q==(*v)[p].end()?S:*q;
    }
    for(int j=left;j<end;++j)for(int t=head[j];t>=0;t=nx[t]){
      rm_stamp[t]=window_stamp;removed.push_back(t);
      alt_dist[t]=FAR;alt_w[t]=S;
      if(left==0&&t<end)continue;
      for(int r=dist[t];r<2*N-1;++r){
        ++st.ex;
        int w=S;
        if(ring(attack[t],r,[&](int p){w=outside(p);return w<=t;})){
          alt_dist[t]=r;alt_w[t]=w;break;
        }
      }
      assert(alt_w[t]<=t);
    }
  }
  void upd(int t,int d,int w){
    if(stamp[t]!=mark){stamp[t]=mark;new_d[t]=dist[t];new_w[t]=owner[t];changed.push_back(t);}
    if(d<new_d[t]){new_d[t]=d;new_w[t]=w;}
  }
  int evaluate(const Moves& candidate,bool commit=false){
    ++mark;changed.clear();
    array<int,MAXK> fresh,incoming;
    int pos0=left?pos[left-1]:0,nz=0;
    for(int j=left;j<=end;++j){
      pos0=a[pos0][candidate[j-left]];fresh[j-left]=pos0;
      if(j<end&&outside(pos0)>j)incoming[nz++]=j;
    }
    assert(pos0==pos[end]);
    for(int t:removed){
      stamp[t]=mark;new_d[t]=alt_dist[t];new_w[t]=alt_w[t];changed.push_back(t);
      for(int z=0;z<nz&&incoming[z]<=t;++z){
        int j=incoming[z],d=md(attack[t],fresh[j-left]);
        if(d<new_d[t]){new_d[t]=d;new_w[t]=j;}
      }
      assert(new_w[t]<=t);
    }
    if constexpr(PATCH_MODE==1){
      for(int z=0;z<nz;++z){
        int j=incoming[z],p=fresh[j-left];
        for(int t:(*rev)[p]){
          ++st.probes;
          if(t<j||rm_stamp[t]==window_stamp)continue;
          int d=md(p,attack[t]);
          if(d<dist[t])upd(t,d,j);
        }
      }
    }else{
      for(int t=left;t<S;++t){
        if(rm_stamp[t]==window_stamp)continue;
        for(int z=0;z<nz&&incoming[z]<=t;++z){
          ++st.probes;const int j=incoming[z],d=md(attack[t],fresh[j-left]);
          if(d<dist[t])upd(t,d,j);
        }
      }
    }
    int delta=0;
    for(int t:changed)delta+=peso[t][new_d[t]]-peso[t][dist[t]];
    if constexpr(CHECK_EXACT){
      Field f;int check=0;
      for(int t=0;t<S;++t){
        f.add(left<=t&&t<=end?fresh[t-left]:pos[t],t);
        const int d=stamp[t]==mark?new_d[t]:dist[t];
        assert(d==f.dist[attack[t]]);check+=peso[t][d];
      }
      assert(check==route.danger+delta);
      ++st.check;
    }
    if(commit){
      assert(delta<0||(NEUTRAL_PATCH&&delta==0));
      for(int j=left;j<end;++j)(*v)[pos[j]].erase(j);
      for(int j=left;j<end;++j){pos[j]=fresh[j-left];(*v)[pos[j]].insert(j);}
      for(int j=left;j<=end;++j)route.direction[j]=candidate[j-left];
      for(int t:changed){
        unlink(t);link(t,new_w[t]);dist[t]=new_d[t];
        assert(md(attack[t],pos[owner[t]])==dist[t]);
        if constexpr(PATCH_MODE==1)add_radius(t);
      }
      route.danger+=delta;++st.kept;
    }
    return delta;
  }
  array<Moves,3> targeted(const Moves& old,int count,mt19937& rng){
    array<Moves,3> out{old,old,old};
    if(removed.empty())return out;
    array<int,3> goal{};
    for(int z=0;z<3;++z){
      goal[z]=removed[rng()%removed.size()];
      for(int i=0;i<2;++i){
        int t=removed[rng()%removed.size()];
        if(peso[t][dist[t]]>peso[goal[z]][dist[goal[z]]])goal[z]=t;
      }
    }
    array<int,M> avail{};
    for(int i=0;i<count;++i)++avail[old[i]];
    array<int,3> val{};
    array<array<int,3>,3> which{};
    int p0=left?pos[left-1]:0;
    for(int x=0,p=p0;x<=avail[0];++x,p=a[p][0]){
      for(int y=0,q=p;y<=avail[1];++y,q=a[q][1]){
        for(int w=0,v=q;w<=avail[2];++w,v=a[v][2]){
          int t0=left+x+y+w-1;
          if(t0<left||t0>=end)continue;
          for(int z=0;z<3;++z)if(t0<=goal[z]){
            int t=goal[z],d=md(v,attack[t]);
            int improvement=peso[t][dist[t]]-peso[t][d];
            if(improvement>val[z]){val[z]=improvement;which[z]={x,y,w};}
          }
        }
      }
    }
    for(int z=0;z<3;++z)if(val[z]>0){
      auto quota=which[z];int pre=accumulate(quota.begin(),quota.end(),0),front=0,back=pre;
      for(int i=0;i<count;++i){
        int k=old[i];
        if(quota[k]>0)--quota[k],out[z][front++]=k;
        else out[z][back++]=k;
      }
    }
    return out;
  }
  void improve(int l,int count,mt19937& rng){
    bool prepared=false;
    Moves old{},best{};
    for(int i=0;i<count;++i)old[i]=route.direction[l+i];
    int delta=0;bool found=false;
    array<uint64_t,MAX_PROPOSALS> used{};int nu=0;
    array<Moves,3> options{};
    for(int rep=0;rep<MAX_PROPOSALS;++rep){
      auto q=old;
      if(TARGET_PREFIX&&rep>=MAX_PROPOSALS-3){
        if(rep==MAX_PROPOSALS-3){
          if(!prepared)break;
          options=targeted(old,count,rng);
        }
        q=options[rep-(MAX_PROPOSALS-3)];
      }else if(rep<2){
        int i=rng()%(count-1);
        swap(q[i],q[i+1]);
      }else if(rep<5){
        int i=rng()%count,j=rng()%count;
        if(i>j)swap(i,j);
        if(i!=j){
          if(rep==2)swap(q[i],q[j]);
          else if(rep==3)rotate(q.begin()+i,q.begin()+i+1,q.begin()+j+1);
          else rotate(q.begin()+i,q.begin()+j,q.begin()+j+1);
        }
      }else shuffle(q.begin(),q.begin()+count,rng);
      if(q==old)continue;
      uint64_t key=0;
      for(int i=0;i<count;++i)key=key*3+q[i];
      if(find(used.begin(),used.begin()+nu,key)!=used.begin()+nu)continue;
      used[nu++]=key;
      if(!prepared){prepare(l,count);prepared=true;}
      ++st.proposals;
      int d=evaluate(q);
      if(d<delta||(NEUTRAL_PATCH&&d==0&&!found)){delta=d;best=q;found=true;}
    }
    if(delta<0||(NEUTRAL_PATCH&&found&&(rng()&1))){const int applied=evaluate(best,true);assert(applied==delta);}
    ++st.windows;
  }
  void schedule(mt19937& rng,bool expand=false){
    static constexpr int lengths[]={4,5,6,8,10,12};
    static constexpr int wide[]={4,6,8,10,14,18,24,36};
    int k1=PATCH_SCHEDULE==2||expand?wide[rng()%size(wide)]:lengths[rng()%size(lengths)];
    int l=rng()%(S-k1+1);
    if constexpr(PATCH_SCHEDULE==1){
      // Select a currently costly attack, then look near its recent witness.
      int t=-1,best=-1;
      for(int i=0;i<5;++i){
        int u=rng()%S;
        if(peso[u][dist[u]]>best){best=peso[u][dist[u]];t=u;}
      }
      if(rng()%4!=0)l=clamp(owner[t]-int(rng()%(k1-1)),0,S-k1);
    }
    improve(l,k1,rng);
  }
};
void read(){
  int n,m;cin>>n>>m;assert(n==N&&m==M);
  for(int& p:attack){int y,x;cin>>y>>x;p=N*y+x;}
  for(int t=0;t<S;++t){
    double z=sqrt(double(t+1));
    for(int d=0;d<=FAR;++d){
      long long x=(long long)d*d*(t+1);
      int q=int(d*z);
      if(1LL*(q+1)*(q+1)<=x)++q;
      if(1LL*q*q>x)--q;
      peso[t][d]=q;
    }
  }
}
Visit warm(Stats& st){
  auto best=travel(triple(1,1),701);
  for(size_t i=0;i<remote.size();++i){
    auto p=travel(triple(remote[i].first,remote[i].second),1707+i);
    if(p.danger<best.danger)best=std::move(p);
    ++st.rollouts;
  }
  return best;
}
Visit sample(mt19937& rng,int trial,Shifts incumbent){
  int seed=rng(),i=rng()%N,j=rng()%N;
  if(trial%4==0){auto p=remote[(trial/4)%remote.size()];i=p.first;j=p.second;}
  if(trial%4==1){auto p=incumbent[2];i=(p.first+N+int(rng()%17)-8)%N;j=(p.second+N+int(rng()%17)-8)%N;}
  if(trial%4==2){auto p=incumbent[2];i=p.first;j=p.second;}
  return travel(triple(i,j),seed);
}
}
int main(){
  const auto start=Clock::now(),cutoff=start+chrono::milliseconds(BUDGET_MS);
  ios::sync_with_stdio(false);cin.tie(nullptr);read();
  Stats st;Visit best=warm(st);int initial=best.danger;
  mt19937 rng(542836193);
  if constexpr(RUN_KIND==1){
    for(int n=0;Clock::now()+chrono::milliseconds(6)<cutoff;++n){
      auto p=sample(rng,n,best.shifts);
      if(p.danger<best.danger)best=std::move(p);
      ++st.rollouts;
    }
  }else if constexpr(RUN_KIND==2){
    auto p=make_unique<Patch>(best,st);
    const auto patch_start=Clock::now();
    const auto span=cutoff-patch_start;
    while(FIXED_WINDOWS?st.windows<FIXED_WINDOWS:Clock::now()<cutoff){
      // Later wide bridging followed by a short-window cleanup. No score-weight switch.
      bool expand=false;
      if constexpr(PHASED_PATCH){
        auto elapsed=Clock::now()-patch_start;
        expand=elapsed>=span/2&&elapsed<span*3/4;
      }
      p->schedule(rng,expand);
    }
    best=std::move(p->route);
  }else if constexpr(RUN_KIND==3){
    // Spend a common prefix of the remaining budget on independent starts.
    auto extra_until=start+chrono::milliseconds(BUDGET_MS*3/10);
    for(int n=0;Clock::now()+chrono::milliseconds(6)<extra_until;++n){
      auto p=sample(rng,n,best.shifts);if(p.danger<best.danger)best=std::move(p);
      ++st.rollouts;
    }
    auto p=make_unique<Patch>(best,st);
    rng.seed(542836193);
    while(Clock::now()<cutoff)p->schedule(rng);
    best=std::move(p->route);
  }
  cerr<<"initial="<<initial<<" danger="<<best.danger<<" rollout="<<st.rollouts
      <<" windows="<<st.windows<<" proposals="<<st.proposals<<" kept="<<st.kept
      <<" indexed="<<st.indexed<<" probes="<<st.probes<<" outside_rings="<<st.ex
      <<" exact_checks="<<st.check<<" elapsed_us="
      <<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
  for(auto [y,x]:best.shifts)cout<<y<<' '<<x<<'\n';
  for(int d:best.direction)cout<<d<<'\n';
}

