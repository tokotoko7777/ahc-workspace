#pragma GCC optimize("O3")
// engine.hpp
#include <bits/stdc++.h>
using namespace std;
using Clock=chrono::steady_clock;
using U=uint32_t;
using C=uint64_t;
constexpr int KC=16, EC=22, MASK=(1<<16)-1;
constexpr U INF=0xffffffffu;
constexpr C BIG=(1ULL<<60),UNIT=1ULL<<EC, EXMASK=UNIT-1;
constexpr string_view CH="FRLP";
inline C conv(U x){return x==INF?BIG:(C(x>>KC)<<EC)|(x&MASK);}
inline C code(int key,int expansion){return (C(key)<<EC)|expansion;}
struct Sol{string cmd;int exp;};
struct World{
 int n,m,T,V,Q;
 vector<int> loc,idPose;
 vector<array<uint16_t,4>> base;
 void read(istream& in){
   in>>n>>m>>T;V=4*n*n;Q=8*m+4;
   vector<string> v(n),h(n-1);for(auto& s:v)in>>s;for(auto& s:h)in>>s;
   base.resize(V);loc.resize(2*m+1);
   for(int p=0;p<n*n;++p)for(int d=0;d<4;++d){
      const int y=p/n,x=p%n;int q=p;
      if(d==0&&x+1<n&&v[y][x]=='0')++q;
      if(d==1&&y+1<n&&h[y][x]=='0')q+=n;
      if(d==2&&x>0&&v[y][x-1]=='0')--q;
      if(d==3&&y>0&&h[y-1][x]=='0')q-=n;
      base[4*p+d]={uint16_t(4*q+d),uint16_t(4*p+(d+1)%4),uint16_t(4*p+(d+3)%4),uint16_t(4*p+d)};
   }
   for(int i=0;i<m;++i){int a,b,c,d;in>>a>>b>>c>>d;loc[1+i]=a*n+b;loc[1+m+i]=c*n+d;}
   for(int x:loc)for(int d=0;d<4;++d)idPose.push_back(4*x+d);
 }
 int at(int src,string_view literal)const{
   for(char c:literal){int k=CH.find(c);assert(k<3);src=base[src][k];}
   return src;
 }
};
struct Arc {uint16_t prev;uint8_t action;};
struct Nav {
 const World& w;
 string word;int len,root;
 U edge[4]{};
 vector<array<uint16_t,4>> g;
 vector<int> offs;
 vector<Arc> rev;
 vector<U> bw,fw;
 vector<int> order;
 C best=BIG;
 int num=0;
 Nav(const World& world,string s):w(world),word(move(s)),len(word.size()),root(w.at(0,word)),g(w.base),offs(w.V+1){
   for(int a=0;a<4;++a)edge[a]=(1U<<KC)+(a==3?len:1);
   for(int p=0;p<w.V;++p){
     g[p][3]=w.at(p,word);
     for(int j=0;j<4;++j)++offs[g[p][j]+1];
   }
   partial_sum(offs.begin(),offs.end(),offs.begin());rev.resize(offs.back());
   auto ow=offs;
   for(int p=0;p<w.V;++p)for(int j=0;j<4;++j)rev[ow[g[p][j]]++]={uint16_t(p),uint8_t(j)};
   cache(true);
 }
 void cache(bool backward){
    auto& a=backward?bw:fw;
    if(!a.empty())return;
    a.assign(size_t(w.Q)*w.V,INF);
    int q[1600];
    for(int i=0;i<w.Q;++i){
      // Position 0 is needed as a destination only on boards with a waypoint there.
      U* d=a.data()+size_t(i)*w.V;
      int l=0,r=1;
      q[0]=w.idPose[i];d[q[0]]=0;
      while(l<r){
        const int p=q[l++];const U dp=d[p],nk=(dp>>KC)+1;
        auto relax=[&](int v,int e){
           U x=dp+edge[e];
           if(d[v]==INF){d[v]=x;q[r++]=v;}
           else if((d[v]>>KC)==nk&&d[v]>x)d[v]=x;
        };
        if(backward)for(int j=offs[p];j<offs[p+1];++j)relax(rev[j].prev,rev[j].action);
        else for(int e=0;e<4;++e)relax(g[p][e],e);
      }
    }
 }
 const U* back(int dest)const{return bw.data()+size_t(dest)*w.V;}
 const U* fore(int from)const{return fw.data()+size_t(from)*w.V;}
 C d(int from,int dest)const{return conv(back(dest)[w.idPose[from]]);}
 void path(string& out,int from,int goal)const{
    const auto dd=back(goal);
    while(from!=w.idPose[goal]){
      bool ok=false;
      for(int j=0;j<4;++j){
        int next=g[from][j];
        if(dd[from]==dd[next]+edge[j]){out+=CH[j];from=next;ok=true;break;}
      }
      assert(ok);
    }
 }
 string forward_path(int from,int to)const{
    const auto dd=fore(from);
    string s;
    while(to!=w.idPose[from]){
      bool ok=false;
      for(int j=offs[to];j<offs[to+1];++j){
        auto a=rev[j];
        if(dd[to]==dd[a.prev]+edge[a.action]){s+=CH[a.action];to=a.prev;ok=true;break;}
      }
      assert(ok);
    }
    reverse(s.begin(),s.end());return s;
 }
 vector<int> stops(const vector<int>& ord)const{
    vector<int> v;v.reserve(2*w.m);
    for(int x:ord){v.push_back(4*(1+x));v.push_back(4*(1+w.m+x));}
    return v;
 }
 C eval(const vector<int>& ord,Sol* sample=nullptr)const{
    const auto p=stops(ord);
    C old[4]{};
    array<array<int,4>,80> pred{};
    const C prefix=code(len+2,len);
    for(int j=0;j<4;++j)old[j]=prefix+conv(back(p[0]+j)[root])+code(1,1);
    for(int t=1;t<int(p.size());++t){
      C next[4];
      for(int j=0;j<4;++j){
        next[j]=BIG;
        auto row=back(p[t]+j);
        for(int a=0;a<4;++a){
          C z=old[a]+conv(row[w.idPose[p[t-1]+a]]);
          if(z<next[j])next[j]=z,pred[t][j]=a;
        }
        next[j]+=code(1,1);
      }
      copy_n(next,4,old);
    }
    int bestj=min_element(old,old+4)-old;
    C r=old[bestj];
    if(sample&&r<2*BIG && (r&EXMASK)<=C(w.T)&&(r>>EC)<=C(w.T)){
       int end[80];
       for(int t=p.size()-1;t>=0;--t){end[t]=p[t]+bestj;bestj=pred[t][bestj];}
       string ans="M"+word+"M";
       for(int t=0;t<int(p.size());++t){path(ans,t?w.idPose[end[t-1]]:root,end[t]);ans+='S';}
       assert(ans.size()==r>>EC);
       *sample={move(ans),int(r&EXMASK)};
    }
    return r;
 }
 vector<int> greedy(int profile)const{
    vector<int> ord;ord.reserve(w.m);
    uint64_t avail=(1ULL<<w.m)-1;
    int here=root;
    while(avail){
       C bv=BIG;int id=-1,bh=-1;
       for(auto j=avail;j;j&=j-1){
          int k=countr_zero(j),a=4*(1+k),b=4*(1+w.m+k);
          for(int u=0;u<4;++u){
             C x=conv(back(a+u)[here]);
             for(int v=0;v<4;++v){
               C y=profile?x*2+d(a+u,b+v):x+d(a+u,b+v);
               if(y<bv)bv=y,id=k,bh=b+v;
             }
          }
       }
       assert(id>=0);
       ord.push_back(id);avail^=1ULL<<id;here=w.idPose[bh];
    }
    return ord;
 }
 void refine(uint32_t seed,int iters,Clock::time_point stop);
 void task_beam(int width,int keyMode,Clock::time_point stop);
};
inline uint32_t rn(uint32_t& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
void Nav::refine(uint32_t seed,int iters,Clock::time_point stop){
    if(order.empty()){
        vector<int> plain(w.m);iota(plain.begin(),plain.end(),0);
        order=move(plain);best=eval(order);
        for(int h=0;h<2;++h){
            auto g=greedy(h);C q=eval(g);
            if(pair{int((q&EXMASK)>C(w.T)),q}<pair{int((best&EXMASK)>C(w.T)),best})order=move(g),best=q;
        }
    }
    auto v=order;C s=best;
    auto value=[&](C q){
        int key=q>>EC, ex=q&EXMASK;
        return key+max(0,ex-w.T)*(0.4);
    };
    for(int t=0;t<iters;++t){
        if((t&31)==0&&Clock::now()>=stop)break;
        int x=rn(seed)%w.m,y=rn(seed)%w.m;
        if(x==y)continue;
        int dir=rn(seed)%4;
        auto q=v;
        if(dir==0)swap(q[x],q[y]);
        else if(dir==1)reverse(q.begin()+min(x,y),q.begin()+max(x,y)+1);
        else if(x<y)rotate(q.begin()+x,q.begin()+x+1,q.begin()+y+1);
        else rotate(q.begin()+y,q.begin()+x,q.begin()+x+1);
        C a=eval(q);
        if(pair{int((a&EXMASK)>C(w.T)),a}<pair{int((best&EXMASK)>C(w.T)),best})order=q,best=a;
        double delta=value(a)-value(s),temp=(1.9*(iters-t)/(iters+1.0)+0.16);
        if(delta<=0||rn(seed)*2.3283064365386963e-10<exp(-delta/temp))
          v=move(q),s=a;
    }
}
void Nav::task_beam(int width,int profile,Clock::time_point stop){
    const int m=w.m;
    using Mat=array<array<C,4>,4>;
    vector<Mat> link(m*m);
    array<int,40> lower;
    vector<array<C,4>> initial(m);
    fill(lower.begin(),lower.end(),INT_MAX);
    auto leg=[&](int a,int t){
        int b=4*(1+t),c=4*(1+m+t);
        C lo=BIG;
        auto& l=link[a*m+t];
        for(int u=0;u<4;++u)for(int v=0;v<4;++v){
            C z=BIG;
            for(int h=0;h<4;++h)
                z=min(z,d(4*(1+m+a)+u,b+h)+d(b+h,c+v)+code(2,2));
            l[u][v]=z;
            lo=min(lo,z);
        }
        return int(lo>>EC);
    };
    int sumLower=0;
    for(int t=0;t<m;++t){
        int b=4*(1+t),c=4*(1+m+t);
        for(int v=0;v<4;++v){
            C z=BIG;
            for(int u=0;u<4;++u)
               z=min(z,conv(back(b+u)[root])+d(b+u,c+v)+code(len+4,len+2));
            initial[t][v]=z;lower[t]=min(lower[t],int(z>>EC)-len-2);
        }
        for(int a=0;a<m;++a)if(t!=a)lower[t]=min(lower[t],leg(a,t));
        sumLower+=lower[t];
    }
    struct Hist {int prev,k;};
    struct Bs {uint64_t used;array<C,4> cost;int key,left,last,link,parent;};
    vector<Bs> live,queue;live.reserve(width);queue.reserve(width*size_t(m));
    vector<Hist> hist;hist.reserve((m+1)*width);
    Bs rootb{};rootb.left=sumLower;rootb.last=-1;rootb.link=-1;
    live.push_back(rootb);
    const uint64_t all=(1ULL<<m)-1;
    for(int t=0;t<m;++t){
        if((t&3)==0&&Clock::now()>=stop)return;
        queue.clear();
        for(const auto& p:live)for(auto s=all^p.used;s;s&=s-1){
            int k=countr_zero(s);Bs q;
            q.used=p.used|(1ULL<<k);q.last=k;q.left=p.left-lower[k];q.parent=p.link;
            if(p.last<0)q.cost=initial[k];
            else{
               fill(q.cost.begin(),q.cost.end(),BIG);
               const auto& d=link[p.last*m+k];
               for(int a=0;a<4;++a)for(int j=0;j<4;++j)q.cost[j]=min(q.cost[j],p.cost[a]+d[a][j]);
            }
            C b=*min_element(q.cost.begin(),q.cost.end());
            int sep=16*int(b>>EC),phy=b&EXMASK;
            int ratio=profile==0?14:profile==1?19:10;
            // A weak order lower bound; used only as a beam rank, never as
            // a claim that the future hand-off costs are achievable.
            q.key=sep+ratio*q.left+max(0,phy-w.T)*8;
            queue.push_back(q);
        }
        sort(queue.begin(),queue.end(),[](auto& a,auto& b){
           if(a.key!=b.key)return a.key<b.key;
           if(a.cost!=b.cost)return a.cost<b.cost;
           return tie(a.last,a.used)<tie(b.last,b.used);
        });
        live.clear();
        unordered_set<uint64_t> seen;
        for(auto p:queue){
           uint64_t token=(p.used<<6)|p.last;
           if(!seen.insert(token).second)continue;
           p.link=hist.size();hist.push_back({p.parent,p.last});live.push_back(p);
           if(int(live.size())==width)break;
        }
    }
    for(auto& p:live){
       const C z=*min_element(p.cost.begin(),p.cost.end());
       if(pair{int((z&EXMASK)>C(w.T)),z}>=pair{int((best&EXMASK)>C(w.T)),best})continue;
       vector<int> v;for(int k=p.link;k>=0;k=hist[k].prev)v.push_back(hist[k].k);
       reverse(v.begin(),v.end());assert(v.size()==size_t(w.m));assert(eval(v)==z);
       best=z;order=move(v);
    }
}
string encoded(string_view old,string_view now,bool nested){
    string s;
    for(size_t i=0;i<now.size();){
       if(nested&&old.size()>=2&&now.substr(i,old.size())==old){s+='P';i+=old.size();}
       else s+=now[i++];
    }
    return s;
}
struct SwitchResult{Sol plan;int at=-1;int reg=-1;int reused=0;};
SwitchResult two(Nav& a,const Nav& b,const vector<int>& order,bool nested){
  const auto& w=a.w;
  const auto p=a.stops(order);
  a.cache(false);
  const string enc=encoded(a.word,b.word,nested);
  const C change=code(enc.size()+2,b.len);
  const C act=code(1,1);
  struct Pred{int from,site=-1;};
  array<array<Pred,8>,80> parent{};
  C old[8];
  for(int j=0;j<4;++j){old[j]=code(a.len+2,a.len)+conv(a.back(p[0]+j)[a.root])+act;old[4+j]=BIG;}
  C pref[1600];int from[1600];
  for(int t=1;t<int(p.size());++t){
    C next[8];fill(next,next+8,BIG);
    int prev=p[t-1],now=p[t];
    for(int h=0;h<4;++h)for(int j=0;j<4;++j){
       C x=old[h]+a.d(prev+h,now+j)+act;
       if(x<next[j])next[j]=x,parent[t][j]={h,-1};
       x=old[4+h]+b.d(prev+h,now+j)+act;
       if(x<next[4+j])next[4+j]=x,parent[t][4+j]={4+h,-1};
    }
    // Prefix until an arbitrary registration pose, including the four
    // source headings, should be computed once, not once per target heading.
    auto z=a.fore(prev);
    for(int u=0;u<w.V;++u)pref[u]=old[0]+conv(z[u]),from[u]=0;
    for(int h=1;h<4;++h){
       auto z=a.fore(prev+h);C v=old[h];
       for(int u=0;u<w.V;++u){C k=v+conv(z[u]);if(k<pref[u])pref[u]=k,from[u]=h;}
    }
    for(int j=0;j<4;++j){
       auto z=b.back(now+j);
       C hi=next[j+4];int umin=-1;
       for(int u=0;u<w.V;++u){
          C q=pref[u]+change+conv(z[b.g[u][3]])+act;
          if(q<hi)hi=q,umin=u;
       }
       if(umin>=0)next[j+4]=hi,parent[t][j+4]={from[umin],umin};
    }
    copy_n(next,8,old);
  }
  int j=min_element(old,old+8)-old;C cost=old[j];
  SwitchResult ans;
  if((cost>>EC)>C(w.T)||(cost&EXMASK)>C(w.T))return ans;
  array<int,80> goal;array<Pred,80> pred;
  for(int t=p.size()-1;t>=0;--t){goal[t]=j;pred[t]=parent[t][j];j=pred[t].from;}
  string s="M"+a.word+"M";
  for(int t=0;t<int(p.size());++t){
     int dest=p[t]+goal[t]%4;
     if(!t)a.path(s,a.root,dest);
     else{
       int src=p[t-1]+goal[t-1]%4;
       if(pred[t].site>=0){
         int u=pred[t].site;
         s+=a.forward_path(src,u);s+='M';s+=enc;s+='M';
         b.path(s,b.g[u][3],dest);ans.at=t;ans.reg=u;ans.reused=count(enc.begin(),enc.end(),'P');
       }else if(goal[t-1]<4)a.path(s,w.idPose[src],dest);
       else b.path(s,w.idPose[src],dest);
     }
     s+='S';
  }
  assert(s.size()==cost>>EC);
  ans.plan={move(s),int(cost&EXMASK)};return ans;
}

// legacy.hpp
#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#ifndef AHC_UNIT_LEXICOGRAPHIC_BFS_HPP
#define AHC_UNIT_LEXICOGRAPHIC_BFS_HPP
#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>

struct UnitLexicographicBfs {
  struct Edge {int to,secondary;};
  std::vector<int> length,secondary,parent,edge_index;
  explicit UnitLexicographicBfs(int n)
      :length(n),secondary(n),parent(n),edge_index(n){ queue.reserve(n); }

  // Primary cost is one per edge. Minimize a nonnegative integer secondary
  // cost among equal primary distances. O(V+E), preserving predecessor/edge.
  // Secondary cost sums must fit int. Source gets length=secondary=0.
  template<class Graph>
  void run(const Graph& graph,int source) {
    assert(0<=source&&source<int(length.size()));
    std::fill(length.begin(),length.end(),-1);
    std::fill(secondary.begin(),secondary.end(),std::numeric_limits<int>::max());
    std::fill(parent.begin(),parent.end(),-1);
    std::fill(edge_index.begin(),edge_index.end(),-1);
    queue.clear();queue.push_back(source);
    length[source]=secondary[source]=0;
    for(std::size_t i=0;i<queue.size();++i){
      int v=queue[i],idx=0;
      for(auto e:graph[v]){
        int u=e.to,z=secondary[v]+e.secondary;
        if(length[u]<0){length[u]=length[v]+1;queue.push_back(u);}
        if(length[u]==length[v]+1&&z<secondary[u]){
          secondary[u]=z;parent[u]=v;edge_index[u]=idx;
        }
        ++idx;
      }
    }
  }
  std::vector<int> edges_to(int target)const{
    if(length[target]<0)return {};
    std::vector<int> result;
    for(int v=target;parent[v]>=0;v=parent[v])result.push_back(edge_index[v]);
    std::reverse(result.begin(),result.end());return result;
  }

private:
  std::vector<int> queue;
};
#endif
using namespace std;
#ifndef AHC066_REPLAN
#define AHC066_REPLAN 1
#endif
#ifndef AHC066_TEMPLATES
#define AHC066_TEMPLATES 2
#endif
namespace legacy {
using Clock=chrono::steady_clock;
using Edge=UnitLexicographicBfs::Edge;
constexpr string_view labels="FRLP";
struct Trace{string commands;vector<int> stops;};
struct Robot{
  int n,m,T;
  vector<int> ball,basket;
  vector<vector<Edge>> pose;
  void read(istream& cin){
    cin>>n>>m>>T;
    vector<string> v(n),h(n-1);
    for(auto& s:v)cin>>s;
    for(auto& s:h)cin>>s;
    pose.resize(4*n*n);
    for(int i=0;i<n*n;++i)for(int d=0;d<4;++d){
      const int y=i/n,x=i%n;
      int p=i;
      if(d==0&&x+1<n&&v[y][x]=='0')p=i+1;
      if(d==1&&y+1<n&&h[y][x]=='0')p=i+n;
      if(d==2&&x>0&&v[y][x-1]=='0')p=i-1;
      if(d==3&&y>0&&h[y-1][x]=='0')p=i-n;
      pose[4*i+d]={{4*p+d,1},{4*i+(d+1)%4,1},{4*i+(d+3)%4,1}};
    }
    for(int i=0;i<m;++i){
      int a,b,c,d;cin>>a>>b>>c>>d;
      ball.push_back(a*n+b);basket.push_back(c*n+d);
    }
  }
  int best_pose(UnitLexicographicBfs& bfs,int goal)const{
    int end=4*goal;
    for(int v=end+1;v<4*goal+4;++v)
      if(pair{bfs.length[v],bfs.secondary[v]}<pair{bfs.length[end],bfs.secondary[end]})end=v;
    assert(bfs.length[end]>=0);
    return end;
  }
  static void append(string& plan,UnitLexicographicBfs& bfs,int end){
    for(int e:bfs.edges_to(end))plan.push_back(labels[e]);
  }
  Trace plain(bool greedy)const{
    UnitLexicographicBfs bfs(pose.size());
    vector<char> done(m);
    Trace result;
    int here=0;
    for(int i=0;i<m;++i){
      bfs.run(pose,here);
      int id=i;
      if(greedy){
        int best=INT_MAX;
        for(int j=0;j<m;++j)if(!done[j]){
          const int u=best_pose(bfs,ball[j]);
          const int spatial=abs(ball[j]/n-basket[j]/n)+abs(ball[j]%n-basket[j]%n);
          const int merit=8*bfs.length[u]+spatial;
          if(merit<best){best=merit;id=j;}
        }
      }
      done[id]=true;
      for(int cell:{ball[id],basket[id]}){
        bfs.run(pose,here);here=best_pose(bfs,cell);
        append(result.commands,bfs,here);
        result.commands+='S';result.stops.push_back(cell);
      }
    }
    return result;
  }
  vector<string> macros(const string& s)const{
    unordered_map<string,int> counts;
    for(int l=0;l<int(s.size());++l){
      for(int r=l;r<min(l+12,int(s.size()))&&s[r]!='S';++r)
        if(r-l+1>=4)++counts[s.substr(l,r-l+1)];
    }
    vector<pair<int,string>> rank;
    for(auto& [pattern,cnt]:counts)if(cnt>=2)
      rank.emplace_back((cnt-1)*(int(pattern.size())-1),pattern);
    ranges::sort(rank,greater{});
    vector<string> result;
    for(int i=0;i<min(20,int(rank.size()));++i)result.push_back(rank[i].second);
    return result;
  }
  string compress(const string& s,const string& macro)const{
    const int begin=s.find(macro),len=macro.size();
    string result=s.substr(0,begin)+"M"+macro+"M";
    for(int i=begin+len;i<int(s.size());){
      if(s.compare(i,len,macro)==0){result+='P';i+=len;}
      else result+=s[i++];
    }
    return result;
  }
  vector<string> geometry_macros()const{
    return {"FFFF","FFFFFF",string(max(7,n/2),'F'),string(n-1,'F'),
            "FFRFFF","FFLFFF","FFRFFL","FFLFFR","FFFRFFFL","FFFLFFFR"};
  }
  pair<string,int> reroute(const Trace& trace,const string& macro,int prefix=-1)const{
    const int begin=prefix<0?int(trace.commands.find(macro)):prefix,len=macro.size();
    string out=trace.commands.substr(0,begin)+"M"+macro+"M";
    int here=0,completed=0,expanded=begin+len;
    if(expanded>T)return {{},expanded};
    auto play_basic=[&](char c){
      if(c=='S')++completed;
      else here=pose[here][labels.find(c)].to;
    };
    for(int i=0;i<begin;++i)play_basic(trace.commands[i]);
    for(char c:macro)play_basic(c);
    auto g=pose;
    for(int v=0;v<int(pose.size());++v){
      int u=v;
      for(char c:macro)u=pose[u][labels.find(c)].to;
      g[v].push_back({u,len});
    }
    UnitLexicographicBfs bfs(pose.size());
    for(int i=completed;i<int(trace.stops.size());++i){
      bfs.run(g,here);
      here=best_pose(bfs,trace.stops[i]);
      expanded+=1+bfs.secondary[here];
      if(expanded>T)return {{},expanded};
      append(out,bfs,here);out+='S';
    }
    return {move(out),expanded};
  }
  Sol solve(Clock::time_point deadline)const{
    auto start=plain(false),alternate=plain(true);
    if(alternate.commands.size()<start.commands.size()&&int(alternate.commands.size())<=T)
      start=move(alternate);
    if(int(start.commands.size())>T){
      return {start.commands.substr(0,T),T};
    }
    const int literal=start.commands.size();
    auto list=macros(start.commands);
    const int common=min(10,int(list.size()));
    string best=start.commands;
    int expanded=literal;
    for(int i=0;i<common;++i){
      auto next=compress(start.commands,list[i]);
      if(next.size()<best.size())best=move(next);
    }
    const int base=best.size();
    auto accept=[&](pair<string,int> result){
      auto& [route,cost]=result;
      if(!route.empty()&&route.size()<best.size()){best=move(route);expanded=cost;}
    };
    if(AHC066_REPLAN)for(int i=0;i<common&&Clock::now()<deadline;++i)
      accept(reroute(start,list[i]));
    const int frozen=best.size();
    int trials=0;
    if(AHC066_TEMPLATES==1)for(int i=0;i<10&&Clock::now()<deadline;++i){
      // If the trace has fewer than twenty candidates repeat a prior trial, so
      // the control never gets a smaller evaluation budget than the variant.
      if(!list.empty())accept(reroute(start,list[(i+10)%list.size()]));
      ++trials;
    }
    if(AHC066_TEMPLATES==2)for(const auto& macro:geometry_macros()){
      if(Clock::now()>=deadline)break;
      accept(reroute(start,macro,0));++trials;
    }
    assert(int(best.size())<=T&&expanded<=T);
    return {move(best),expanded};
  }
};
}

// driver.hpp
#ifndef AHC066_MS
#define AHC066_MS 510
#endif
#ifndef AHC066_ARM
#define AHC066_ARM 4
#endif
#ifndef AHC066_FIXED
#define AHC066_FIXED 0
#endif
struct Report {
    Sol best;
    int switches=0,nested=0,site=-1;
    string A="-",B="-";
    bool accept(Sol a,int at=-1,int reuse=0,string x="-",string y="-"){
       if(!a.cmd.empty()&&(a.cmd.size()<best.cmd.size()||(a.cmd.size()==best.cmd.size()&&a.exp<best.exp))){
          best=move(a);switches=(at>=0);nested=reuse;site=at;A=move(x);B=move(y);return true;
       }
       return false;
    }
};
vector<string> choices(const World& w,const string& lit){
  vector<string> ans;
  unordered_set<string> seen;
  auto add=[&](string s){
      if(s.size()>=2&&s.size()<=30&&seen.insert(s).second)ans.push_back(move(s));
  };
  auto ff=[](int x){return string(max(2,x),'F');};
  for(int k:{4,7,10,3,6,w.n-1,5,2,8,12,15,9,11,13,16,20})add(ff(k));
  for(char c:{'R','L'})for(int p:{2,3,4,6})for(int q:{2,4,6})add(ff(p)+c+ff(q));
  for(char c:{'R','L'})for(int p:{2,3,5})add(ff(p)+c+ff(p)+(c=='L'?'R':'L'));
  unordered_map<string,int> cnt;
  for(int i=0;i<int(lit.size());++i){
      for(int j=i;j<min(i+14,int(lit.size()))&&lit[j]!='S';++j)if(j-i>=2)++cnt[lit.substr(i,j-i+1)];
  }
  vector<pair<int,string>> freq;
  for(auto& [s,n]:cnt)if(n>=2)freq.emplace_back((n-1)*int(s.size()-1),s);
  ranges::sort(freq,greater<>());
  for(const auto& [k,s]:freq)add(s);
  return ans;
}
vector<int> phased_order(const Nav& a,const Nav& b,int cut){
    const World& w=a.w;
    vector<pair<int,int>> rank;
    for(int i=0;i<w.m;++i){
       int x=4*(1+i),y=4*(1+w.m+i);
       C l=BIG,r=BIG;
       for(int u=0;u<4;++u)for(int v=0;v<4;++v){
          l=min(l,a.d(x+u,y+v));r=min(r,b.d(x+u,y+v));
       }
       rank.push_back({int(l>>EC)-int(r>>EC),i});
    }
    sort(rank.begin(),rank.end());
    vector<char> use(w.m);
    for(int i=0;i<cut;++i)use[rank[i].second]=1;
    vector<int> ans;ans.reserve(w.m);
    for(int i:a.order)if(use[i])ans.push_back(i);
    for(int i:b.order)if(!use[i])ans.push_back(i);
    return ans;
}
string mutate_word(string w,uint32_t& rng,int kind){
   int p=rn(rng)%w.size();
   switch(kind%10){
     case 0: w.insert(w.begin()+p,'F');break;
     case 1: if(w.size()>2)w.erase(w.begin()+p);break;
     case 2: w[p]="FRL"[rn(rng)%3];break;
     case 3: w.insert(w.begin()+p,(rn(rng)&1)?'R':'L');break;
     case 4: w.insert(p,"FF");break;
     case 5: if(w.size()>3)w.erase(p,min(size_t(2),w.size()-p));break;
     case 6: rotate(w.begin(),w.begin()+p,w.end());break;
     case 7: reverse(w.begin(),w.end());break;
     case 8: w.insert(p,"RR");break;
     case 9: for(char& c:w)if(c!='F')c=(c=='R'?'L':'R');break;
   }
   return w;
}
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  const auto begun=Clock::now();
  const auto stop=begun+chrono::milliseconds(AHC066_MS);
  string input((istreambuf_iterator<char>(cin)),{});
  if(input.empty())return 0;
  istringstream fi(input),li(input);
  World w;w.read(fi);
  legacy::Robot l;l.read(li);
  Report out;
  out.best=l.solve(Clock::time_point::max());
  const int before=out.best.cmd.size();
  if constexpr(AHC066_FIXED==1){
    for(char c:out.best.cmd)cout<<c<<'\n';
    cerr<<"case_score="<<before<<" exp="<<out.best.exp<<" before="<<before<<"\n";
    return 0;
  }
  auto lit=l.plain(true).commands;
  auto dict=choices(w,lit);
  vector<unique_ptr<Nav>> top;
  uint32_t x=21982191;
  int graphs=0,pairs=0,swinners=0,nestwins=0,beams=0,mutants=0;
  int nextDict=0;
  const auto switch_at=begun+chrono::milliseconds(AHC066_MS*54/100);
  auto navcmp=[](auto& a,auto& b){return pair{int((a->best&EXMASK)>C(a->w.T)),a->best}<pair{int((b->best&EXMASK)>C(b->w.T)),b->best};};
  auto submit=[&](Nav& a){
     Sol z;
     a.eval(a.order,&z);
     out.accept(move(z),-1,0,a.word,"-");
  };
  auto build=[&](int i,int effort){
     ++graphs;
     auto a=make_unique<Nav>(w,dict[i]);
     a->num=i;
     a->refine(rn(x),effort,stop);
     submit(*a);
     top.push_back(move(a));stable_sort(top.begin(),top.end(),navcmp);
     if(top.size()>7)top.pop_back();
  };
  const int initialCount=min(int(dict.size()),6);
  for(;nextDict<initialCount && (nextDict==0||Clock::now()<switch_at);++nextDict)
      build(nextDict,250);
  int oldRound=0;
  if constexpr(AHC066_ARM==0){
      for(;Clock::now()<stop;){
         if(nextDict<int(dict.size())&&oldRound%3!=1)build(nextDict++,430);
         else{
            auto& a=*top[oldRound%top.size()];
            a.refine(rn(x),950,stop);submit(a);
            stable_sort(top.begin(),top.end(),navcmp);
         }
         ++oldRound;
      }
  }else if constexpr(AHC066_ARM>=4){
      unordered_set<string> visited(dict.begin(),dict.begin()+nextDict);
      for(int trial=0;Clock::now()<stop;++trial){
         if(AHC066_ARM!=5&&!top.empty()&&trial%4==1){
           auto& a=*top[(trial/4)%min(size_t(5),top.size())];
           if constexpr(AHC066_ARM==7)a.refine(rn(x),950,stop);
           else {a.task_beam(12+14*((trial/4)%3),trial/4%3,stop);++beams;}
           a.refine(rn(x),230,stop);submit(a);
           stable_sort(top.begin(),top.end(),navcmp);
         }else if((AHC066_ARM==5||AHC066_ARM==6)&&trial%3==2){
           string s;bool ok=false;
           for(int rep=0;rep<24;++rep){
              s=mutate_word(top[rn(x)%min(size_t(7),top.size())]->word,x,(rep+trial)%10);
              if(s.size()>=2&&s.size()<=24&&visited.insert(s).second){ok=true;break;}
           }
           if(ok){dict.push_back(s);build(dict.size()-1,420);++mutants;}
         }else{
           while(nextDict<int(dict.size())&&!visited.insert(dict[nextDict]).second)++nextDict;
           if(nextDict<int(dict.size()))build(nextDict++,420);
           else {
              auto& a=*top[(trial/4)%top.size()];
              a.refine(rn(x),700,stop);submit(a);
              stable_sort(top.begin(),top.end(),navcmp);
           }
         }
      }
  }else{
      // Keep a little common order optimization, then pay for a possible
      // irreversible dictionary change across all service-waypoint gaps.
      while(nextDict<int(dict.size())&&Clock::now()<switch_at)build(nextDict++,420);
      vector<pair<int,int>> proposals;
      for(int sum=1;sum<=12;++sum)for(int a=0;a<int(top.size());++a){
         int b=sum-a;if(b<0||b>=int(top.size())||a==b)continue;
         proposals.emplace_back(a,b);
      }
      int trial=0;
      for(auto [i,j]:proposals){
        if(Clock::now()>=stop)break;
        auto& a=*top[i];auto& b=*top[j];
        int nested=AHC066_ARM>=2;
        // Both order seeds are considered; the switch DP itself minimizes
        // over every legal registration pose in each gap and over headings.
        for(int f=0;f<(AHC066_ARM==3?4:2);++f){
          if(Clock::now()>=stop)break;
          auto res=two(a,b,f==0?a.order:f==1?b.order:phased_order(a,b,(f==2?w.m/3:2*w.m/3)),nested);
          ++pairs;
          if(out.accept(move(res.plan),res.at,res.reused,a.word,res.at>=0?b.word:"-")){
              swinners+=(res.at>=0);nestwins+=res.reused>0;
          }
        }
        ++trial;
      }
      for(int i=0;Clock::now()<stop;++i){
        auto& a=*top[i%top.size()];a.refine(rn(x),900,stop);submit(a);
      }
  }
  assert(int(out.best.cmd.size())<=w.T&&out.best.exp<=w.T);
  cerr<<"case_score="<<out.best.cmd.size()<<" exp="<<out.best.exp<<" before="<<before
      <<" graphs="<<graphs<<" beams="<<beams<<" mutants="<<mutants<<" pairs="<<pairs<<" switched="<<out.switches<<" nested="<<out.nested
      <<" site="<<out.site<<" wordA="<<out.A<<" wordB="<<out.B<<" swinners="<<swinners<<" nestwins="<<nestwins<<"\n";
  for(char c:out.best.cmd)cout<<c<<'\n';
}

