#define AHC069_FORECAST 0
#define AHC069_EXCHANGE 2
#define AHC069_EXTRA 64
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
#define AHC069_TIME 840
#endif
#ifndef AHC069_FORECAST
#define AHC069_FORECAST 2
#endif
#ifndef AHC069_FORECAST_WEIGHT
#define AHC069_FORECAST_WEIGHT 100
#endif
#ifndef AHC069_DIRECT_WIDE
#define AHC069_DIRECT_WIDE 0
#endif
#ifndef AHC069_EXCHANGE
#define AHC069_EXCHANGE 3
#endif
#ifndef AHC069_SEARCH_OPTION
#define AHC069_SEARCH_OPTION 15
#endif
#ifndef AHC069_DEEP_EXCHANGE
#define AHC069_DEEP_EXCHANGE 1
#endif
#ifndef AHC069_BUDGET_SPREAD
#define AHC069_BUDGET_SPREAD 1
#endif
#ifndef AHC069_SPREAD_LEAD
#define AHC069_SPREAD_LEAD 100
#endif
#ifndef AHC069_PROACTIVE
#define AHC069_PROACTIVE 0
#endif
#ifndef AHC069_EXTRA
#define AHC069_EXTRA 0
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
   Clock::time_point geo_stop,geo_limit,geo_start;
   using Sig=array<long long,5>;
   using Prefix=array<Sig,S*S>;
   array<int,1000> milli_cost{};
   long long inspected=0,probed=0,paired=0,num_accept=0;
   int throttle=0,r1000=0,tripled=0;
   array<double,40> weight{};
   double all_weight=0;
   bool ready(){
      if(!load())return false;
      assert(N==A);
      owner.fill(-1);ponds=blocked;
      r1000=llround(1000.*R);
      deadline=Clock::now()+chrono::milliseconds(AHC069_ARM>=7?1640:AHC069_TIME);
      geo_start=Clock::now();
      geo_stop=geo_limit=geo_start+chrono::milliseconds(AHC069_TIME);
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
   Result single(int id,int now,int max_probes,bool extra=false,Clock::time_point soft=Clock::time_point::max()){
      auto& g=groups[id];
      vector<int> ss;
      for(int j=0;j<id;++j)if(!groups[j].cells.empty()&&groups[j].end>now+30&&milli_cost[j]<g.value/3)
        ss.push_back(j);
      auto cmp=[&](int a,int b){return double(milli_cost[a])/groups[a].size<double(milli_cost[b])/groups[b].size;};
      int n=min(int(ss.size()),max_probes);
      partial_sort(ss.begin(),ss.begin()+n,ss.end(),cmp);
      Result best;
      for(int k=0;k<n&&Clock::now()<min(deadline,soft);++k){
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

   using Rows=array<U,A>;
   struct Views {
      array<Rows,4> fit{};
      array<int,4> total{};
   };
   static constexpr array<int,4> sides{3,5,8,11};
   static Views view(const Rows& f){
      Views a;
      for(int t=0;t<4;++t){
         const int k=sides[t],p=std::bit_floor(unsigned(k));
         Rows rows{};
         // Intersect starts of consecutive one bits, not just total free area.
         for(int r=0;r<A;++r){
            U x=f[r],z=x;
            for(int d=1;d<p;d*=2)z&=z>>d;
            if(k!=p)z&=z>>(k-p);
            rows[r]=z;
         }
         for(int r=0;r+k<=A;++r){
            U z=rows[r];
            for(int u=1;u<k&&z;++u)z&=rows[r+u];
            a.fit[t][r]=z;a.total[t]+=popcount(z);
         }
      }
      return a;
   }
   static int damages(const Rows& anchors,const Region& reg,int k){
      struct Box{int x,y,h,w;};
      int rr=reg.row+(reg.top?1:0),last=reg.row+(reg.top?0:reg.h-1);
      Box b[2]={{rr,reg.col,reg.h-1,reg.w},{last,reg.col+(reg.right?reg.w-reg.tail:0),1,reg.tail}};
      if(reg.orientation)for(auto& a:b)swap(a.x,a.y),swap(a.h,a.w);
      struct Rect {int x0,x1;U mask;};
      Rect t[2];
      for(int h=0;h<2;++h){
         auto a=b[h];
         int y0=max(0,a.y-k+1),y1=min(A-k,a.y+a.w-1);
         t[h]={max(0,a.x-k+1),a.h>0&&a.w>0?min(A-k,a.x+a.h-1):-1,y1>=y0?(bits(y1-y0+1)<<y0):0};
      }
      int d=0;
      for(int x=min(t[0].x0,t[1].x0);x<=max(t[0].x1,t[1].x1);++x){
         U z=0;
         for(auto a:t)if(x>=a.x0&&x<=a.x1)z|=a.mask;
         d+=popcount(z&anchors[x]);
      }
      return d;
   }

   static Rows overlap_mask(const Region& reg,int k){
      struct Box{int x,y,h,w;};
      int rr=reg.row+(reg.top?1:0),last=reg.row+(reg.top?0:reg.h-1);
      Box b[2]={{rr,reg.col,reg.h-1,reg.w},{last,reg.col+(reg.right?reg.w-reg.tail:0),1,reg.tail}};
      if(reg.orientation)for(auto& a:b)swap(a.x,a.y),swap(a.h,a.w);
      Rows f{};
      for(const auto& a:b)if(a.h&&a.w){
         int y0=max(0,a.y-k+1),y1=min(A-k,a.y+a.w-1);
         if(y1<y0)continue;
         const U z=bits(y1-y0+1)<<y0;
         for(int x=max(0,a.x-k+1);x<=min(A-k,a.x+a.h-1);++x)f[x]|=z;
      }
      return f;
   }
   static pair<int,int> tile_score(const Rows& f,const Rows& overlap,int k,int offset){
      // Any two anchors in the same k*k tile place overlapping k*k plots.
      // Tiles are not claimed mutually independent across boundaries.
      int avail=0,lost=0;
      for(int r=-offset;r<=A-k;r+=k){
          U before=0,after=0;
          for(int j=max(0,r);j<=min(A-k,r+k-1);++j){
             before|=f[j];after|=f[j]&~overlap[j];
          }
          for(int c=-offset;c<=A-k&&before;c+=k){
              int left=max(0,c),right=min(A-k,c+k-1);
              U z=bits(right-left+1)<<left;
              if(before&z){++avail;lost+=!(after&z);}
              before&=~z;
          }
      }
      return {avail,lost};
   }

   Rows will_be_free(int h) const{
      Rows x{};
      for(int r=0;r<A;++r)x[r]=limit^blocked[0][r];
      for(const auto& g:groups)if(g.end<h&&!g.cells.empty())
         for(int p:g.cells)x[p/A]|=1ULL<<(p%A);
      return x;
   }
   int compact_contact(const Region& q)const{
      int rr=q.row+(q.top?1:0),last=q.row+(q.top?0:q.h-1);
      return contact(q.orientation,rr,q.col,q.w,q.h-1)
             +contact(q.orientation,last,q.col+(q.right?q.w-q.tail:0),q.tail,1);
   }
   vector<Region> direct_set(int P,const Region& first,Clock::time_point bound)const{
      // One representative per spatial bucket preserves alternative spaces.
      array<Region,25> best{};
      array<int,25> rank;rank.fill(-1);
      int mid=int(sqrt(P)),hi=min(P,mid+3);
      const int threshold=first.length+(AHC069_DIRECT_WIDE?2:0);
      int tried=0;
      for(int mode=0;mode<2;++mode){
        array<Rows,20> run{};
        for(int r=0;r<A;++r){
          U f=limit^blocked[mode][r];run[1][r]=f;
          for(int k=2;k<=hi;++k)run[k][r]=run[k-1][r]&(f>>(k-1));
        }
        for(int w=max(2,mid-2);w<=hi;++w){
          int h=(P+w-1)/w,tail=P-(h-1)*w,len=2*(h+w);
          if(len>threshold)continue;
          for(int x=0;x+h<=A;++x)for(int top=0;top<=(tail!=w);++top){
            int rr=x+top,last=top?x:x+h-1;U f=limit;
            for(int j=rr;j<rr+h-1&&f;++j)f&=run[w][j];
            for(int side=0;f&&side<=(tail!=w);++side){
              int sh=side?w-tail:0;
              for(U z=f&(run[tail][last]>>sh);z;z&=z-1){
                if(!(++tried&127)&&Clock::now()>=bound)goto done;
                int y=countr_zero(z);
                Region q{mode,x,y,w,h,tail,bool(top),bool(side),len};
                int bx=(x+h/2)/10,by=(y+w/2)/10;
                int i=(mode?by:bx)*5+(mode?bx:by);
                int metric=128*(threshold-len)+compact_contact(q);
                if(metric>rank[i])rank[i]=metric,best[i]=q;
              }
            }
          }
        }
      }
     done:
      vector<Region> r{first};
      for(int i=0;i<25;++i)if(rank[i]>=0)r.push_back(best[i]);
      stable_sort(r.begin()+1,r.end(),[&](const Region& a,const Region& b){
         return pair{a.length,-compact_contact(a)}<pair{b.length,-compact_contact(b)};
      });
      if(r.size()>10)r.resize(10);
      return r;
   }
   long long forecasts=0,changed_site=0,forecast_nonuniform=0,wide_calls=0,wide_pairs=0,wide_triples=0,proactive_calls=0,proactive_wins=0;
   double expected_loss(const array<Views,3>& vv,const Region& r,const Guest& g,int now)const{
      const auto D=g.end-now;
      const double wtime[3]={.38,.37,.25};
      const double wsize[4]={.48,.85,1.22,1.35};
      double merit=0;
      for(int t=0;t<3;++t)for(int i=0;i<4;++i){
          const Views& x=vv[AHC069_FORECAST==1?0:t];
          int d=damages(x.fit[i],r,sides[i]);
          // Quadratic scarce-capacity penalty, bounded for one isolated window.
          const double weight=wtime[t]*wsize[i];
          double frac=double(d)/(x.total[i]+9.);
          if constexpr(AHC069_FORECAST>=3){
             const auto ov=overlap_mask(r,sides[i]);
             auto [b0,l0]=tile_score(x.fit[i],ov,sides[i],0);
             auto [b1,l1]=tile_score(x.fit[i],ov,sides[i],sides[i]/2);
             double tileloss=double(l0+l1)/(b0+b1+4.);
             frac=.42*frac+.58*tileloss;
          }
          merit+=weight*(frac+.50*frac*frac);
      }
      const double lifetime=.50+.5*clamp(D/8600.,0.,1.);
      return lifetime*merit;
   }
   Region release_site(int id,int now,const Region& first){
       const auto& g=groups[id];
       auto options=direct_set(g.size,first,geo_stop);
       if(options.size()<=1)return first;
       array<Views,3> vv;
       const int len=g.end-now;
       vv[0]=view(will_be_free(now));
       vv[1]=view(will_be_free(now+min(1800,len/3)));
       vv[2]=view(will_be_free(now+min(6600,2*len/3)));
       if(vv[2].total!=vv[0].total)++forecast_nonuniform;
       ++forecasts;
       const double budget=AHC069_FORECAST_WEIGHT/100.;
       double best=1e9;Region p=first;
       for(auto& q:options){
          const double loss=expected_loss(vv,q,g,now);
          const double lu=double(exact(g,first.length)-exact(g,q.length))/g.value;
          const double c=lu*17+budget*loss-.016*compact_contact(q);
          if(c<best)best=c,p=q;
       }
       if(p.orientation!=first.orientation||p.row!=first.row||p.col!=first.col||p.w!=first.w||
          p.top!=first.top||p.right!=first.right)++changed_site;
       return p;
   }
   using OwnersRun=array<array<uint8_t,A*A>,2>;
   OwnersRun row_jumps()const{
      OwnersRun out;
      for(int mode=0;mode<2;++mode)for(int y=0;y<A;++y){
         int l=A,last=-2;
         for(int x=A-1;x>=0;--x){
            const int u=owner[mode?x*A+y:y*A+x];
            if(u!=last){last=u;l=x+1;}
            out[mode][y*A+x]=l;
         }
      }
      return out;
   }
   int distinct_owners(const Region& q,int cap,int allowed,const OwnersRun& ends,array<int,4>& found,bool fast=true)const{
       const int last=q.top?q.row:q.row+q.h-1;
       const U wide=bits(q.w)<<q.col, narrow=bits(q.tail)<<(q.col+(q.right?q.w-q.tail:0));
       int n=0,c=0;
       for(int r=q.row;r<q.row+q.h;++r){
          U hit=blocked[q.orientation][r]&(r==last?narrow:wide);
          c+=popcount(hit);
          if(c>allowed)return -1;
          for(;hit;){
             int k=countr_zero(hit),v=owner[q.orientation?k*A+r:r*A+k];
             if(v<0)return -1;
             bool present=false;for(int i=0;i<n;++i)present|=found[i]==v;
             if(!present){if(n==cap)return -1;found[n++]=v;}
             if(fast)hit&=~bits(ends[q.orientation][r*A+k]);
             else hit&=hit-1;
          }
       }
       sort(found.begin(),found.begin()+n);
       return n;
   }
   struct SetTrial {Region p;array<int,4> who;uint8_t n;long long bound;};
   void try_many(int id,const SetTrial& a,Result& best,Clock::time_point limit,int deep){
       const auto arrive=cells(a.p);
       for(int i=0;i<a.n;++i)occupy(groups[a.who[i]].cells,-1);
       occupy(arrive,id);
       const long long start=exact(groups[id],a.p.length);
       array<int,4> seq=a.who;
       sort(seq.begin(),seq.begin()+a.n);
       int passes=0;
       do {
          if(Clock::now()>=limit||++passes>(a.n<=2?2:a.n==3?6:9))break;
          auto rec=[&](auto&& self,int depth,Result& move) -> void {
              if(move.profit<=best.profit||Clock::now()>=limit)return;
              if(depth==a.n){best=move;return;}
              int j=seq[depth];const auto& g=groups[j];
              auto q=find(g.size);
              if(!q.length)return;
              auto offer=[&](const Region& q){
                  const int l=max(g.worst,q.length);
                  const long long delta=exact(g,l)-exact(g,g.worst)-milli_cost[j];
                  if(move.profit+delta<=best.profit)return;
                  auto pts=cells(q);occupy(pts,j);
                  move.profit+=delta;move.who.push_back(j);move.length.push_back(l);move.dst.push_back(pts);
                  self(self,depth+1,move);
                  move.dst.pop_back();move.length.pop_back();move.who.pop_back();move.profit-=delta;
                  occupy(pts,-1);
              };
              offer(q);
              if(deep&&depth==0&&a.n>1&&passes<=2){
                  auto b=find(g.size,nullptr,&q,4);
                  if(b.length)offer(b);
              }
          };
          Result r;r.reg=a.p;r.profit=start;
          rec(rec,0,r);
       }while(next_permutation(seq.begin(),seq.begin()+a.n));
       occupy(arrive,-1);
       for(int i=0;i<a.n;++i)occupy(groups[a.who[i]].cells,a.who[i]);
   }
   Result wide_search(int id,int now,int cap,int max_options,int extra,long long floorprofit=0){
       ++wide_calls;
       auto& g=groups[id];valid_regions(g.size);
       const int allowed=min(90,11+g.size*2/3);
       auto jump=row_jumps();
       vector<SetTrial> top;
       long long fee[128]{};int examined=0;
       const auto end=min(geo_stop,deadline);
       for(const auto& q:grass[g.size]){
          if(!(++examined&127)&&Clock::now()>=end)break;
          array<int,4> ids{-1,-1,-1,-1};
          int n=distinct_owners(q,cap,allowed,jump,ids);
          if(n<0)continue;
          if(!fee[q.length])fee[q.length]=exact(g,q.length);
          long long z=fee[q.length];
          for(int a=0;a<n;++a){
             const int j=ids[a];
             if(groups[j].end<=now+30||milli_cost[j]>=g.value/2){z=0;break;}
             z-=milli_cost[j];
          }
          if(z<=floorprofit)continue;
          ++inspected;
          SetTrial o{q,ids,uint8_t(n),z};
          auto cmp=[](const SetTrial& a,const SetTrial& b){return pair{a.bound,-a.n}>pair{b.bound,-b.n};};
          if(top.size()==size_t(max_options)&&!cmp(o,top.back()))continue;
          auto s=find_if(top.begin(),top.end(),[&](const auto& p){
             const int px=p.p.orientation?p.p.col:p.p.row,py=p.p.orientation?p.p.row:p.p.col;
             const int qx=q.orientation?q.col:q.row,qy=q.orientation?q.row:q.col;
             return p.who==ids&&abs(px-qx)+abs(py-qy)<7;
          });
          if(s!=top.end()){if(!cmp(o,*s))continue;top.erase(s);}
          top.insert(lower_bound(top.begin(),top.end(),o,cmp),o);
          if(top.size()>size_t(max_options))top.pop_back();
       }
       Result best;best.profit=floorprofit;
       for(auto& q:top)if(Clock::now()<end&&q.bound>best.profit){
          ++probed;wide_pairs+=q.n==2;wide_triples+=q.n>=3;
          try_many(id,q,best,end,extra);
       }
       return best;
   }

   void go(){
      for(int i=0;i<M;++i){
         if constexpr(AHC069_BUDGET_SPREAD)
           geo_stop=min(geo_limit,geo_start+chrono::microseconds(1000LL*AHC069_TIME*(i+AHC069_SPREAD_LEAD)/M));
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
         if constexpr(AHC069_FORECAST)
             if(a.length && id>=36 && id+17<M && free*100<capacity*56 && Clock::now()<geo_stop)
                 a=release_site(id,now,a);
         Result r;
         if(!h&&!a.length&&free>=size&&Clock::now()<deadline){
             if constexpr(AHC069_ARM==0||AHC069_ARM==3||AHC069_ARM==5||AHC069_ARM==10||AHC069_ARM==11)
               r=single(id,now,AHC069_ARM>=10?64:AHC069_ARM==0?18:4,AHC069_ARM==11);
             else{
               if(Clock::now()<geo_stop){
                  if constexpr(AHC069_EXCHANGE)
                    r=wide_search(id,now,AHC069_EXCHANGE,AHC069_SEARCH_OPTION,AHC069_DEEP_EXCHANGE);
                  else r=geometric(id,now,AHC069_ARM!=1&&AHC069_ARM!=7);
               }
               if constexpr(AHC069_EXTRA>0)if(Clock::now()<geo_stop && !h && free>=size){
                  auto b=single(id,now,AHC069_EXTRA,true,geo_stop);
                  if(b.profit>r.profit)r=move(b);
               }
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
         if constexpr(AHC069_PROACTIVE&&AHC069_EXCHANGE){
            if(!h&&a.length&&r.who.empty()&&Clock::now()<geo_stop&&free*100<capacity*57){
               int L=2*ceil(2*sqrt(size));
               int bound=a.length;
               if(bound>=L+2){
                  const long long floor=exact(g,bound),extra=exact(g,L)-floor;
                  const long long price=max(1LL,extra/7);
                  if(extra*40>val){
                     ++proactive_calls;
                     auto q=wide_search(id,now,AHC069_EXCHANGE,AHC069_SEARCH_OPTION,AHC069_DEEP_EXCHANGE,floor+price);
                     if(q.reg.length&&q.profit>floor){
                         ++proactive_wins;
                         r=move(q);a=r.reg;
                     }
                  }
               }
            }
         }
         cout<<r.who.size()<<'\n';
         for(int j:r.who)occupy(groups[j].cells,-1);
         for(int k=0;k<int(r.who.size());++k){
            int j=r.who[k];auto& old=groups[j];
            receipts+=exact(old,r.length[k])-exact(old,old.worst)-milli_cost[j];
            old.worst=r.length[k];old.cells=move(r.dst[k]);occupy(old.cells,j);
            cout<<j<<'\n';show(old.cells);++moved;
         }
         paired+=(r.who.size()==2); tripled+=(r.who.size()>=3);
         if(a.length){
            g.cells=cells(a);g.worst=a.length;occupy(g.cells,id);
            ends.push({end,id});receipts+=exact(g,g.worst);++num_accept;
            cout<<"Yes\n";show(g.cells);
         }else cout<<"No\n";
         throttle+=Clock::now()>=deadline;
         cout.flush();
      }
      cerr<<"Raw score = "<<max(0LL,receipts)<<'\n';
      cerr<<"tested="<<probed<<" inspected="<<inspected<<" paired="<<paired<<" accepted="<<num_accept<<" proactive_calls="<<proactive_calls<<" proactive_wins="<<proactive_wins<<" tripled="<<tripled<<" forecasts="<<forecasts<<" site_changes="<<changed_site<<" release_changes="<<forecast_nonuniform<<" wide_calls="<<wide_calls<<" wide_pairs="<<wide_pairs<<" wide_triples="<<wide_triples<<" timeout_turns="<<throttle<<'\n';
   }
};
int main(){
   ios::sync_with_stdio(false);cin.tie(nullptr);
   Pro p;
   if(p.ready())p.go();
   return 0;
}

