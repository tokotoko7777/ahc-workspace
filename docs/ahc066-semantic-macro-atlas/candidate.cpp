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
#ifndef AHC066_DELAY
#define AHC066_DELAY 2
#endif
#ifndef AHC066_SELECTIVE
#define AHC066_SELECTIVE 0
#endif
#ifndef AHC066_LINK
#define AHC066_LINK 1
#endif
#ifndef AHC066_CARRY_GROUP
#define AHC066_CARRY_GROUP 1
#endif
#ifndef AHC066_SEMANTIC
#define AHC066_SEMANTIC 1
#endif
#ifndef AHC066_TRACE_PATCH
#define AHC066_TRACE_PATCH 0
#endif
#ifndef AHC066_WINDOW
#define AHC066_WINDOW 1
#endif
#ifndef AHC066_TRANSFER
#define AHC066_TRANSFER 0
#endif
#ifndef AHC066_PATCH_MS
#define AHC066_PATCH_MS 75
#endif
#ifndef AHC066_SYNTHESIS
#define AHC066_SYNTHESIS 0
#endif
#ifndef AHC066_SERVICE
#define AHC066_SERVICE 0
#endif
struct Sol{string cmd;int exp;int reg_site=-1,pre_swaps=0;};
struct World{
 int n,m,T,V,Q;
 vector<int> loc,idPose;
 array<int16_t,1600> plain;
 vector<int> plain_order;
 vector<int16_t> carry_dist;
 vector<uint8_t> carry_head;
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
   if constexpr(AHC066_DELAY>=1)plain_roots();
 }

 void plain_roots(){
   plain.fill(-1);plain[0]=0;plain_order.clear();plain_order.push_back(0);
   for(size_t i=0;i<plain_order.size();++i){
       int u=plain_order[i];
       for(int j=0;j<3;++j){
          int a=base[u][j];if(plain[a]>=0)continue;
          plain[a]=plain[u]+1;plain_order.push_back(a);
       }
   }
   assert(int(plain_order.size())==V);
   if constexpr(AHC066_DELAY>=2){
      carry_dist.resize(m*V);carry_head.resize(m*V);
      for(int k=0;k<m;++k){
          int16_t *d=carry_dist.data()+k*V;
          uint8_t *hq=carry_head.data()+k*V;
          array<int,4> poseSrc,seed;
          for(int j=0;j<4;++j)poseSrc[j]=idPose[4*(1+k)+j],seed[j]=j;
          std::sort(seed.begin(),seed.end(),[&](int i,int j){return pair{plain[poseSrc[i]],i}<pair{plain[poseSrc[j]],j};});
          array<int,1600> q[2];int size=0,id=0,on=0;
          std::fill_n(d,V,-1);
          for(int step=plain[poseSrc[seed[0]]];id<4||size;++step){
             while(id<4&&plain[poseSrc[seed[id]]]==step){
                int j=seed[id++],u=poseSrc[j];
                if(d[u]<0){d[u]=step;hq[u]=j;q[on][size++]=u;}
             }
             int next=0;
             for(int t=0;t<size;++t){
                 int u=q[on][t];
                 for(int j=0;j<3;++j){
                    int v=base[u][j];
                    if(d[v]<0){d[v]=step+1;hq[v]=hq[u];q[on^1][next++]=v;}
                 }
             }
             size=next;on^=1;
          }
      }
   }
 }
 string plain_route(int src,int dst)const{
   array<int16_t,1600> p;array<uint8_t,1600> action;
   array<int,1600> q;int size=1;
   fill_n(p.begin(),V,-2);q[0]=src;p[src]=-1;
   for(int i=0;i<size&&p[dst]==-2;++i){
      int u=q[i];
      for(int a=0;a<3;++a){
         int y=base[u][a];if(p[y]!=-2)continue;
         p[y]=u;action[y]=a;q[size++]=y;
      }
   }
   assert(p[dst]!=-2);
   string s;
   while(p[dst]>=0){s+=CH[action[dst]];dst=p[dst];}
   reverse(s.begin(),s.end());return s;
 }

 int at(int src,string_view literal)const{
   for(char c:literal){int k=CH.find(c);assert(k<3);src=base[src][k];}
   return src;
 }
};
struct SemanticAtlas {
    const World& w;
    unordered_map<string,vector<uint16_t>> transforms;
    unordered_map<uint64_t,vector<string>> representatives;
    array<int,1600> max_ff{};
    int cap_ff=1;
    long long maps=0,prefix_moves=0,eq_checks=0,duplicates=0,shorter=0;
    SemanticAtlas(const World& ww):w(ww){
        for(int v=0;v<w.V;++v){
            int u=v;
            while(w.base[u][0]!=u){++max_ff[v];u=w.base[u][0];}
            cap_ff=max(cap_ff,max_ff[v]);
        }
        transforms.reserve(3000);
    }
    string normalize(string_view text)const{
        string s;
        for(size_t i=0;i<text.size();){
            if(text[i]=='F'){
                size_t j=i;while(j<text.size()&&text[j]=='F')++j;
                s.append(min(size_t(cap_ff),j-i),'F');i=j;
            }else{
                int d=0;
                while(i<text.size()&&text[i]!='F'){assert(text[i]=='R'||text[i]=='L');d+=text[i++]=='R'?1:3;}
                switch(d%4){case 1:s+='R';break;case 2:s+="RR";break;case 3:s+='L';}
            }
        }
        return s;
    }
    const vector<uint16_t>& apply(const string& s){
        auto it=transforms.find(s);
        if(it!=transforms.end())return it->second;
        vector<uint16_t> arr(w.V);
        int upto=0;
        // Longest prefix already cached. No new intermediate maps needed.
        for(int i=int(s.size())-1;i>0;--i){
            auto j=transforms.find(s.substr(0,i));
            if(j!=transforms.end()){upto=i;arr=j->second;break;}
        }
        if(!upto)iota(arr.begin(),arr.end(),uint16_t(0));
        prefix_moves+=upto; ++maps;
        for(int j=upto;j<int(s.size());++j){
            const int z=CH.find(s[j]);
            assert(z<3);
            for(int i=0;i<w.V;++i)arr[i]=w.base[arr[i]][z];
        }
        return transforms.emplace(s,move(arr)).first->second;
    }
    static uint64_t fingerprint(const vector<uint16_t>& m){
        uint64_t h=0x9e3779b185ebca87ULL;
        for(int x:m)h=(h^uint64_t(x+1))*0x100000001b3ULL;
        return h;
    }
    bool fresh(const string& s){
        const auto& map=apply(s);
        auto& group=representatives[fingerprint(map)];
        for(string& prior:group){
            ++eq_checks;
            if(apply(prior)!=map)continue;
            if(prior.size()<=s.size()){++duplicates;return false;}
            prior=s;++shorter;return true;
        }
        group.push_back(s);
        return true;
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

 // Product graph's before-registration layer is the shared plain BFS.
 // All blue-layer seed costs have the same dictionary literal charge.
 array<U,1600> startup;
 array<int16_t,1600> start_predecessor;
 array<uint8_t,1600> start_move;
 mutable array<array<C,4>,40> carry_cache{};
 mutable array<array<int16_t,4>,40> carry_site{};
 mutable array<uint8_t,40> carry_ready{};
 bool late_enabled=!AHC066_SELECTIVE;
 int late_probed_first=-1;
 void maybe_enable_late(){
    if constexpr(AHC066_DELAY>=2&&AHC066_SELECTIVE){
       if(late_enabled||order.empty()||order.front()==late_probed_first)return;
       late_probed_first=order.front();
       late_enabled=true;const C trial=eval(order);
       if(pair{int((trial&EXMASK)>C(w.T)),trial}<pair{int((best&EXMASK)>C(w.T)),best})
          best=trial;
       else late_enabled=false;
    }
 }
 void install_later(){
    startup.fill(INF);
    int q[2][1600];int on=0,size=0,src=0;
    for(int step=0;src<w.V||size;++step){
       // Insert all fresh seeds of this depth before progressing to the next.
       while(src<w.V&&w.plain[w.plain_order[src]]==step){
          int u=w.plain_order[src++],v=g[u][3];
          if(startup[v]==INF){
             startup[v]=(U(step)<<KC)+step;start_predecessor[v]=int16_t(-1-u);q[on][size++]=v;
          }else if((startup[v]>>KC)==U(step)&&startup[v]>(U(step)<<KC)+step){
             startup[v]=(U(step)<<KC)+step;start_predecessor[v]=int16_t(-1-u);
          }
       }
       int z=0;
       for(int i=0;i<size;++i){
          const int u=q[on][i];const U du=startup[u];
          for(int a=0;a<4;++a){
             const int v=g[u][a];const U val=du+edge[a];
             if(startup[v]==INF){startup[v]=val;start_predecessor[v]=u;start_move[v]=a;q[on^1][z++]=v;}
             else if((startup[v]>>KC)==U(step+1)&&startup[v]>val){startup[v]=val;start_predecessor[v]=u;start_move[v]=a;}
          }
       }
       size=z;on^=1;
    }
 }
 C first_pickup(int dst)const{
    if constexpr(AHC066_DELAY>=1) return conv(startup[w.idPose[dst]])+code(len+2,len);
    return code(len+2,len)+conv(back(dst)[root]);
 }
 string start_route(int goal,int& site) const {
    if constexpr(AHC066_DELAY>=1){
       string s;int v=w.idPose[goal];
       while(start_predecessor[v]>=0){s+=CH[start_move[v]];v=start_predecessor[v];}
       reverse(s.begin(),s.end());site=-1-start_predecessor[v];
       return w.plain_route(0,site)+"M"+word+"M"+s;
    }else{
       site=0;string s="M"+word+"M";path(s,root,goal);return s;
    }
 }
 C late_pickup(int k,int j)const{
    if constexpr(AHC066_DELAY<2)return BIG;
    else{
       if(!late_enabled)return BIG;
       if(!carry_ready[k]){
          carry_ready[k]=1;const int b=4*(1+w.m+k);
          const int16_t* d=w.carry_dist.data()+k*w.V;
          array<int16_t,1600> source;
          array<uint16_t,1600> arrived;
          int arrived_n=0;
          if constexpr(AHC066_CARRY_GROUP){
             fill_n(source.begin(),w.V,-1);
             for(int u=0;u<w.V;++u){
                 const int v=g[u][3];
                 if(source[v]<0){arrived[arrived_n++]=v;source[v]=u;}
                 else if(d[u]<d[source[v]])source[v]=u;
             }
          }
          for(int h=0;h<4;++h){
             C best=BIG;int site=-1;auto target=back(b+h);
             if constexpr(AHC066_CARRY_GROUP)for(int i=0;i<arrived_n;++i){
                const int v=arrived[i],u=source[v];
                const C val=code(int(d[u])+len+4,int(d[u])+len+2)+conv(target[v]);
                if(pair{val,u}<pair{best,site})best=val,site=u;
             }
             else for(int u=0;u<w.V;++u){
                const C val=code(int(d[u])+len+4,int(d[u])+len+2)+conv(target[g[u][3]]);
                if(val<best)best=val,site=u;
             }
             carry_cache[k][h]=best;carry_site[k][h]=site;
          }
       }
       return carry_cache[k][j];
    }
 }
 string late_route(int k,int b,int& site)const{
    site=carry_site[k][b%4];
    int h=w.carry_head[k*w.V+site],a=w.idPose[4*(1+k)+h];
    string s=w.plain_route(0,a)+"S"+w.plain_route(a,site)+"M"+word+"M";
    path(s,g[site][3],b);return s+"S";
 }
 C initial_delivery(int t,int v)const{
    int a=4*(1+t),b=4*(1+w.m+t);
    C z=late_pickup(t,v);
    for(int h=0;h<4;++h)
       z=min(z,first_pickup(a+h)+d(a+h,b+v)+code(2,2));
    return z;
 }

 C best=BIG;
 int num=0;
 Nav(const World& world,string s,const vector<uint16_t>* transform=nullptr):
     w(world),word(move(s)),len(word.size()),root(transform?(*transform)[0]:w.at(0,word)),g(w.base),offs(w.V+1){
   for(int a=0;a<4;++a)edge[a]=(1U<<KC)+(a==3?len:1);
   for(int p=0;p<w.V;++p){
     g[p][3]=transform?(*transform)[p]:w.at(p,word);
     for(int j=0;j<4;++j)++offs[g[p][j]+1];
   }
   partial_sum(offs.begin(),offs.end(),offs.begin());rev.resize(offs.back());
   auto ow=offs;
   for(int p=0;p<w.V;++p)for(int j=0;j<4;++j)rev[ow[g[p][j]]++]={uint16_t(p),uint8_t(j)};
   cache(true);
   if constexpr(AHC066_DELAY>=1)install_later();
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

 using Block=array<array<C,4>,4>;
 mutable vector<Block> delivery_table;
 mutable vector<uint8_t> delivery_ready;
 const Block& block(int from,int to)const{
    if(delivery_ready.empty()){
      delivery_ready.resize(w.m*w.m);
      delivery_table.resize(w.m*w.m);
    }
    const int key=from*w.m+to;
    auto& mat=delivery_table[key];
    if(!delivery_ready[key]){
      delivery_ready[key]=1;
      const int a=4*(1+w.m+from),y=4*(1+w.m+to),x=4*(1+to);
      C in[4][4],carry[4][4];
      for(int i=0;i<4;++i)for(int j=0;j<4;++j)in[i][j]=d(a+i,x+j),carry[i][j]=d(x+i,y+j);
      for(int u=0;u<4;++u)for(int v=0;v<4;++v){
        C best=BIG;
        for(int h=0;h<4;++h)best=min(best,in[u][h]+carry[h][v]+code(2,2));
        mat[u][v]=best;
      }
    }
    return mat;
 }
 C fast_eval(const vector<int>& ord)const{
    C old[4],next[4];
    for(int i=0;i<4;++i)old[i]=initial_delivery(ord[0],i);
    for(int k=1;k<int(ord.size());++k){
      const auto& l=block(ord[k-1],ord[k]);
      for(int j=0;j<4;++j)
        next[j]=min(min(old[0]+l[0][j],old[1]+l[1][j]),min(old[2]+l[2][j],old[3]+l[3][j]));
      copy_n(next,4,old);
    }
    return *min_element(old,old+4);
 }
 C eval(const vector<int>& ord,Sol* sample=nullptr)const{
    if constexpr(AHC066_LINK)if(!sample)return fast_eval(ord);
    const auto p=stops(ord);
    C old[4]{};
    array<array<int,4>,80> pred{};
    for(int j=0;j<4;++j)old[j]=first_pickup(p[0]+j)+code(1,1);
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
        if constexpr(AHC066_DELAY>=2)if(t==1){
           C z=late_pickup(ord[0],j);
           if(z<next[j])next[j]=z,pred[t][j]=-1;
        }
      }
      copy_n(next,4,old);
    }
    int bestj=min_element(old,old+4)-old;
    C r=old[bestj];
    if(sample&&r<2*BIG && (r&EXMASK)<=C(w.T)&&(r>>EC)<=C(w.T)){
       int end[80];int site=-1;
       for(int t=p.size()-1;t>=0;--t){
          end[t]=p[t]+(bestj<0?0:bestj);
          if(bestj>=0)bestj=pred[t][bestj];
       }
       const bool late=pred[1][end[1]%4]<0;
       string ans;
       if(late)ans=late_route(ord[0],end[1],site);
       else ans=start_route(end[0],site)+"S";
       for(int t=late?2:1;t<int(p.size());++t){path(ans,w.idPose[end[t-1]],end[t]);ans+='S';}
       assert(ans.size()==r>>EC);
       *sample={move(ans),int(r&EXMASK),site,int(late)};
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
          if constexpr(AHC066_DELAY>=1)if(ord.empty()){
             C penalty=BIG;
             if(profile)for(int u=0;u<4;++u)penalty=min(penalty,first_pickup(a+u));
             for(int v=0;v<4;++v){
                 C y=initial_delivery(k,v)+(profile?penalty:0);
                 if(y<bv)bv=y,id=k,bh=b+v;
             }
             continue;
          }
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
static uint32_t random_window(uint32_t& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
using Row=array<C,4>;
static Row forward4(const Row& a,const Block& d){
    Row z;
    for(int i=0;i<4;++i)z[i]=min(min(a[0]+d[0][i],a[1]+d[1][i]),min(a[2]+d[2][i],a[3]+d[3][i]));
    return z;
}
static Row backward4(const Row& a,const Block& d){
    Row z;
    for(int i=0;i<4;++i)z[i]=min(min(a[0]+d[i][0],a[1]+d[i][1]),min(a[2]+d[i][2],a[3]+d[i][3]));
    return z;
}
C window_exact(const vector<int>& seq,int begin,int end,vector<int>* winning=nullptr)const{
    constexpr int K=6;
    const int k=end-begin,m=w.m;
    assert(0<=begin&&begin<end&&end<=m&&k<=K);
    array<Row,40> pre,suf;
    if(begin){
        for(int h=0;h<4;++h)pre[0][h]=initial_delivery(seq[0],h);
        for(int j=1;j<begin;++j)pre[j]=forward4(pre[j-1],block(seq[j-1],seq[j]));
    }
    if(end<m){
        suf[m-1].fill(0);
        for(int j=m-2;j>=end;--j)suf[j]=backward4(suf[j+1],block(seq[j],seq[j+1]));
    }
    array<array<Row,K>,1<<K> d;
    array<array<array<int8_t,4>,K>,1<<K> prev;
    for(int u=1;u<(1<<k);++u)for(int i=0;i<k;++i)if(u>>i&1)d[u][i].fill(BIG);
    for(int i=0;i<k;++i){
      if(begin)d[1<<i][i]=forward4(pre[begin-1],block(seq[begin-1],seq[begin+i]));
      else for(int h=0;h<4;++h)d[1<<i][i][h]=initial_delivery(seq[begin+i],h);
    }
    const int all=(1<<k)-1;
    for(int set=1;set<all;++set)for(int rem=set;rem;rem&=rem-1) {
      const int i=countr_zero(uint32_t(rem)),from=seq[begin+i];
      for(int b=all^set;b;b&=b-1){
        const int j=countr_zero(uint32_t(b)),part=set|(1<<j);
        const auto& link=block(from,seq[begin+j]);
        const auto& here=d[set][i];
        auto& next=d[part][j];
        for(int a=0;a<4;++a){
            const C src=here[a];
            for(int v=0;v<4;++v)if(src+link[a][v]<next[v]){
                next[v]=src+link[a][v];
                if(winning)prev[part][j][v]=4*i+a;
            }
        }
      }
    }
    C best=BIG;int bi=-1,bh=-1;
    for(int i=0;i<k;++i){
        Row goal{};if(end<m)goal=backward4(suf[end],block(seq[begin+i],seq[end]));
        for(int h=0;h<4;++h)if(d[all][i][h]+goal[h]<best)best=d[all][i][h]+goal[h],bi=i,bh=h;
    }
    if(winning){
        *winning=seq;int mask=all;
        for(int j=end-1;j>=begin;--j){
            (*winning)[j]=seq[begin+bi];
            int a=0;
            if(j>begin)a=prev[mask][bi][bh];
            mask^=1<<bi;bi=a/4;bh=a%4;
        }
    }
    return best;
}
static Block multiply(const Block& a,const Block& b){
    Block out{};
    for(int i=0;i<4;++i)out[i]=forward4(a[i],b);
    return out;
}
C gap_exact(const vector<int>& seq,const array<int,6>& slot,vector<int>* winning=nullptr)const{
    constexpr int k=6,all=(1<<k)-1;
    const int begin=slot[0],end=1+slot[k-1],m=seq.size();
    array<Row,40> pre,suf;
    if(begin){
      for(int h=0;h<4;++h)pre[0][h]=initial_delivery(seq[0],h);
      for(int j=1;j<begin;++j)pre[j]=forward4(pre[j-1],block(seq[j-1],seq[j]));
    }
    if(end<m){
      suf[m-1].fill(0);
      for(int j=m-2;j>=end;--j)suf[j]=backward4(suf[j+1],block(seq[j],seq[j+1]));
    }
    std::array<std::array<Block,k*k>,k> extension;
    std::array<int,k> middle{};
    for(int z=1;z<k;++z){
      const int x=slot[z-1]+1,y=slot[z]-1;
      if(x>y)continue;
      middle[z]=1;
      Block identity;
      for(int h=0;h<4;++h){identity[h].fill(BIG);identity[h][h]=0;}
      Block trans=identity;
      for(int i=x+1;i<=y;++i)trans=multiply(trans,block(seq[i-1],seq[i]));
      for(int i=0;i<k;++i){
          const Block left=multiply(block(seq[slot[i]],seq[x]),trans);
          for(int j=0;j<k;++j)if(i!=j)
            extension[z][i*k+j]=multiply(left,block(seq[y],seq[slot[j]]));
      }
    }
    array<array<Row,k>,1<<k> dp;
    array<array<array<int8_t,4>,k>,1<<k> prev;
    for(int u=1;u<=all;++u)for(int i=0;i<k;++i)if(u>>i&1)dp[u][i].fill(BIG);
    for(int i=0;i<k;++i){
      if(begin)dp[1<<i][i]=forward4(pre[begin-1],block(seq[begin-1],seq[slot[i]]));
      else for(int h=0;h<4;++h)dp[1<<i][i][h]=initial_delivery(seq[slot[i]],h);
    }
    for(int set=1;set<all;++set){
      const int l=popcount((unsigned)set);
      for(int rem=set;rem;rem&=rem-1){
        const int i=countr_zero((unsigned)rem);
        for(int b=all^set;b;b&=b-1){
          const int j=countr_zero((unsigned)b),part=set|(1<<j);
          const auto& link=middle[l]?extension[l][i*k+j]:block(seq[slot[i]],seq[slot[j]]);
          const auto& here=dp[set][i];
          auto& next=dp[part][j];
          for(int a=0;a<4;++a)for(int v=0;v<4;++v)if(here[a]+link[a][v]<next[v]){
              next[v]=here[a]+link[a][v];
              if(winning)prev[part][j][v]=4*i+a;
          }
        }
      }
    }
    C best=BIG;int bi=0,bh=0;
    for(int i=0;i<k;++i){
      Row goal{};if(end<m)goal=backward4(suf[end],block(seq[slot[i]],seq[end]));
      for(int h=0;h<4;++h)if(dp[all][i][h]+goal[h]<best)best=dp[all][i][h]+goal[h],bi=i,bh=h;
    }
    if(winning){
      *winning=seq;int mask=all;
      for(int j=k-1;j>=0;--j){
         (*winning)[slot[j]]=seq[slot[bi]];
         const int a=j?prev[mask][bi][bh]:0;
         mask^=1<<bi;bi=a/4;bh=a%4;
      }
    }
    return best;
}
int window_hill(int iterations,uint32_t& seed,Clock::time_point stop){
    const int m=order.size();
    const int len=min(6,m);
    if(len<3)return 0;
    int wins=0;
    vector<int> candidates(m-len+1);
    iota(candidates.begin(),candidates.end(),0);
    for(int j=0;j<iterations&&Clock::now()<stop;++j){
       const int a=random_window(seed)%candidates.size(),begin=candidates[a];
       vector<int> change;
       C now;
       if(AHC066_WINDOW>=3 && m>=8 && (AHC066_WINDOW==4||j%3==1)){
          const int x=random_window(seed)%(m-6),lo=x+4;
          const int tail=lo+random_window(seed)%(m-2-lo);
          const array<int,6> slots{x,x+1,x+2,tail,tail+1,tail+2};
          assert(slots.back()<m);
          now=gap_exact(order,slots,&change);
       }else now=window_exact(order,begin,begin+len,&change);
       if(pair{int((now&EXMASK)>C(w.T)),now}<pair{int((best&EXMASK)>C(w.T)),best}){
           assert(eval(change)==now);
           best=now;order=move(change);++wins;
       }
       if(j+1==iterations/2&&wins==0&&m>14)break;
    }
    return wins;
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
        if constexpr(AHC066_LINK){
           l=block(a,t);
           for(const auto& z:l)for(C x:z)lo=min(lo,x);
        }else for(int u=0;u<4;++u)for(int v=0;v<4;++v){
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
            C z=initial_delivery(t,v);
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
#define AHC066_MS 840
#endif
#ifndef AHC066_ARM
#define AHC066_ARM 6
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

#ifndef AHC066_FEEDBACK
#define AHC066_FEEDBACK 1
#endif
string expand_repr(const string& cmd){
   string all,mem,rec;
   bool recording=false;
   for(char c:cmd){
      if(c=='M'){if(recording)mem.swap(rec),rec.clear();recording=!recording;}
      else if(c=='P'){all+=mem;if(recording)rec+=mem;}
      else {all+=c;if(recording)rec+=c;}
   }
   return all;
}
vector<string> feedback_words(const string& src,const unordered_set<string>& tried){
   const string lit=expand_repr(src);
   struct Pattern {int last=-1,first=0,used=0,length=0;};
   unordered_map<uint32_t,Pattern> tries;tries.reserve(lit.size()*2);
   for(int i=0;i<int(lit.size());++i){
      uint32_t v=1;
      for(int j=i;j<min(i+14,int(lit.size()))&&lit[j]!='S';++j){
         v=(v<<2)|((lit[j]=='F')?0:(lit[j]=='R'?1:2));
         if(j<=i)continue;
         auto& a=tries[v];
         if(i>a.last){
            a.last=j;++a.used;
            if(a.used==1)a.first=i,a.length=j-i+1;
         }
      }
   }
   vector<pair<int,string>> ranks; ranks.reserve(64);
   for(const auto& [_,a]:tries)if(a.used>1){
      int gain=(a.used-1)*(a.length-1)-2;
      if(gain<=1)continue;
      string p=lit.substr(a.first,a.length);
      if(!tried.count(p))ranks.emplace_back(gain,p);
   }
   ranges::sort(ranks,greater<>());
   vector<string> out;
   for(int j=0;j<min(12,(int)ranks.size());++j)out.push_back(move(ranks[j].second));
   return out;
}

struct PoseTape {
    string lit;
    vector<uint16_t> pose;
    const World& w;
    vector<int> at, stamp;
    vector<C> on, off;
    long long checks=0;
    PoseTape(const World& world,const string& source):lit(expand_repr(source)),w(world),
        at(world.V),stamp(world.V),on(lit.size()+1),off(lit.size()+1){
        pose.resize(lit.size()+1);
        for(int i=0;i<int(lit.size());++i){
            char c=lit[i];
            const int a=c=='S'?3:int(CH.find(c));
            assert(a<4);
            pose[i+1]=world.base[pose[i]][a];
        }
    }
    // Exact in the fixed pose trace, with lexicographic (keys, expansion).
    // Each indexed suffix candidate reaches the same pose before the next S.
    C optimize(const vector<uint16_t>& moves,const string& word,Sol* ans=nullptr){
        const int n=lit.size();
        const int len=word.size();
        const C pay=code(1,1),play=code(1,len),reg=code(len+2,len);
        int phase=1;
        std::fill(stamp.begin(),stamp.end(),0);
        at[pose.back()]=n;stamp[pose.back()]=phase;
        on[n]=off[n]=0;
        vector<int> use,install;
        if(ans)use.assign(n,-1),install.assign(n,-1);
        for(int i=n-1;i>=0;--i){
            const int src=pose[i],dst=moves[src];
            on[i]=on[i+1]+pay;
            off[i]=off[i+1]+pay;
            int j=lit[i]!='S'&&stamp[dst]==phase?at[dst]:-1;
            if(j>=0&&on[i]>on[j]+play){
                on[i]=on[j]+play;if(ans)use[i]=j;
            }
            // A registration fixing the current pose can start before even
            // the very next swap. It never consumes that swap.
            if(src==dst&&(j<0||on[i]<=on[j]))j=i;
            if(j>=0&&off[i]>on[j]+reg){off[i]=on[j]+reg;if(ans)install[i]=j;}
            if(lit[i]=='S')++phase;
            if(stamp[src]!=phase||on[at[src]]>=on[i])at[src]=i,stamp[src]=phase;
        }
        ++checks;
        if(ans&&(off[0]&EXMASK)<=C(w.T)&&(off[0]>>EC)<=C(w.T)){
            string out;
            int phase=0,site=-1,swaps=0;
            for(int i=0;i<n;){
                if(!phase&&install[i]>=0){
                    out+="M"+word+"M";
                    site=pose[i];swaps=count(out.begin(),out.end(),'S');i=install[i];phase=1;
                }else if(phase&&use[i]>=0){out+='P';i=use[i];}
                else out+=lit[i++];
            }
            assert(out.size()==off[0]>>EC);
            *ans={move(out),int(off[0]&EXMASK),site,swaps};
        }
        return off[0];
    }
};
vector<string> semantic_pool(const World& w,const string& lit,const vector<string>& roots,uint32_t& seed){
    vector<string> out=roots;
    unordered_map<string,int> sub;
    const int n=lit.size();
    // Counts are only proposal ordering. Membership in the real DP is semantic.
    for(int i=0;i<n;++i){
        int t=i;string s;
        for(;t<min(n,i+16)&&lit[t]!='S';++t){
            s+=lit[t];
            if(s.size()>=3)++sub[s];
        }
    }
    vector<pair<int,string>> survey;
    survey.reserve(sub.size());
    for(auto& [s,c]:sub)survey.emplace_back(c*min(8,int(s.size()))+min(4,(int)s.size()),s);
    ranges::sort(survey,greater<>());
    for(int j=0;j<min(360,int(survey.size()));++j)out.push_back(move(survey[j].second));
    for(int k=0;k<min(9,int(roots.size()));++k)if(roots[k].size()>2)for(int q=0;q<10;++q){
        const auto& s=roots[k];
        string t=mutate_word(s,seed,q);
        if(t.size()>=2&&t.size()<=30)out.push_back(move(t));
    }
    return out;
}

struct TwoTape {
    const PoseTape& t;
    array<vector<C>,3> dp;
    array<vector<int>,3> jump;
    array<vector<uint8_t>,3> type;
    array<vector<int>,2> where,stamp;
    long long evals=0;
    explicit TwoTape(const PoseTape& tape):t(tape){
       const int n=t.lit.size()+1;
       for(int k=0;k<3;++k)dp[k].resize(n),jump[k].resize(n),type[k].resize(n);
       for(int k=0;k<2;++k)where[k].resize(t.w.V),stamp[k].resize(t.w.V);
    }
    C run(const vector<uint16_t>& A,const vector<uint16_t>& B,
          const string& a,const string& b,Sol* answer=nullptr,int* changed=nullptr,int* nested=nullptr){
       const auto enc=encoded(a,b,true);
       const array<const vector<uint16_t>*,2> maps{&A,&B};
       const array<int,2> expanded{int(a.size()),int(b.size())};
       const array<string,2> record{"M"+a+"M","M"+enc+"M"};
       const array<C,2> pay{code(record[0].size(),expanded[0]),code(record[1].size(),expanded[1])};
       const C move=code(1,1);
       const int n=t.lit.size();
       int sep=1;
       for(int k=0;k<2;++k){fill(stamp[k].begin(),stamp[k].end(),0);where[k][t.pose.back()]=n;stamp[k][t.pose.back()]=sep;}
       for(int k=0;k<3;++k)dp[k][n]=0;
       for(int i=n-1;i>=0;--i){
          const int src=t.pose[i];
          for(int k=2;k>=0;--k){
             C best=dp[k][i+1]+move;int nx=i+1,kind=0;
             if(k&&t.lit[i]!='S'){
                const int dst=(*maps[k-1])[src];
                if(stamp[k-1][dst]==sep){
                    int j=where[k-1][dst];
                    const C x=dp[k][j]+code(1,expanded[k-1]);
                    if(x<best)best=x,nx=j,kind=1;
                }
             }
             if(k<2){
                const int dst=(*maps[k])[src];
                int j=t.lit[i]!='S'&&stamp[k][dst]==sep?where[k][dst]:-1;
                if(src==dst&&(j<0||dp[k+1][i]<=dp[k+1][j]))j=i;
                if(j>=0&&dp[k+1][j]+pay[k]<best)best=dp[k+1][j]+pay[k],nx=j,kind=2;
             }
             dp[k][i]=best;
             if(answer)jump[k][i]=nx,type[k][i]=kind;
          }
          if(t.lit[i]=='S')++sep;
          for(int k=0;k<2;++k)if(stamp[k][src]!=sep||dp[k+1][where[k][src]]>=dp[k+1][i]){
              where[k][src]=i;stamp[k][src]=sep;
          }
       }
       ++evals;
       const C best=dp[0][0];
       if(answer&&(best&EXMASK)<=C(t.w.T)&&(best>>EC)<=C(t.w.T)){
           string out;int k=0,swaps=0,site=-1,switch_pos=-1,carry=0;
           for(int i=0;i<n;){
               const int j=jump[k][i],kind=type[k][i];
               if(kind==0)out+=t.lit[i],carry+=t.lit[i]=='S';
               if(kind==1)out+='P';
               if(kind==2){
                   out+=record[k];
                   if(!k){site=t.pose[i];swaps=carry;}
                   else switch_pos=i;
                   ++k;
               }
               i=j;
           }
           assert(out.size()==best>>EC);
           if(changed)*changed=switch_pos;
           if(nested)*nested=switch_pos<0?0:count(enc.begin(),enc.end(),'P');
           *answer={std::move(out),int(best&EXMASK),site,swaps};
       }
       return best;
    }
};

struct ProductSynthesis {
    const World& w;
    vector<array<int,4>> pred;
    vector<uint8_t> pred_count;
    vector<uint32_t> seen;
    vector<uint8_t> depth;
    vector<uint32_t> previous;
    uint32_t epoch=0;
    long long nodes=0,queries=0,found=0;
    explicit ProductSynthesis(const World& ww):w(ww),pred(w.V),pred_count(w.V),
        seen(size_t(w.V)*w.V),depth(size_t(w.V)*w.V),previous(size_t(w.V)*w.V){
        for(int i=0;i<w.V;++i)for(int a=0;a<3;++a){
            const int v=w.base[i][a];
            assert(pred_count[v]<4);
            pred[v][pred_count[v]++]=i;
        }
    }
    vector<int16_t> reverse_distance(int target)const{
        vector<int16_t> d(w.V,-1);
        array<int,1600> q;
        int head=0,tail=1;
        q[0]=target;d[target]=0;
        while(head<tail){
            const int v=q[head++];
            for(int j=0;j<pred_count[v];++j){
                int u=pred[v][j];
                if(d[u]<0){d[u]=d[v]+1;q[tail++]=u;}
            }
        }
        return d;
    }
    string solve(int a,int u,int b,int v,int maxdepth,int cap,Clock::time_point end) {
        ++queries;
        if(((u-a)&3)!=((v-b)&3))return {};
        const int state=a*w.V+b,dest=u*w.V+v;
        if(state==dest)return {};
        const auto x=reverse_distance(u),y=reverse_distance(v);
        if(max(x[a],y[b])>maxdepth)return {};
        ++epoch;
        struct Item {int f,h,id,d;};
        auto comparator=[](Item a,Item b){return tuple(a.f,a.h,a.id)>tuple(b.f,b.h,b.id);};
        priority_queue<Item,vector<Item>,decltype(comparator)> q(comparator);
        const int h=max(x[a],y[b]);
        q.push({h,h,state,0});seen[state]=epoch;depth[state]=0;
        int n=0;
        while(!q.empty()&&n<cap){
            if((n&63)==0&&Clock::now()>=end)break;
            const auto e=q.top();q.pop();
            if(depth[e.id]!=e.d)continue;
            ++n;++nodes;
            if(e.id==dest){
                string out;
                for(int s=dest;s!=state;s=previous[s]>>2)out+=CH[previous[s]&3];
                reverse(out.begin(),out.end());++found;return out;
            }
            if(e.d==maxdepth)continue;
            const int i=e.id/w.V,j=e.id%w.V;
            for(int d=0;d<3;++d){
                const int r=w.base[i][d],s=w.base[j][d],state=r*w.V+s,k=e.d+1,x0=max(x[r],y[s]);
                if(k+x0>maxdepth||(seen[state]==epoch&&depth[state]<=k))continue;
                seen[state]=epoch;depth[state]=k;previous[state]=(e.id<<2)|d;
                q.push({k+x0,x0,state,k});
            }
        }
        return {};
    }
};
vector<string> pair_synthesis(ProductSynthesis& p,const PoseTape& t,Clock::time_point end,uint32_t& seed){
    struct Entry{int i,j,n;};
    unordered_map<int,vector<Entry>> buckets;
    const int n=t.lit.size();
    for(int i=0;i<n;++i){
        const int pose=t.pose[i],d=pose%4,ax=pose/4%t.w.n,ay=pose/4/t.w.n;
        for(int j=i;j<min(i+17,n)&&t.lit[j]!='S';++j){
            if(j-i<5)continue;
            const int v=t.pose[j+1],x=v/4%t.w.n-ax,y=v/4/t.w.n-ay;
            const int fw=d==0?x:d==1?y:d==2?-x:-y;
            const int sideways=d==0?y:d==1?-x:d==2?-y:x;
            if(abs(fw)+abs(sideways)<=2)continue;
            const int key=(fw+20)*164+(sideways+20)*4+((v-pose)&3);
            auto& q=buckets[key];
            if(q.size()<10)q.push_back({i,j+1,j-i+1});
        }
    }
    vector<tuple<int,int,int,int,int>> pairs;
    for(auto& [_,bucket]:buckets)if(bucket.size()>1){
        int best=0;tuple<int,int,int,int,int> item;
        for(int i=0;i<int(bucket.size());++i)for(int j=0;j<i;++j){
            auto a=bucket[i],b=bucket[j];
            if(a.i<b.j&&b.i<a.j)continue;
            if(t.pose[a.i]==t.pose[b.i])continue;
            if(t.lit.compare(a.i,a.n,t.lit,b.i,b.n)==0)continue;
            const int merit=2*min(a.n,b.n)+min(3,abs(a.n-b.n));
            if(merit>best)best=merit,item={-merit,a.i,a.j,b.i,b.j};
        }
        if(best)pairs.push_back(item);
    }
    sort(pairs.begin(),pairs.end());
    vector<string> out;
    int tries=0;
    for(auto [_,a,u,b,v]:pairs){
        if(Clock::now()>=end||tries++>=26)break;
        const int len=max(u-a,v-b);
        string word=p.solve(t.pose[a],t.pose[u],t.pose[b],t.pose[v],min(22,len),4800,end);
        if(word.size()>=2)out.push_back(move(word));
    }
    // Also vary the access point from which the paired phrase starts or ends.
    if(out.size()>18)out.resize(18);
    return out;
}

struct ServiceTable {
    struct Image {uint16_t pose,one=65535,two=65535;};
    string word;
    int count=0;
    vector<Image> image;
    ServiceTable(const World& w,string s):word(move(s)),image(w.V){
       count=std::count(word.begin(),word.end(),'S');
       assert(count<=2);
       for(int i=0;i<w.V;++i){
           int u=i,j=0;
           for(char c:word)if(c=='S'){
               if(j++==0)image[i].one=u/4;
               else image[i].two=u/4;
           }else u=w.base[u][CH.find(c)];
           image[i].pose=u;
       }
    }
};
struct ServiceTape {
    const PoseTape& t;
    vector<int> nswap,locations;
    array<vector<int>,2> where,stamp;
    array<vector<C>,3> dp;
    array<vector<int>,3> next;
    array<vector<uint8_t>,3> via;
    int epoch=0;
    long long trials=0;
    explicit ServiceTape(const PoseTape& base):t(base){
       const int n=t.lit.size();
       nswap.resize(n+1);
       for(int j=0;j<n;++j){
          if(t.lit[j]=='S')locations.push_back(t.pose[j]/4);
          nswap[j+1]=locations.size();
       }
       const int m=t.w.V*(locations.size()+1);
       for(int k=0;k<2;++k)where[k].resize(m),stamp[k].resize(m);
       for(int k=0;k<3;++k)dp[k].resize(n+1),next[k].resize(n+1),via[k].resize(n+1);
    }
    C run(const ServiceTable& a,const ServiceTable& b,Sol* out=nullptr,int* changes=nullptr,int* nested=nullptr){
       ++epoch;++trials;
       const array<const ServiceTable*,2> bank{&a,&b};
       const string nest=encoded(a.word,b.word,true);
       const array<string,2> record{"M"+a.word+"M","M"+nest+"M"};
       const array<C,2> pay{code(record[0].size(),a.word.size()),code(record[1].size(),b.word.size())};
       const int n=t.lit.size(),V=t.w.V;
       const int terminal=nswap.back()*V+t.pose.back();
       for(int j=0;j<3;++j)dp[j][n]=0;
       for(int j=0;j<2;++j)stamp[j][terminal]=epoch,where[j][terminal]=n;
       const auto dest=[&](int k,int i){
          const auto& x=bank[k]->image[t.pose[i]];
          const int stage=nswap[i], cnt=bank[k]->count;
          if(stage+cnt>int(locations.size()))return -1;
          if(cnt&&x.one!=locations[stage])return -1;
          if(cnt==2&&x.two!=locations[stage+1])return -1;
          return (stage+cnt)*V+x.pose;
       };
       for(int i=n-1;i>=0;--i){
          const int here=nswap[i]*V+t.pose[i];
          const array<int,2> to{dest(0,i),dest(1,i)};
          for(int k=2;k>=0;--k){
             C best=dp[k][i+1]+code(1,1);int pos=i+1,how=0;
             if(k && to[k-1]>=0 && stamp[k-1][to[k-1]]==epoch){
                const int j=where[k-1][to[k-1]];
                const C z=dp[k][j]+code(1,bank[k-1]->word.size());
                if(z<best)best=z,pos=j,how=1;
             }
             if(k<2&&to[k]>=0){
                int j=stamp[k][to[k]]==epoch?where[k][to[k]]:-1;
                if(to[k]==here&&(j<0||dp[k+1][i]<=dp[k+1][j]))j=i;
                if(j>=0&&dp[k+1][j]+pay[k]<best)best=dp[k+1][j]+pay[k],pos=j,how=2;
             }
             dp[k][i]=best;
             if(out)next[k][i]=pos,via[k][i]=how;
          }
          for(int k=0;k<2;++k)if(stamp[k][here]!=epoch||dp[k+1][i]<=dp[k+1][where[k][here]])
              stamp[k][here]=epoch,where[k][here]=i;
       }
       const C value=dp[0][0];
       if(out&&(value&EXMASK)<=C(t.w.T)&&(value>>EC)<=C(t.w.T)){
          string ans;int k=0,site=-1,ns=0,switch_id=-1;
          for(int i=0;i<n;){
             int j=next[k][i];
             switch(via[k][i]){
             case 0:ans+=t.lit[i];break;
             case 1:ans+='P';break;
             case 2:
                if(k==0)site=t.pose[i],ns=nswap[i];
                else switch_id=i;
                ans+=record[k++];
                break;
             }
             i=j;
          }
          assert(ans.size()==value>>EC);
          if(changes)*changes=switch_id;
          if(nested)*nested=switch_id<0?0:count(nest.begin(),nest.end(),'P');
          *out={move(ans),int(value&EXMASK),site,ns};
       }
       return value;
    }
};
vector<string> service_pool(const PoseTape& tape,const vector<string>& roots){
    vector<string> out;
    unordered_set<string> tried;
    auto add=[&](string q){if(q.size()>=3&&q.size()<=25&&tried.insert(q).second)out.push_back(move(q));};
    for(int j=0;j<min(12,int(roots.size()));++j){
       add(roots[j]+"S");add("S"+roots[j]);
    }
    unordered_map<string,int> hot;
    for(int i=0;i<int(tape.lit.size());++i){
         int seen=0;string word;
         for(int j=i;j<min(int(tape.lit.size()),i+18);++j){
             word+=tape.lit[j];seen+=tape.lit[j]=='S';
             if(seen>1)break;
             if(j-i>=2&&seen==1)++hot[word];
         }
    }
    vector<pair<int,string>> guess;
    for(auto& [s,n]:hot)if(n>1)guess.emplace_back((n-1)*int(s.size()-1),s);
    ranges::sort(guess,greater<>());
    for(int j=0;j<min(32,int(guess.size()));++j)add(std::move(guess[j].second));
    return out;
}

#ifndef AHC066_NO_MAIN
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  const auto begun=Clock::now();
  const auto hard_stop=begun+chrono::milliseconds(AHC066_MS);
  const auto stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH?AHC066_PATCH_MS:AHC066_SERVICE?55:0);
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
  unique_ptr<SemanticAtlas> atlas;
  if constexpr(AHC066_SEMANTIC||AHC066_TRACE_PATCH)atlas=make_unique<SemanticAtlas>(w);
  vector<unique_ptr<Nav>> top;
  uint32_t x=21982191;
  int graphs=0,pairs=0,swinners=0,nestwins=0,beams=0,mutants=0;
  int nextDict=0,transfer_tries=0,transfer_wins=0;
  const auto switch_at=begun+chrono::milliseconds(AHC066_MS*54/100);
  auto navcmp=[](auto& a,auto& b){return pair{int((a->best&EXMASK)>C(a->w.T)),a->best}<pair{int((b->best&EXMASK)>C(b->w.T)),b->best};};
  auto submit=[&](Nav& a){
     a.maybe_enable_late();
     Sol z;
     a.eval(a.order,&z);
     out.accept(move(z),-1,0,a.word,"-");
  };
  auto build=[&](int i,int effort){
     const auto seed=rn(x);
     const vector<uint16_t>* transform=nullptr;
     string word=dict[i];
     if constexpr(AHC066_SEMANTIC){
         word=atlas->normalize(word);
         if(word.size()<2&&!top.empty())return;
         if(!atlas->fresh(word)&&!top.empty())return;
         transform=&atlas->apply(word);
     }
     ++graphs;
     auto a=make_unique<Nav>(w,move(word),transform);
     a->num=i;
     if constexpr(AHC066_TRANSFER){
         a->refine(seed,0,stop);
         const auto okay=[&](C z){return pair{int((z&EXMASK)>C(w.T)),z};};
         int advanced=0;
         for(int j=0;j<min(int(top.size()),AHC066_TRANSFER==2?6:3);++j){
             if(Clock::now()>=stop)break;
             const auto& source=top[j]->order;
             const C v=a->eval(source);
             ++transfer_tries;
             if(okay(v)<okay(a->best)){
                 a->best=v;a->order=source;advanced=1;
             }
         }
         transfer_wins+=advanced;
     }
     a->refine(seed,effort,stop);
     submit(*a);
     top.push_back(move(a));stable_sort(top.begin(),top.end(),navcmp);
     if(top.size()>7)top.pop_back();
  };
  const int initialCount=min(int(dict.size()),6);
  for(;nextDict<initialCount && (nextDict==0||Clock::now()<switch_at);++nextDict)
      build(nextDict,250);
  int oldRound=0,feedbacks=0,window_wins=0,windows=0;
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
      string last_learn;
      vector<string> proposed;
      size_t next_learn=0;
      for(int trial=0;Clock::now()<stop;++trial){
         if constexpr(AHC066_FEEDBACK==1){
             if(trial%6==3 && Clock::now()<stop){
                 if(last_learn!=out.best.cmd&&(next_learn==proposed.size()||trial%18==3)){
                   last_learn=out.best.cmd;proposed=feedback_words(last_learn,visited);next_learn=0;
                 }
                 while(next_learn<proposed.size()&&!visited.insert(proposed[next_learn]).second)++next_learn;
                 if(next_learn<proposed.size()){
                     dict.push_back(proposed[next_learn++]);build(dict.size()-1,420);++feedbacks;continue;
                 }
             }
         }
         if(AHC066_ARM!=5&&!top.empty()&&trial%4==1){
           auto& a=*top[(trial/4)%min(size_t(5),top.size())];
           if constexpr(AHC066_ARM==7)a.refine(rn(x),950,stop);
           else if(AHC066_WINDOW&&(AHC066_WINDOW==2||trial%8==1)){
              ++windows;window_wins+=a.window_hill(9+(trial/4)%4,x,stop);
           }else {a.task_beam(12+14*((trial/4)%3),trial/4%3,stop);++beams;}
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
  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0,two_evals=0,service_evals=0,service_wins=0;
  if constexpr(AHC066_SERVICE){
     const int old=out.best.cmd.size();
     PoseTape tape(w,out.best.cmd);
     ServiceTape eval(tape);
     vector<string> roots;
     if(out.A!="-"&&out.A.find('S')==string::npos)roots.push_back(out.A);
     for(const auto& q:top)if(find(roots.begin(),roots.end(),q->word)==roots.end())roots.push_back(q->word);
     const string literal=expand_repr(out.best.cmd);
     if(roots.empty())roots.push_back("FFF");
     auto words=service_pool(tape,roots);
     vector<ServiceTable> aa;
     for(auto& x:roots)aa.emplace_back(w,x);
     C current=code(out.best.cmd.size(),out.best.exp);
     int best_root=-1;string best_service;
     for(const auto& word:words){
        if(Clock::now()>=hard_stop-chrono::milliseconds(2))break;
        ServiceTable b(w,word);
        for(int i=0;i<min(6,int(aa.size()));++i){
           if(Clock::now()>=hard_stop-chrono::milliseconds(2))break;
           const C v=eval.run(aa[i],b);
           if(v<current&&(v&EXMASK)<=C(w.T)&&(v>>EC)<=C(w.T))
               current=v,best_root=i,best_service=word;
        }
     }
     service_evals=eval.trials;
     if(best_root>=0){
        ServiceTable b(w,best_service);Sol plan;int point=-1,nest=0;
        const auto v=eval.run(aa[best_root],b,&plan,&point,&nest);
        assert(v==current);
        service_wins=out.accept(move(plan),point,nest,aa[best_root].word,point>=0?best_service:"-");
        tape_improve=old-out.best.cmd.size();
     }
  }
  long long synth_queries=0,synth_found=0,synth_nodes=0;
  if constexpr(AHC066_TRACE_PATCH){
     const string original=out.best.cmd;
     const int original_keys=out.best.cmd.size();
     PoseTape tape(w,original);
     vector<string> roots;
     for(auto& q:top)roots.push_back(q->word);
     for(int i=0;i<min(120,(int)dict.size());++i)roots.push_back(dict[i]);
     vector<string> pool=semantic_pool(w,tape.lit,roots,x);
     if constexpr(AHC066_SYNTHESIS){
         ProductSynthesis synth(w);
         auto extra=pair_synthesis(synth,tape,min(hard_stop-chrono::milliseconds(30),Clock::now()+chrono::milliseconds(20)),x);
         synth_queries=synth.queries;synth_found=synth.found;synth_nodes=synth.nodes;
         pool.insert(pool.begin(),extra.begin(),extra.end());
     }
     unordered_set<string> seen;
     C best=code(out.best.cmd.size(),out.best.exp);
     string chosen;
     vector<pair<C,string>> singles;
     const auto tape_stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH==3?30:AHC066_TRACE_PATCH==2?19:2);
     for(const auto& old:pool){
        if(Clock::now()>=tape_stop)break;
        const string word=atlas->normalize(old);
        if(word.size()<2||!seen.insert(word).second)continue;
        if(!atlas->fresh(word)&&find(roots.begin(),roots.end(),old)==roots.end())continue;
        const auto& table=atlas->apply(word);
        const C z=tape.optimize(table,word);
        if(AHC066_TRACE_PATCH==3 && (z&EXMASK)<=C(w.T))singles.emplace_back(z,word);
        if(z<best&& (z&EXMASK)<=C(w.T)&&(z>>EC)<=C(w.T))best=z,chosen=word;
     }
     tape_checks=tape.checks;
     if(!chosen.empty()){
        Sol sol;
        const auto& g=atlas->apply(chosen);
        assert(tape.optimize(g,chosen,&sol)==best);
        tape_win=out.accept(move(sol),-1,0,chosen,"-");
        tape_improve=original_keys-out.best.cmd.size();
        if constexpr(AHC066_TRACE_PATCH==2)if(Clock::now()<hard_stop-chrono::milliseconds(4)){
           Nav nav(w,chosen,&g);
           if(!top.empty())nav.order=top[0]->order,nav.best=nav.eval(nav.order);
           nav.refine(rn(x),650,hard_stop);
           if(Clock::now()<hard_stop-chrono::milliseconds(2))nav.task_beam(20,1,hard_stop);
           Sol out2;nav.eval(nav.order,&out2);
           reordered=out.accept(move(out2),-1,0,chosen,"-");
        }
     }
     if constexpr(AHC066_TRACE_PATCH==3){
        if(singles.size()>=2&&Clock::now()<hard_stop){
          sort(singles.begin(),singles.end());
          singles.resize(min(size_t(12),singles.size()));
          TwoTape tw(tape);pair<int,int> wins{-1,-1};
          C value=code(out.best.cmd.size(),out.best.exp);
          for(int gap=1;gap<=2*int(singles.size())-2;++gap)for(int i=0;i<int(singles.size());++i){
             const int j=gap-i;
             if(j<0||j>=int(singles.size())||j==i||Clock::now()>=hard_stop-chrono::milliseconds(2))continue;
             const auto& a=singles[i].second;const auto& b=singles[j].second;
             const auto& ma=atlas->apply(a);const auto& mb=atlas->apply(b);
             if(ma==mb)continue;
             const C q=tw.run(ma,mb,a,b);
             if(q<value&&(q&EXMASK)<=C(w.T)&&(q>>EC)<=C(w.T))value=q,wins={i,j};
          }
          two_evals=tw.evals;
          if(wins.first>=0){
             const auto& a=singles[wins.first].second;const auto& b=singles[wins.second].second;
             Sol patch;int site=-1,nest=0;
             const auto& ma=atlas->apply(a);const auto& mb=atlas->apply(b);
             const auto q=tw.run(ma,mb,a,b,&patch,&site,&nest);assert(q==value);
             reordered=out.accept(move(patch),site,nest,a,site>=0?b:"-");
             tape_improve=original_keys-out.best.cmd.size();
          }
        }
     }
  }
  assert(int(out.best.cmd.size())<=w.T&&out.best.exp<=w.T);
  cerr<<"case_score="<<out.best.cmd.size()<<" exp="<<out.best.exp<<" before="<<before
      <<" feedbacks="<<feedbacks<<" windows="<<windows<<" window_wins="<<window_wins
      <<" transfer_tries="<<transfer_tries<<" transfer_wins="<<transfer_wins<<" graphs="<<graphs<<" beams="<<beams<<" mutants="<<mutants<<" pairs="<<pairs<<" switched="<<out.switches<<" nested="<<out.nested
      <<" reg_site="<<out.best.reg_site<<" pre_swaps="<<out.best.pre_swaps<<" site="<<out.site<<" wordA="<<out.A<<" wordB="<<out.B<<" swinners="<<swinners<<" nestwins="<<nestwins
      <<" tape_checks="<<tape_checks<<" tape_win="<<tape_win<<" tape_improve="<<tape_improve<<" reordered="<<reordered<<" two_evals="<<two_evals<<" synth_queries="<<synth_queries<<" synth_found="<<synth_found<<" synth_nodes="<<synth_nodes<<" service_evals="<<service_evals<<" service_wins="<<service_wins
      <<" transform_maps="<<(atlas?atlas->maps:0)<<" semantic_eq="<<(atlas?atlas->eq_checks:0)
      <<" semantic_dups="<<(atlas?atlas->duplicates:0)<<" semantic_shorter="<<(atlas?atlas->shorter:0)<<"\n";
  for(char c:out.best.cmd)cout<<c<<'\n';
  return 0;
}


#endif
