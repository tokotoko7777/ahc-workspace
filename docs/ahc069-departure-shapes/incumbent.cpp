// base.hpp
#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <queue>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#if !defined(AHC069_NO_MOVES) && !defined(AHC069_NO_RESERVE) && !defined(AHC069_RESERVE_RELEASES)
#ifndef AHC069_RESERVE_STATIC
#define AHC069_RESERVE_STATIC
#endif
#endif

using Clock=std::chrono::steady_clock;
using U=uint64_t;
struct Region {
    int orientation=0,row=0,col=0,w=0,h=0,tail=0;
    bool top=false,right=false;
    int length=0;
};
struct Guest {
    int end{},size{},value{},worst{};
    std::vector<int> cells;
};
struct Park {
    int N,M,free=0,capacity=0;
    double observed_len=0,observed_area=0,observed_density=0;
    double R;
    double last_cutoff=0.;
    U limit;
    std::array<std::array<U,50>,2> blocked{};
    std::vector<Guest> groups;
    std::priority_queue<std::pair<int,int>,std::vector<std::pair<int,int>>,std::greater<>> ends;
    long long receipts=0;
    int moved=0;
    Clock::time_point deadline=Clock::now()+std::chrono::milliseconds(1580);

    static U bits(int n) { return n ? (U(1)<<n)-1 : 0; }
    void set(int cell,bool value) {
        const int x=cell/N,y=cell%N;
        U bx=U(1)<<x,by=U(1)<<y;
        if(value) blocked[0][x]|=by,blocked[1][y]|=bx;
        else blocked[0][x]&=~by,blocked[1][y]&=~bx;
    }
    int contact(int mode,int x,int y,int w,int h) const {
        if(w==0 || h==0) return 0;
        const auto line=[&](int type,int p,int left,int width) {
            if(p<0 || p>=N) return width;
            return std::popcount((blocked[type][p]>>left)&bits(width));
        };
        return line(mode,x-1,y,w)+line(mode,x+h,y,w)
              +line(1-mode,y-1,x,h)+line(1-mode,y+w,x,h);
    }
    Region find(int P,const std::array<std::array<U,50>,2>* affine=nullptr,const Region* exclude=nullptr,int radius=0) const {
        Region best;
        int record=1<<30;
        if(free<P) return best;
        int mid=int(std::sqrt(P));
        for(int mode=0;mode<2;++mode) {
            std::array<std::array<U,50>,20> runs{};
            const int hi=std::min(P,mid+3);
            for(int r=0;r<N;++r) {
                U available=limit^blocked[mode][r];
                runs[1][r]=available;
                for(int u=2;u<=hi;++u) runs[u][r]=runs[u-1][r]&(available>>(u-1));
            }
            for(int w=std::max(2,mid-2);w<=hi;++w) {
                int h=(P+w-1)/w,tail=P-w*(h-1);
                const int l=2*(w+h);
                if(best.length && l>best.length) continue;
                for(int x=0;x+h<=N;++x) for(int t=0;t<=(tail!=w);++t) {
                    const int row=x+(t ? 1 : 0),last=t ? x : x+h-1;
                    U run=limit;
                    for(int j=row;j<row+h-1 && run;++j) run&=runs[w][j];
                    if(!run) continue;
                    for(int side=0;side<=(tail!=w);++side) {
                        const int shift=side ? w-tail : 0;
                        for(U fit=run & (runs[tail][last]>>shift);fit;fit&=fit-1) {
                            int y=std::countr_zero(fit);
                            if(exclude){
                                int a=exclude->orientation?exclude->col:exclude->row;
                                int b=exclude->orientation?exclude->row:exclude->col;
                                int nx=mode?y:x,ny=mode?x:y;
                                if(abs(nx-a)+abs(ny-b)<=radius)continue;
                            }
                            int value=128*l-contact(mode,row,y,w,h-1)-contact(mode,last,y+shift,tail,1);
                            if(affine){
                                auto cc=[&](int d,int r,int q,int len){
                                    if(r<0||r>=N)return 0;
                                    return std::popcount(((*affine)[d][r]>>q)&bits(len));
                                };
                                auto edge=[&](int x,int y,int w,int h){
                                    if(h<=0||w<=0)return 0;
                                    return cc(mode,x-1,y,w)+cc(mode,x+h,y,w)+cc(1-mode,y-1,x,h)+cc(1-mode,y+w,x,h);
                                };
                                value=3*value-edge(row,y,w,h-1)-edge(last,y+shift,tail,1);
                            }
                            if(value<record) {
                                record=value;
                                best={mode,x,y,w,h,tail,bool(t),bool(side),l};
                            }
                        }
                    }
                }
            }
        }
        return best;
    }
    std::vector<int> cells(const Region& a) const {
        std::vector<int> out;
        if(!a.length) return out;
        const int ta=a.top ? a.row : a.row+a.h-1;
        for(int r=a.row;r<a.row+a.h;++r) {
            const int len=r==ta ? a.tail : a.w;
            const int offs=r==ta && a.right ? a.w-a.tail : 0;
            for(int c=a.col+offs;c<a.col+offs+len;++c)
                out.push_back(a.orientation==0 ? r*N+c : c*N+r);
        }
        return out;
    }
    void occupancy(const std::vector<int>& cells,bool use) {
        for(int c:cells) set(c,use);
        free+=use ? -int(cells.size()) : int(cells.size());
    }
    long long fee(const Guest& g,int perimeter) const {
        return std::llround(g.value*(4*std::sqrt(g.size)/perimeter));
    }
    long long moving(const Guest& g) const {
        return std::max(1LL,std::llround(g.value*R));
    }
    bool load() {
        if(!(std::cin>>N>>M>>R)) return false;
        groups.resize(M);limit=bits(N);
        for(int i=0;i<N;++i) {
            std::string s;std::cin>>s;
            for(int j=0;j<N;++j) if(s[j]=='#') set(i*N+j,true);
            else ++free;
        }
        capacity=free;
        return true;
    }
    void show(const std::vector<int>& cells) const {
        for(int p:cells) std::cout<<p/N<<' '<<p%N<<'\n';
    }
    bool reserve(int id,int now,int end,int n,int value,bool exact_release) {
        const double duration=end-now;
        const double density=value/(n*duration);
        bool reject=false;last_cutoff=0.;
        if(id>=32 && id+24<M) {
            constexpr int slices=6;
            std::array<int,slices> known{};
            const double tail=std::min(duration,double(100000-now));
            double cost=0.;
            const double mean_len=observed_len/id,mean_area=observed_area/id;
            const double rate=std::clamp((id+20.)/(now+2000.),.007,.014);
            for(int j=0;j<id;++j) if(!groups[j].cells.empty()) {
                for(int k=0;k<slices;++k) {
                    const double time=now+(k+.5)*tail/slices;
                    if(groups[j].end>time || !exact_release) known[k]+=groups[j].size;
                }
            }
            for(int k=0;k<slices;++k) {
                const double delta=(k+.5)*tail/slices;
                double future=.84*rate*mean_area*mean_len*(-std::expm1(-delta/mean_len));
                double utilization=(n+known[k]+future)/capacity;
                cost+=std::clamp((utilization-.68)/.51,0.,1.40);
            }
            last_cutoff=.94*(observed_density/id)*(cost/slices);
            reject=density<last_cutoff;
        }
        observed_area+=n;
        observed_len+=duration;
        observed_density+=std::min(4.,density);
        return reject;
    }
    void solve() {
        for(int id=0;id<M;++id) {
            int idx,now,end,size,value;
            if(!(std::cin>>idx>>now>>end>>size>>value) || idx!=id) return;
            while(!ends.empty() && ends.top().first<now) {
                int g=ends.top().second;ends.pop();
                occupancy(groups[g].cells,false);
                groups[g].cells.clear();
            }
            Guest& g=groups[id];
            g={end,size,value,0,{}};
            Region place;
            bool hold=false;
#ifdef AHC069_RESERVE_STATIC
            hold=reserve(id,now,end,size,value,false);
#elif defined(AHC069_RESERVE_RELEASES)
            hold=reserve(id,now,end,size,value,true);
#endif
            if(!hold && Clock::now()<deadline) place=find(size);
            int victim=-1,worst=0;
            std::vector<int> relocation;
#ifndef AHC069_NO_MOVES
            if(!hold && !place.length && free>=size && Clock::now()<deadline) {
                std::vector<int> shortlist;
                for(int j=0;j<id;++j) if(!groups[j].cells.empty() && groups[j].end>now+30 &&
                                           moving(groups[j])<value/3)
                    shortlist.push_back(j);
                auto key=[&](int j){return double(moving(groups[j]))/groups[j].size;};
                const int samples=std::min<int>(4,shortlist.size());
                std::partial_sort(shortlist.begin(),shortlist.begin()+samples,shortlist.end(),
                                  [&](int a,int b){return key(a)<key(b);});
                long long record=0;
                for(int k=0;k<samples && Clock::now()<deadline;++k) {
                    int j=shortlist[k];
                    auto& old=groups[j];
                    occupancy(old.cells,false);
                    Region newcomer=find(size);
                    if(newcomer.length) {
                        auto arrived=cells(newcomer);
                        occupancy(arrived,true);
                        Region moved_to=find(old.size);
                        occupancy(arrived,false);
                        if(moved_to.length) {
                            int loss=std::max(old.worst,moved_to.length);
                            long long gain=fee(g,newcomer.length)-moving(old)
                                           -(fee(old,old.worst)-fee(old,loss));
                            if(gain>record) {
                                record=gain;victim=j;place=newcomer;
                                relocation=cells(moved_to);worst=loss;
                            }
                        }
                    }
                    occupancy(old.cells,true);
                }
            }
#endif
            if(victim>=0) {
                auto& old=groups[victim];
                occupancy(old.cells,false);
                occupancy(relocation,true);
                receipts+=fee(old,worst)-fee(old,old.worst)-moving(old);
                old.cells=relocation;old.worst=worst;++moved;
                std::cout<<"1\n"<<victim<<'\n';show(relocation);
            } else std::cout<<"0\n";
            if(place.length) {
                g.worst=place.length;g.cells=cells(place);
                occupancy(g.cells,true);
                ends.push({end,id});receipts+=fee(g,g.worst);
                std::cout<<"Yes\n";show(g.cells);
            } else std::cout<<"No\n";
            std::cout.flush();
        }
        std::cerr<<"Raw score = "<<std::max(0LL,receipts)<<'\n';
    }
};

// policy.hpp
#include <bits/stdc++.h>
using namespace std;
#ifndef AHC069_ARM
#define AHC069_ARM 8
#endif
#ifndef AHC069_TIME
#define AHC069_TIME 685
#endif
constexpr int A=50,S=51;
using Mask=array<array<U,A>,2>;
struct Suggest {
   Region p;
   int t=0;
   array<int,2> v{-1,-1};
   long long bound=0;
};
struct Result {
   Region reg;
   vector<int> who;
   vector<vector<int>> dst;
   vector<int> length;
   long long profit=0;
};
struct Pro:Park{
   array<int,A*A> owner;
   array<array<U,A>,2> ponds;
   array<vector<Region>,151> grass;
   array<char,151> made{};
   deque<int> cache;
   Clock::time_point geo_stop;
   using Sig=array<long long,5>;
   using Prefix=array<Sig,S*S>;
   array<int,1000> milli_cost{};
   long long inspected=0,probed=0,paired=0,num_accept=0;
   int throttle=0,r1000=0;
   array<double,40> weight{};
   double all_weight=0;
   bool ready(){
      if(!load())return false;
      assert(N==A);
      owner.fill(-1);ponds=blocked;
      r1000=llround(1000.*R);
      deadline=Clock::now()+chrono::milliseconds(AHC069_ARM>=7?1640:AHC069_TIME);
      geo_stop=Clock::now()+chrono::milliseconds(AHC069_TIME);
      return true;
   }
   static long long exact(const Guest& g,int l){
      // At positive values use integer-square-root after floating estimate.
      using P=__uint128_t;
      P z=P(64)*g.value*g.value*g.size;
      unsigned long long x=sqrtl((long double)z);
      while(P(x)*x>z)--x;
      while(P(x+1)*(x+1)<=z)++x;
      return (x+l)/(2*l);
   }
   void occupy(const vector<int>& c,int id){
      const bool filled=id>=0;
      occupancy(c,filled);
      for(int p:c)owner[p]=id;
   }
   Mask timing(int end,int start)const{
      Mask a{};
      const int width=700+min(3600,(end-start)/2);
      for(int i=0;i<int(groups.size());++i)if(!groups[i].cells.empty() && abs(groups[i].end-end)<=width)
        for(int p:groups[i].cells)a[0][p/A]|=U(1)<<(p%A),a[1][p%A]|=U(1)<<(p/A);
      return a;
   }
   void valid_regions(int P){
      if(made[P])return;
      if(cache.size()>=10){
        int j=cache.front();cache.pop_front();made[j]=false;
        vector<Region>().swap(grass[j]);
      }
      cache.push_back(P);made[P]=true;
      int mid=int(sqrt(P)),lo=max(2,mid-2),hi=min(P,mid+3);
      auto& list=grass[P];
      for(int mode=0;mode<2;++mode){
         array<array<U,A>,20> run{};
         for(int r=0;r<A;++r){
            U free=limit^ponds[mode][r];run[1][r]=free;
            for(int d=2;d<=hi;++d)run[d][r]=run[d-1][r]&(free>>(d-1));
         }
         for(int w=lo;w<=hi;++w){
            int h=(P+w-1)/w,tail=P-(h-1)*w;
            for(int x=0;x+h<=A;++x)for(int t=0;t<=(tail!=w);++t){
               int row=x+(t?1:0),last=t?x:x+h-1;
               U fit=limit;
               for(int j=row;j<row+h-1&&fit;++j)fit&=run[w][j];
               for(int side=0;fit&&side<=(tail!=w);++side){
                  int shift=side?w-tail:0;
                  for(U z=fit&(run[tail][last]>>shift);z;z&=z-1){
                     int y=countr_zero(z);
                     list.push_back({mode,x,y,w,h,tail,bool(t),bool(side),2*(h+w)});
                  }
               }
            }
         }
      }
   }
   void test(int id,const Suggest& q,Result& best){
      Guest& g=groups[id];
      auto area=cells(q.p);
      for(int i=0;i<q.t;++i)occupy(groups[q.v[i]].cells,-1);
      occupy(area,id);
      long long base=exact(g,q.p.length);
      for(int order=0;order<(q.t==2?2:1);++order){
         Result r;
         r.reg=q.p;
         r.profit=base;
         for(int d=0;d<q.t;++d){
            int j=q.v[order?(q.t-1-d):d];
            auto z=find(groups[j].size);
            if(!z.length){r.profit=-1;break;}
            auto& old=groups[j];
            int l=max(old.worst,z.length);
            r.profit+=exact(old,l)-exact(old,old.worst)-milli_cost[j];
            if(r.profit<=best.profit)break;
            r.who.push_back(j);r.dst.push_back(cells(z));r.length.push_back(l);
            occupy(r.dst.back(),j);
         }
         for(auto& cc:r.dst)occupy(cc,-1);
         if(int(r.who.size())==q.t&&r.profit>best.profit)best=move(r);
      }
      occupy(area,-1);
      for(int i=0;i<q.t;++i)occupy(groups[q.v[i]].cells,q.v[i]);
   }
   Prefix moments() const{
      Prefix v{};
      for(int r=1;r<=A;++r)for(int c=1;c<=A;++c){
         int id=owner[(r-1)*A+c-1],z=r*S+c;
         long long p=1;
         for(int d=0;d<5;++d){
            v[z][d]=v[z-1][d]+v[z-S][d]-v[z-S-1][d]+(id>=0?p:0);
            if(id>=0)p*=id;
         }
      }
      return v;
   }
   static long long sum(const Prefix& v,int y,int x,int h,int w,int k){
      if(!h||!w)return 0;
      return v[(y+h)*S+x+w][k]+v[y*S+x][k]-v[y*S+x+w][k]-v[(y+h)*S+x][k];
   }
   static long long sig(const Prefix& v,const Region& r,int k){
      int row=r.row+(r.top?1:0),last=r.row+(r.top?0:r.h-1),off=r.right?r.w-r.tail:0;
      if(!r.orientation)
          return sum(v,row,r.col,r.h-1,r.w,k)+sum(v,last,r.col+off,1,r.tail,k);
      return sum(v,r.col,row,r.w,r.h-1,k)+sum(v,r.col+off,last,r.tail,1,k);
   }
   static int blockers(const Prefix& s,const Region& p,int cap,int allowed,array<int,2>& hit){
      const long long z=sig(s,p,0);
      if(!z)return 0;
      if(z>allowed)return -1;
      const long long a=sig(s,p,1),b=sig(s,p,2),det=z*b-a*a;
      if(!det){hit[0]=a/z;return 1;}
      if(cap<=1)return -1;
      const long long c=sig(s,p,3),t=z*c-a*b;
      if(t%det)return -1;
      const long long u=t/det,pp=u*a-b;
      if(pp%z||u<0||u>=2000)return -1;
      const long long v=pp/z,D=u*u-4*v;
      if(v<0||D<=0)return -1;
      const long long x=llround(sqrt(double(D)));
      if(x*x!=D||((u+x)&1))return -1;
      int j=(u-x)/2,k=(u+x)/2;
      if(j<0||k>=1000)return -1;
      const long long f=sig(s,p,4);
      // The sum of squares vanishes iff all occupied IDs are either root.
      if(f-2*u*c+(u*u+2*v)*b-2*u*v*a+v*v*z!=0)return -1;
      hit={j,k};return 2;
   }
   Result geometric(int id,int now,bool allow_pair){
      const Guest& g=groups[id];
      valid_regions(g.size);
      const int cap=allow_pair?2:1;
      Prefix pref;
      if constexpr(AHC069_ARM>=7&&AHC069_ARM!=13)pref=moments();
      vector<Suggest> ranked;ranked.reserve(14);
      auto& list=grass[g.size];int visited=0;
      const int allowed=min(75,9+g.size*2/3);
      for(const auto& r:list){
         if((++visited%128)==0&&Clock::now()>=min(deadline,geo_stop))break;
         const auto& a=blocked[r.orientation];
         const int special=r.top?r.row:r.row+r.h-1;
         const int off=r.right?r.w-r.tail:0;
         const U rowmask=bits(r.w)<<r.col,partial=bits(r.tail)<<(r.col+off);
         int touched=0,n=0;array<int,2> hit{-1,-1};
         if constexpr(AHC069_ARM>=7&&AHC069_ARM!=13){
            n=blockers(pref,r,cap,allowed,hit);
            for(int i=0;i<n;++i){
              int j=hit[i];if(groups[j].end<=now+30||milli_cost[j]>=g.value/2){n=-1;break;}
            }
         }else for(int y=r.row;y<r.row+r.h;++y){
            U c=a[y] & (y==special?partial:rowmask);
            touched+=popcount(c);
            if(touched>allowed){n=-1;break;}
            for(;c;c&=c-1){
               const int x=countr_zero(c),j=owner[r.orientation?x*A+y:y*A+x];
               if(j<0){n=-1;break;}
               if(j==hit[0]||j==hit[1])continue;
               if(n==cap||groups[j].end<=now+30||milli_cost[j]>=g.value/2){n=-1;break;}
               hit[n++]=j;
            }
            if(n<0)break;
         }
         if(n<0)continue;
         long long value=exact(g,r.length);
         for(int i=0;i<n;++i)value-=milli_cost[hit[i]];
         if(value<=0)continue;
         ++inspected;
         if(n==2&&hit[0]>hit[1])swap(hit[0],hit[1]);
         // Keep one best area per moved group set, plus a second location
         // only if it is sufficiently far away to change relocation geometry.
         const auto rank=[&](const Suggest& a){return pair{a.bound,-a.t};};
         const auto rec=Suggest{r,n,hit,value};
         if(ranked.size()>=10&&rank(rec)<=rank(ranked.back()))continue;
         auto q=find_if(ranked.begin(),ranked.end(),[&](const Suggest& a){
            return a.v==hit && abs(a.p.row-r.row)+abs(a.p.col-r.col)<=7;
         });
         if(q!=ranked.end()){
             if(rank(*q)>=rank(rec))continue;
             ranked.erase(q);
         }
         ranked.insert(lower_bound(ranked.begin(),ranked.end(),rec,[&](const auto& a,const auto& b){return rank(a)>rank(b);}),rec);
         if(ranked.size()>10)ranked.pop_back();
      }
      Result best;
      for(const auto& q:ranked){
          if(Clock::now()>=min(deadline,geo_stop)||q.bound<=best.profit)break;
          ++probed;test(id,q,best);
      }
      return best;
   }
   Result single(int id,int now,int max_probes,bool extra=false){
      auto& g=groups[id];
      vector<int> ss;
      for(int j=0;j<id;++j)if(!groups[j].cells.empty()&&groups[j].end>now+30&&milli_cost[j]<g.value/3)
        ss.push_back(j);
      auto cmp=[&](int a,int b){return double(milli_cost[a])/groups[a].size<double(milli_cost[b])/groups[b].size;};
      int n=min(int(ss.size()),max_probes);
      partial_sort(ss.begin(),ss.begin()+n,ss.end(),cmp);
      Result best;
      for(int k=0;k<n&&Clock::now()<deadline;++k){
         int j=ss[k];auto& old=groups[j];
         occupy(old.cells,-1);
         Region p=find(g.size);
         occupy(old.cells,j);
         if(p.length){
            ++probed;test(id,Suggest{p,1,{j,-1},0},best);
            if(extra){
                vector<vector<int>> seen{cells(p)};
                for(int radius:{0,3,8}){
                   if(Clock::now()>=geo_stop)break;
                   occupy(old.cells,-1);auto q=find(g.size,nullptr,&p,radius);occupy(old.cells,j);
                   if(q.length){
                      auto x=cells(q);
                      if(std::find(seen.begin(),seen.end(),x)!=seen.end())continue;
                      seen.push_back(move(x));++probed;test(id,Suggest{q,1,{j,-1},0},best);
                   }
                }
            }
         }
      }
      return best;
   }
   bool shadow(int id,int now,int end,int size,int value,bool old_hold) {
      const int duration=end-now;
      const double density=double(value)/(size*double(duration));
      bool hold=old_hold;
      if(id>=60&&id+35<M){
        const double effective=capacity*.86;
        double queued=0., rate=clamp((id+24.)/(now+2400.),.007,.014);
        int k=39;
        for(;k>0;--k){
            queued+=weight[k]*rate/id;
            if(queued>=effective)break;
        }
        double price=(k>0?exp2((k-18)/4.0):0.0);
        double ratio=double(capacity-free)/capacity;
        double conflict=max(.22,min(1.,(100000.-now)/duration));
        hold=density<price*clamp(.75+(.70*ratio),.58,1.35)*conflict;
      }
      const double raw=log2(max(density,0.02))*4+18;
      const int bin=clamp(int(raw),0,39);
      weight[bin]+=double(size)*min(33000,duration);
      return hold;
   }
   void go(){
      for(int i=0;i<M;++i){
         int id,now,end,size,val;
         if(!(cin>>id>>now>>end>>size>>val)||id!=i)return;
         while(!ends.empty()&&ends.top().first<now){
             int z=ends.top().second;ends.pop();
             occupy(groups[z].cells,-1);groups[z].cells.clear();
         }
         auto& g=groups[id];
         g={end,size,val,0,{}};
         milli_cost[id]=max(1LL,(1LL*r1000*val+500)/1000);
         bool h=reserve(id,now,end,size,val,false);
         if constexpr(AHC069_ARM==5||AHC069_ARM==6)h=shadow(id,now,end,size,val,h);
         Region a;
         if(!h&&Clock::now()<deadline){
           if constexpr(AHC069_ARM==3||AHC069_ARM==4){
              auto aff=timing(end,now);a=find(size,&aff);
           }else a=find(size);
         }
         Result r;
         if(!h&&!a.length&&free>=size&&Clock::now()<deadline){
             if constexpr(AHC069_ARM==0||AHC069_ARM==3||AHC069_ARM==5||AHC069_ARM==10||AHC069_ARM==11)
               r=single(id,now,AHC069_ARM>=10?64:AHC069_ARM==0?18:4,AHC069_ARM==11);
             else{
               if(Clock::now()<geo_stop)r=geometric(id,now,AHC069_ARM!=1&&AHC069_ARM!=7);
               if((r.profit==0||AHC069_ARM==9)&&Clock::now()<deadline){
                  auto b=single(id,now,AHC069_ARM>=7?18:4);
                  if(b.profit>r.profit)r=move(b);
               }
             }
             if constexpr(AHC069_ARM==12){
                if(r.profit<double(size)*(end-now)*last_cutoff*.87)r={};
             }
             if(r.reg.length)a=r.reg;
         }
         cout<<r.who.size()<<'\n';
         for(int j:r.who)occupy(groups[j].cells,-1);
         for(int k=0;k<int(r.who.size());++k){
            int j=r.who[k];auto& old=groups[j];
            receipts+=exact(old,r.length[k])-exact(old,old.worst)-milli_cost[j];
            old.worst=r.length[k];old.cells=move(r.dst[k]);occupy(old.cells,j);
            cout<<j<<'\n';show(old.cells);++moved;
         }
         paired+=(r.who.size()==2);
         if(a.length){
            g.cells=cells(a);g.worst=a.length;occupy(g.cells,id);
            ends.push({end,id});receipts+=exact(g,g.worst);++num_accept;
            cout<<"Yes\n";show(g.cells);
         }else cout<<"No\n";
         throttle+=Clock::now()>=deadline;
         cout.flush();
      }
      cerr<<"Raw score = "<<max(0LL,receipts)<<'\n';
      cerr<<"tested="<<probed<<" inspected="<<inspected<<" paired="<<paired<<" accepted="<<num_accept<<" timeout_turns="<<throttle<<'\n';
   }
};
int main(){
   ios::sync_with_stdio(false);cin.tie(nullptr);
   Pro p;
   if(p.ready())p.go();
   return 0;
}

