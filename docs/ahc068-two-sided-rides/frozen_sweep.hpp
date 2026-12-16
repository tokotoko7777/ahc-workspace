#ifndef AHC068_MS
#define AHC068_MS 1680
#endif
#ifndef AHC068_ARM
#define AHC068_ARM 11
#endif
#ifndef AHC068_FUSION
#define AHC068_FUSION 2
#endif
#ifndef AHC068_FIXED
#define AHC068_FIXED 0
#endif
struct Random {uint32_t x=68121991;
  uint32_t next(){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
};
namespace {
constexpr int D=N/2,P=N+1,S=P*P;
struct Plans {
  struct Move {Op op;uint8_t plane,pairs;uint16_t a,b,c,d;};
  const Problem& p;
  vector<Move> rect;
  using Grid=array<int,S>;
  using Planes=array<Grid,2*D>;
  static int sub(const Grid& z,int r,int c,int y,int x){return z[y*P+x]+z[r*P+c]-z[y*P+c]-z[r*P+x];}
  static void prefix(Grid& g){
    for(int y=1;y<P;++y)for(int x=1;x<P;++x){int i=y*P+x;g[i]+=g[i-1]+g[i-P]-g[i-P-1];}
  }
  explicit Plans(const Problem& q):p(q){
    Grid e{},s{};
    for(int y=0;y<N;++y)for(int x=0;x<N;++x){
       int i=(y+1)*P+x+1;
       e[i]=(x<N-1&&p.east[y][x]=='1');
       s[i]=(y<N-1&&p.south[y][x]=='1');
    }
    prefix(e);prefix(s);
    for(int r=0;r<N;++r)for(int c=0;c<N;++c)
      for(int y=r+1;y<=N;++y)for(int x=c+1;x<=N;++x){
        int h=y-r,w=x-c;
        if(((h|w)&1)&&((h&w)&1))continue;
        if(sub(e,r,c,y,x-1)||sub(s,r,c,y-1,x))continue;
        if(h%2==0)add({'V',r,c,h,w},0,h/2,r,c,r+h/2,x);
        if(w%2==0)add({'H',r,c,h,w},1,w/2,r,c,y,c+w/2);
      }
  }
  void add(Op a,int axis,int shift,int r,int c,int y,int x){
     rect.push_back({a,uint8_t(axis*D+shift-1),uint8_t((y-r)*(x-c)),
        uint16_t(y*P+x),uint16_t(r*P+c),uint16_t(y*P+c),uint16_t(r*P+x)});
  }
  void apply(Board& b,int i)const{
    const auto a=rect[i].op;
    int h=a.h,w=a.w,d=0;
    if(a.d=='V')h/=2,d=h*N;else w/=2,d=w;
    for(int j=0;j<h;++j)for(int k=0;k<w;++k){
       int at=(a.r+j)*N+a.c+k;swap(b[at],b[at+d]);
    }
  }
  Planes compute(const Board& b,int lambda,int prof)const{
    Planes a{};
    auto cost=[&](int p0,int card){
       const int v=(prof==3?p.md[p0][card]:p.gd[p0][card]);
       if(prof>=4){
          const int side=prof==4?10:prof==5?5:4;
          const bool miss=p0/N/side!=card/N/side||p0%N/side!=card%N/side;
          return 6*v+100*miss+(v?lambda:0);
       }
       return v*(prof==1?7:10)+(v?lambda:0)+(prof==2?min(12,v)*3:0);
    };
    for(int axis=0;axis<2;++axis)for(int d=1;d<=D;++d){
       auto& g=a[D*axis+d-1];
       const int shift=axis?d:d*N, yr=N-(axis?0:d),xr=N-(axis?d:0);
       for(int y=0;y<yr;++y)for(int x=0;x<xr;++x){
          int u=y*N+x,v=u+shift,cu=b[u],cv=b[v];
          g[(y+1)*P+x+1]=cost(u,cu)+cost(v,cv)-cost(u,cv)-cost(v,cu);
       }
       prefix(g);
    }
    return a;
  }
  pair<int,int> best(const Board& b,int lambda,int prof,int mode,uint32_t seed,
                     int prev=-1,vector<pair<int,int>>* shortlist=nullptr)const{
    auto a=compute(b,lambda,prof);
    int at=-1,maxval=INT_MIN,raw=INT_MIN;
    for(int i=0;i<int(rect.size());++i){
       if(i==prev)continue;
       auto& t=rect[i];
       if(mode==1&&min(t.op.d=='V'?t.op.w:t.op.h,2)>1)continue;
       auto& g=a[t.plane];
       int v=g[t.a]+g[t.b]-g[t.c]-g[t.d];
       const int rank=32*v+int(((i*0x9e3779b9u)^seed)&31);
       if(rank>maxval)maxval=rank,at=i,raw=v;
       if(shortlist&&v>=-60){
           auto score=pair{rank,i};
           if(shortlist->size()<7||score>shortlist->back()){
             auto it=lower_bound(shortlist->begin(),shortlist->end(),score,greater<>());
             shortlist->insert(it,score);
             if(shortlist->size()>7)shortlist->pop_back();
           }
       }
    }
    return {raw,at};
  }
};
struct Fusion{
   vector<char> legal;
   int fused=0,canceled=0;
   static int code(const Op& o){return ((((o.r*20+o.c)*21+o.h)*21+o.w)<<1)|(o.d=='V');}
   explicit Fusion(const Plans& p):legal(2*20*20*21*21){
      for(auto x:p.rect)legal[code(x.op)]=1;
   }
   template<class F> static void pairs(const Op& o,F cb){
      int h=o.h,w=o.w,shift;
      if(o.d=='V')h/=2,shift=N*h;else w/=2,shift=w;
      for(int y=0;y<h;++y)for(int x=0;x<w;++x){
         int p=(o.r+y)*N+o.c+x;cb(p,p+shift);
      }
   }
   pair<int,Op> unit(const array<uint16_t,V>& p)const{
      int minr=N,minc=N,maxr=-1,maxc=-1,count=0;
      for(int i=0;i<V;++i)if(p[i]!=i){
         int y=i/N,x=i%N;
         minr=min(minr,y);maxr=max(maxr,y);minc=min(minc,x);maxc=max(maxc,x);
         ++count;
      }
      if(!count)return {2,{}};
      int h=maxr+1-minr,w=maxc+1-minc;
      if(h*w!=count)return {0,{}};
      for(char z:{'H','V'}){
         if((z=='H'?w:h)&1)continue;
         Op o{z,minr,minc,h,w};
         if(!legal[code(o)])continue;
         bool ok=true;pairs(o,[&](int a,int b){ok&=(p[a]==b&&p[b]==a);});
         if(ok)return {1,o};
      }
      return {0,{}};
   }
   pair<int,Op> sparse_unit(const array<uint16_t,V>& p,const int* used,int n)const{
      int minr=N,minc=N,maxr=-1,maxc=-1,count=0;
      for(int k=0;k<n;++k){
         int i=used[k];if(p[i]==i)continue;
         int y=i/N,x=i%N;
         minr=min(minr,y);maxr=max(maxr,y);minc=min(minc,x);maxc=max(maxc,x);
         ++count;
      }
      if(!count)return {2,{}};
      int h=maxr+1-minr,w=maxc+1-minc;
      if(h*w!=count)return {0,{}};
      for(char d:{'H','V'}){
         if((d=='H'?w:h)&1)continue;
         Op o{d,minr,minc,h,w};
         if(!legal[code(o)])continue;
         bool ok=true;pairs(o,[&](int a,int b){ok&=(p[a]==b&&p[b]==a);});
         if(ok)return {1,o};
      }
      return {0,{}};
   }
   void compact_both(vector<Op>& op,int width,Clock::time_point until){
      array<uint16_t,V> id{};iota(id.begin(),id.end(),0);
      auto p=id;int mark[V]{},stamp=0,used[V];
      for(int i=0;i+1<int(op.size());++i){
         if((i%8)==0&&Clock::now()>=until)return;
         auto f=id,iv=id;
         vector<pair<int,int>> early;
         pairs(op[i],[&](int a,int b){early.emplace_back(a,b);});
         for(int j=i+1;j<int(op.size())&&j<=i+width;++j){
            int type=0;
            Op candidate{};
            for(int side=0;side<2;++side){
               int n=0;++stamp;
               auto swap_in=[&](int a,int b) {
                   if(mark[a]!=stamp)mark[a]=stamp,used[n++]=a;
                   if(mark[b]!=stamp)mark[b]=stamp,used[n++]=b;
                   swap(p[a],p[b]);
               };
               if(side==0){
                 for(auto [a,b]:early)swap_in(f[a],f[b]);
                 pairs(op[j],swap_in);
               }else{
                 for(auto [a,b]:early)swap_in(a,b);
                 pairs(op[j],[&](int a,int b){swap_in(iv[a],iv[b]);});
               }
               auto [yes,w]=sparse_unit(p,used,n);
               for(int z=0;z<n;++z)p[used[z]]=used[z];
               if(yes){type=side+1;candidate=w;if(yes==2)type=3;break;}
            }
            if(type){
               if(type==3){
                 op.erase(op.begin()+j);op.erase(op.begin()+i);
                 ++canceled;
               }else if(type==1){
                 op[j]=candidate;op.erase(op.begin()+i);++fused;
               }else{
                 op[i]=candidate;op.erase(op.begin()+j);++fused;
               }
               i=max(-1,i-width-1);
               break;
            }
            pairs(op[j],[&](int a,int b){swap(f[iv[a]],f[iv[b]]);swap(iv[a],iv[b]);});
         }
      }
   }
   void compact(vector<Op>& op,int width,Clock::time_point until) {
      array<uint16_t,V> id{};iota(id.begin(),id.end(),0);
      for(int i=0;i+1<int(op.size());++i){
         if((i%8)==0&&Clock::now()>=until)return;
         auto f=id,iv=id;
         for(int j=i+1;j<int(op.size())&&j<=i+width;++j){
            auto p=id;
            pairs(op[i],[&](int a,int b){swap(p[f[a]],p[f[b]]);});
            pairs(op[j],[&](int a,int b){swap(p[a],p[b]);});
            auto [yes,w]=unit(p);
            if(yes){
               if(yes==1)op[j]=w,++fused;
               else op.erase(op.begin()+j),++canceled;
               op.erase(op.begin()+i);
               i=max(-1,i-width-1);
               break;
            }
            pairs(op[j],[&](int a,int b){swap(f[iv[a]],f[iv[b]]);swap(iv[a],iv[b]);});
         }
      }
   }
};
struct Metrics{int warm=0,sweeps=0,finishes=0,escapes=0,chosen_prefix=0,good_before_route=0;};
void emit(const vector<Op>& p){
    for(auto [d,r,c,h,w]:p)cout<<d<<' '<<r<<' '<<c<<' '<<h<<' '<<w<<'\n';
}
}
int main(){
  auto begun=Clock::now();
  auto hard=begun+chrono::milliseconds(AHC068_MS);
  auto stop=hard-chrono::milliseconds(AHC068_FUSION?30:0);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  const Board initial=p.initial;
  const auto oldstop=Clock::time_point::max();
  auto best=p.solve(false,oldstop);
  auto accept=[&](vector<Op>& q){if(!q.empty()&&q.size()<best.size())best=move(q);};
  auto q=p.solve(true,oldstop);accept(q);
  p.graph_metric();
  q=p.solve(true,oldstop,2);accept(q);
  Metrics m;m.warm=best.size();
  if constexpr(AHC068_FIXED==1){
      emit(best);cerr<<"turns="<<best.size()<<" warm="<<m.warm<<"\n";return 0;
  }
  Random r;
  auto route=[&](const Board& b,const vector<int>& prefix,const Plans* sr,bool adapt,int round){
    if(Clock::now()>=stop)return;
    ++m.finishes;
    p.initial=b;
    if(round==0&&!adapt)p.make_order(210,12,false);
    else p.make_order(round==0?210:r.next()%V,r.next(),adapt);
    vector<Op> q;
    int good=0;for(int i=0;i<V;++i)good+=(b[i]==i);
    if constexpr(AHC068_ARM==11||AHC068_ARM==12){
       if(AHC068_ARM==11)p.arrival_bonus=0;
       else p.arrival_bonus=(round%3==0?4:round%3==1?12:24);
    }
    if(good<V)q=p.solve(true,stop,AHC068_ARM>=11?3:2);
    if(q.empty()&&good<V)return;
    if(prefix.size()+q.size()<best.size()){
      vector<Op> ans;ans.reserve(prefix.size()+q.size());
      if(sr)for(int i:prefix)ans.push_back(sr->rect[i].op);
      ans.insert(ans.end(),q.begin(),q.end());
      best=move(ans);m.chosen_prefix=prefix.size();m.good_before_route=good;
    }
  };
  if constexpr(AHC068_ARM==0||AHC068_ARM==11||AHC068_ARM==12||AHC068_ARM==13){
      if constexpr(AHC068_ARM==13){
         const array<int,6> mode{0,4,0,12,4,10};
         for(int i=0;Clock::now()<stop;++i){
            p.arrival_bonus=mode[i%6];
            route(initial,{},nullptr,false,i==0?0:i);
         }
      }else for(int i=0;Clock::now()<stop;++i)route(initial,{},nullptr,AHC068_ARM==0&&i%2==1,i+1);
  }else{
      Plans sr(p);
      for(int i=0;Clock::now()<stop;++i){
          Board b=initial;
          vector<int> first;first.reserve(400);
          int weight[]={18,28,12,6,32,14,7,40};
          int profile=(i/2)%4;
          if(AHC068_ARM==6)profile=4+i%2;
          if(AHC068_ARM==8)profile=4+i%3;
          int w=weight[i%8],target=0,last=-1,phase=0;
          if(AHC068_ARM==7||AHC068_ARM==8)w=95+35*(i%4);
          const auto seed=r.next();
          for(;Clock::now()<stop&&first.size()<best.size()&&first.size()<520;){
              const bool escape=AHC068_ARM==3||AHC068_ARM==5;
              vector<pair<int,int>> mark;
              auto [v,id]=sr.best(b,w,profile,AHC068_ARM==1,seed,last,escape?&mark:nullptr);++m.sweeps;
              if(id<0)break;
              if(v>0){
                sr.apply(b,id);first.push_back(id);last=id;
              }else{
                if((AHC068_ARM==6||AHC068_ARM==8)&&phase<2){
                   ++phase;profile=phase==1?0:2;w=phase==1?45:95;continue;
                }
                if(!escape||m.escapes>60)break;
                int gain=0,a=-1,c=-1;
                for(auto [val,x]:mark){
                    if(Clock::now()>=stop)break;
                    const auto pre=sr.compute(b,w,profile);
                    const auto& mv=sr.rect[x];auto& z=pre[mv.plane];
                    int v0=z[mv.a]+z[mv.b]-z[mv.c]-z[mv.d];
                    auto trial=b;sr.apply(trial,x);
                    auto [v1,y]=sr.best(trial,w,profile,0,seed,x);++m.sweeps;
                    if(y>=0&&v0+v1>gain)gain=v0+v1,a=x,c=y;
                }
                if(a<0)break;
                sr.apply(b,a);sr.apply(b,c);first.push_back(a);first.push_back(c);last=c;++m.escapes;
              }
              if(int(first.size())>=96+96*target){route(b,first,&sr,AHC068_ARM>=4,i+target);++target;}
          }
          route(b,first,&sr,AHC068_ARM>=4,i+target);
      }
  }
  int nf=0,nc=0;
  if constexpr(AHC068_FUSION){
     Plans sr(p);Fusion f(sr);
     if constexpr(AHC068_FUSION==1)f.compact(best,8,hard);
     else f.compact_both(best,24,hard);
     nf=f.fused;nc=f.canceled;
  }
  emit(best);
  cerr<<"turns="<<best.size()<<" warm="<<m.warm<<" sweeps="<<m.sweeps<<" finishes="<<m.finishes
      <<" escapes="<<m.escapes<<" prefix="<<m.chosen_prefix<<" exact_before="<<m.good_before_route<<" fused="<<nf<<" canceled="<<nc<<"\n";
  return 0;
}
