#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using Mask=uint64_t;
using Clock=chrono::steady_clock;
#ifndef STICKY
#define STICKY 0
#endif
#ifndef MDP_BIAS
#define MDP_BIAS 0
#endif
#ifndef SUFFIX_OVERLAY
#define SUFFIX_OVERLAY 0
#endif
#ifndef BLOCK
#define BLOCK 5
#endif
#ifndef HANDLES
#define HANDLES 16
#endif
#ifndef DESIGN_MS
#define DESIGN_MS 680
#endif
#ifndef SHAPE
#define SHAPE 1
#endif
#ifndef REFINE
#define REFINE 3
#endif
#ifndef MOTIF_MODE
#define MOTIF_MODE 1
#endif
namespace {
constexpr int NN=64,KK=192,PP=256;
struct Paper{Mask printed=0,ink=0;};
struct Hit{Mask mask;uint16_t id;uint8_t boundary;};
struct Motif{
  Mask mask,ink;int anchor;
  vector<Hit> hit;
};
struct Local{
  struct Arc{uint16_t to;uint8_t who,at;};
  struct Step{uint8_t item,place;uint16_t state;};
  int m,n,q;
  vector<array<uint8_t,6>> perm;
  vector<array<uint8_t,6>> rank;
  vector<int> color;
  vector<vector<Arc>> edge;
  vector<vector<uint8_t>> dist;
  vector<vector<Step>> first;
  vector<vector<uint16_t>> best;
  vector<int> mean;
  Local(int m,int star):m(m),n(m+1),q(1<<m){
    array<uint8_t,6> p{};for(int i=0;i<n;++i)p[i]=i;
    do{perm.push_back(p);}while(next_permutation(p.begin(),p.begin()+n));
    int states=perm.size();rank=perm;color.resize(states);edge.resize(states);
    auto code=[&](auto a){return int(lower_bound(perm.begin(),perm.end(),a)-perm.begin());};
    for(int i=0;i<states;++i){
      for(int j=0;j<n;++j)rank[i][perm[i][j]]=j;
      unsigned visible=0;
      for(int j=0;j<m;++j){
        int a=star==1?0:star==2?j/2:j,b=j+1;
        if(rank[i][b]<rank[i][a]){color[i]|=1<<j;visible|=1<<b;}
        else visible|=1<<a;
      }
      for(int j=0;j<n;++j)if(visible>>j&1){
        int k=rank[i][j];
        for(int spot=0;spot<n;++spot)if(spot!=k){
          auto a=perm[i];
          if(spot<k)rotate(a.begin()+spot,a.begin()+k,a.begin()+k+1);
          else rotate(a.begin()+k,a.begin()+k+1,a.begin()+spot+1);
          edge[i].push_back({uint16_t(code(a)),uint8_t(j),uint8_t(spot)});
        }
      }
    }
    dist.assign(states,vector<uint8_t>(states,127));
    first.assign(states,vector<Step>(states,{127,127,127}));
    best.assign(states,vector<uint16_t>(q*q,65535));
    mean.resize(states);
    for(int start=0;start<states;++start){
      vector<int> line{start};dist[start][start]=0;
      for(size_t i=0;i<line.size();++i){
        int u=line[i];
        for(auto e:edge[u])if(dist[start][e.to]==127){
          dist[start][e.to]=dist[start][u]+1;
          first[start][e.to]=u==start?Step{e.who,e.at,e.to}:first[start][u];
          line.push_back(e.to);
        }
      }
      for(int target=0;target<q;++target){
        int mn=127;
        for(int d=0;d<states;++d)if(color[d]==target)mn=min(mn,int(dist[start][d]));
        assert(mn<127);mean[start]+=mn;
      }
    }
    vector<int> bias(states,0),nb(states);
    if constexpr(MDP_BIAS){
      for(int pass=0;pass<16;++pass){
        for(int s=0;s<states;++s){
          array<int,32> v;v.fill(10000000);
          for(int i=0;i<states;++i)v[color[i]]=min(v[color[i]],1000*int(dist[s][i])+bias[i]);
          nb[s]=accumulate(v.begin(),v.begin()+q,0)/q;
        }
        const int base=nb[0];
        for(int s=0;s<states;++s)bias[s]=(nb[s]-base)*97/100;
      }
    }
    for(int start=0;start<states;++start){
      vector<int> bycolor(q,-1);
      auto key=[&](int i){return tuple{1000*int(dist[start][i])+(bias[i]*MDP_BIAS/100),
         int(dist[start][i]),mean[i],i};};
      auto less=[&](int i,int j){return j<0||key(i)<key(j);};
      for(int i=0;i<states;++i)if(less(i,bycolor[color[i]]))bycolor[color[i]]=i;
      for(int req=0;req<q;++req){
        for(int target=0;target<q;++target){
          int& win=bycolor[target];auto& ans=best[start][req*q+(req&target)];
          if(ans==65535||less(win,ans))ans=win;
        }
        for(int target=0;target<q;++target)best[start][req*q+target]=best[start][req*q+(req&target)];
      }
    }
  }
};
struct Bank{
  array<unique_ptr<Local>,6> loc;
  Local& get(int w){
    if(!loc[w])loc[w]=make_unique<Local>(w,SHAPE);
    return *loc[w];
  }
};
struct Layout{
  vector<array<int,5>> cols;
  vector<int> widths,handles;
  vector<Motif> selected;
  Mask payload=0;
  bool linear=false;
  vector<Mask> suffix;
  array<int,NN> group_idx{};
  pair<Mask,int> effect(Mask mask,Mask diff)const{
    if(!diff)return {mask&payload,0};
    if constexpr(!SUFFIX_OVERLAY)return {0,int(cols.size())};
    if(diff&~payload)return {0,int(cols.size())};
    int b=0;
    if(linear)b=group_idx[63-countl_zero(diff)]+1;
    else{
      int lo=0,hi=cols.size();
      while(hi-lo>1){
        int m=(lo+hi)/2;
        if(diff&suffix[m])lo=m;else hi=m;
      }
      b=hi;
    }
    return {mask&suffix[b],b};
  }
};
struct Menu{
  int n,k,p,r;
  array<Mask,PP> code{};
  Bank bank;
  Clock::time_point started=Clock::now(),stop=started+chrono::milliseconds(DESIGN_MS);
  uint64_t trials=0,generated=0;
  bool read(){
    if(!(cin>>n>>k>>p>>r))return false;
    assert(n==NN&&k==KK&&p==PP);
    for(auto& b:code){string s;cin>>s;for(int j=0;j<n;++j)if(s[j]=='1')b|=Mask(1)<<j;}
    return true;
  }
  Layout board(int block,int handles,int seed){
    Layout l;l.linear=seed==0;
    array<int,NN> x; iota(x.begin(),x.end(),0);
    if(seed)shuffle(x.begin(),x.end(),mt19937(730777+seed));
    for(int j=0;j<n-handles;){
      int len=min(block,n-handles-j);array<int,5> col{};
      for(int i=0;i<len;++i){col[i]=x[j++];l.payload|=Mask(1)<<col[i];l.group_idx[col[i]]=l.cols.size();}
      l.cols.push_back(col);l.widths.push_back(len);bank.get(len);
    }
    for(int at=n-handles;at<n;++at)l.handles.push_back(x[at]);
    l.suffix.resize(l.cols.size()+1);
    for(int i=int(l.cols.size())-1;i>=0;--i){
      l.suffix[i]=l.suffix[i+1];
      for(int j=0;j<l.widths[i];++j)l.suffix[i]|=Mask(1)<<l.cols[i][j];
    }
    return l;
  }
  vector<Motif> candidates(const Layout& l,int mode){
    vector<Motif> out;
    unordered_set<uint64_t> seen;
    const int H=l.handles.size();
    array<vector<pair<int,int>>,PP> nearby;
    if(mode)for(int i=0;i<p;++i){
      auto& v=nearby[i];
      for(int j=0;j<p;++j)if(i!=j)v.emplace_back(popcount((code[i]^code[j])&l.payload),j);
      partial_sort(v.begin(),v.begin()+12,v.end());
      v.resize(12);
    }
    auto add=[&](Mask payload,int ref,Mask allowed,int salt){
      if(!allowed||popcount(payload)<7)return;
      Mask ink=code[ref]&payload;
      vector<int> anchors;
      for(int j=0;j<H;++j)if((allowed>>l.handles[j])&1)anchors.push_back(j);
      if(anchors.empty())return;
      const int try_count=min(int(anchors.size()),4);
      for(int rep=0;rep<try_count;++rep){
        int a=anchors[(salt+rep*7)%anchors.size()];
        Mask handle=Mask(1)<<l.handles[a],m=payload|handle,b=ink|(code[ref]&handle);
        uint64_t key=(m*0x9e3779b97f4a7c15ULL)^(b*0x94d049bb133111ebULL);
        if(!seen.insert(key).second)continue;
        Motif q{m,b,a,{}};
        for(int i=0;i<p;++i){
          auto [region,boundary]=l.effect(m,(code[i]^b)&m);
          if(popcount(region)>=5)q.hit.push_back({region,(uint16_t)i,(uint8_t)boundary});
        }
        if(!q.hit.empty())out.push_back(move(q));
      }
    };
    for(int i=0;i<p;++i){
      if(Clock::now()>=stop)break;
      add(l.payload,i,~Mask(0),i*37);
      if(!mode)continue;
      for(size_t j=0;j<nearby[i].size();++j){
        int k=nearby[i][j].second;
        Mask shared=~(code[i]^code[k]),cover=shared&l.payload;
        add(cover,i,shared,i*9+k);
        if(mode==1||j>=6)continue;
        int rn=0;
        for(auto [_,q]:nearby[i]){
          if(q==k)continue;
          Mask joint=shared&~(code[i]^code[q]);
          if(popcount(joint&l.payload)<10)continue;
          add(joint&l.payload,i,joint,i*9+k+q);
          if(++rn>=4)break;
        }
      }
    }
    generated+=out.size();return out;
  }
  void select(Layout& l,int mode,int pressure){
    int free=KK-2*int(l.handles.size());
    for(int i:l.widths)free-=i+1;
    int cap=(free+l.handles.size()-1)/l.handles.size();
    auto all=candidates(l,mode);
    array<Mask,PP> covered{};
    vector<int> load(l.handles.size());
    vector<int> edition(l.handles.size());
    using P=pair<int,int>;priority_queue<P> q;
    auto gain=[&](const Motif& a){
      int value=0,penalty=pressure+load[a.anchor]/2;
      for(auto p:a.hit)value+=max(0,popcount(p.mask&~covered[p.id])-penalty);
      return value;
    };
    for(int i=0;i<int(all.size());++i){int v=gain(all[i]);if(v)q.emplace(v,i);}
    while(!q.empty()&&int(l.selected.size())<free&&Clock::now()<stop){
      auto [value,i]=q.top();q.pop();
      auto& a=all[i];
      if(load[a.anchor]>=cap+1)continue;
      int real=gain(a);
      if(!real)continue;
      if(real!=value){q.emplace(real,i);continue;}
      const int penalty=pressure+load[a.anchor]/2;
      for(auto p:a.hit)if(popcount(p.mask&~covered[p.id])>penalty)
        covered[p.id]|=p.mask;
      ++load[a.anchor];l.selected.push_back(move(a));
    }
  }
  struct Machine{
    struct BlockInfo{Local* f;array<int,5> cols;int offset;int st=0;};
    const Menu& owner;
    const Layout& layout;
    vector<Paper> paper;
    vector<BlockInfo> block;
    vector<vector<int>> racks;
    vector<int> order;
    vector<pair<int,int>> active;
    struct Accessible{Mask effect;uint16_t sheet;uint8_t boundary;};
    array<vector<Accessible>,PP> legal;
    vector<int> anchor,rank,boundary,active_boundary;
    int sticky_kept=0;
    vector<Mask> realized;
    int templates;
    int total=0,selected=0,restored=0,access=0,corrected=0;
    uint64_t tries=0;
    Machine(Menu& m,const Layout& l):owner(m),layout(l),racks(l.handles.size()){
      for(int i=0;i<int(l.cols.size());++i){
        int w=l.widths[i],base=paper.size();auto cols=l.cols[i];
        block.push_back({&m.bank.get(w),cols,base,0});
        paper.resize(base+w+1);
        for(int j=0;j<w;++j){
          int a=SHAPE==1?0:SHAPE==2?j/2:j,b=j+1;Mask bit=Mask(1)<<cols[j];
          paper[base+a].printed|=bit;
          paper[base+b].printed|=bit;paper[base+b].ink|=bit;
        }
      }
      anchor.resize(KK,-1);rank.resize(KK);boundary.resize(KK);active_boundary.resize(KK);realized.resize(KK);
      for(int a=0;a<int(l.handles.size());++a){
        const Mask h=Mask(1)<<l.handles[a];
        for(int color=0;color<2;++color){
          racks[a].push_back(paper.size());paper.push_back({h,color?h:0});
        }
        for(auto& mo:l.selected)if(mo.anchor==a){
          int i=paper.size();racks[a].push_back(i);paper.push_back({mo.mask,mo.ink});
          for(auto j:mo.hit)legal[j.id].push_back({j.mask,(uint16_t)i,j.boundary});
          anchor[i]=a;
        }
      }
      templates=l.selected.size();
      assert(paper.size()<=KK);
      paper.resize(KK);
      order.resize(KK);iota(order.begin(),order.end(),0);
    }
    void print()const{
      for(auto v:paper){
        for(int x=0;x<NN;++x)cout<<((v.printed>>x&1)?(v.ink>>x&1?'1':'0'):'.');
        cout<<'\n';
      }
      cout.flush();
    }
    int pos(int id)const{return find(order.begin(),order.end(),id)-order.begin();}
    void shift(int id,int at,vector<pair<int,int>>& ops){
      int from=pos(id);assert(from<KK&&at>=0&&at<KK);
      if(from==at)return;
#ifndef NDEBUG
      Mask covered=0;
      for(int i=0;i<from;++i)covered|=paper[order[i]].printed;
      assert(paper[id].printed&~covered);
#endif
      if(from<at)rotate(order.begin()+from,order.begin()+from+1,order.begin()+at+1);
      else rotate(order.begin()+at,order.begin()+from,order.begin()+from+1);
      ops.emplace_back(id,at);
    }
    void after(int id,int base,vector<pair<int,int>>& ops){
      int from=pos(id),q=pos(base);
      shift(id,q+(from>q),ops);
    }
    int payload_cost(Mask mask,Mask goal)const{
      int sum=0;
      for(auto& q:block){
        int req=0,y=0;
        for(int j=0;j<q.f->m;++j){
          int h=q.cols[j];
          req|=int(!(mask>>h&1))<<j;
          y|=int((goal>>h)&1)<<j;
        }
        sum+=q.f->dist[q.st][q.f->best[q.st][req*q.f->q+y]];
      }
      return sum;
    }
    int bare_mask(const BlockInfo& q,Mask goal)const{
      int y=0;for(int j=0;j<q.f->m;++j)y|=int((goal>>q.cols[j])&1)<<j;
      return y;
    }
    vector<pair<int,int>> query(int id,bool emit=true){
      Mask goal=owner.code[id];
      vector<pair<int,int>> ops;
      int count=0;
      if(emit)ops.reserve(90);
      Mask retained=0,locked=0;
      vector<pair<int,int>> keep;
      for(auto [a,p]:active){
        bool use=false;
        if constexpr(STICKY && !MDP_BIAS){
          Mask coverage=paper[p].printed&layout.suffix[active_boundary[p]];
          const Mask handle=Mask(1)<<layout.handles[a];
          if(((goal^paper[p].ink)&(coverage|handle))==0){
            use=true;
            for(auto& b:block){
              int y=bare_mask(b,goal),diff=y^b.f->color[b.st],covered=0;
              for(int j=0;j<b.f->m;++j)covered|=int((coverage>>b.cols[j])&1)<<j;
              if(covered&&(diff&~covered)){use=false;break;}
            }
            if(use){retained|=coverage;locked|=Mask(1)<<a;keep.push_back({a,p});++sticky_kept;}
          }
        }
        if(!use){
          if(emit)after(p,racks[a].back(),ops);
          racks[a].push_back(p);++count;
        }
      }
      restored+=count;active=move(keep);
      int H=racks.size();
      vector<int> bare(H),basecost(H),wanted;
      Mask interesting=0;
      for(auto& b:block){
        int y=bare_mask(b,goal)^b.f->color[b.st];
        for(int j=0;j<b.f->m;++j)if(y>>j&1)interesting|=Mask(1)<<b.cols[j];
      }
      for(int a=0;a<H;++a){
        if(locked>>a&1){bare[a]=-1;continue;}
        const Mask h=Mask(1)<<layout.handles[a];
        int base=-1;
        for(int j=0;j<int(racks[a].size());++j){
          int k=racks[a][j];rank[k]=j;
          if(base<0&&((paper[k].ink^goal)&h)==0)base=j;
        }
        assert(base>=0);
        bare[a]=racks[a][base];basecost[a]=base;
      }
      struct Pick{int id,fee,a;Mask m;};
      vector<Pick> choices;
      for(auto entry:legal[id]){
        int p=entry.sheet;
        int a=anchor[p];
        if(locked>>a&1)continue;
        int cost=rank[p]-basecost[a]+2;
        Mask bits=entry.effect&interesting&~retained;
        boundary[p]=entry.boundary;realized[p]=entry.effect;
        if(bits)choices.push_back({p,cost,a,entry.effect});
      }
      int base=payload_cost(retained,goal),best=base;
      Mask cover=retained;
      if(choices.size()<=9){
        vector<int> temp;
        auto explore=[&](auto&& self,size_t i,Mask used,Mask done,int fee)->void{
          if(i==choices.size()){
            int val=payload_cost(done,goal)+fee;
            ++tries;
            if(val<best){best=val;cover=done;wanted=temp;}
            return;
          }
          self(self,i+1,used,done,fee);
          auto q=choices[i];
          if(!(used>>q.a&1)&&(q.m&~done)){
            temp.push_back(q.id);
            self(self,i+1,used|(Mask(1)<<q.a),done|q.m,fee+q.fee);
            temp.pop_back();
          }
        };
        explore(explore,0,0,retained,0);
      }else{
        Mask taken=0;int fee=0;
        for(;;){
          int j=-1,v=best;
          for(int k=0;k<int(choices.size());++k){
            auto q=choices[k];
            if(taken>>q.a&1)continue;
            int z=payload_cost(cover|q.m,goal)+fee+q.fee;
            ++tries;
            if(z<v)v=z,j=k;
          }
          if(j<0)break;
          auto q=choices[j];cover|=q.m;fee+=q.fee;wanted.push_back(q.id);
          taken|=Mask(1)<<q.a;best=v;
        }
      }
      vector<int> target=bare;
      vector<char> moving(KK);
      for(int id:wanted){
        target[anchor[id]]=id;moving[id]=1;cover|=realized[id];
      }
      for(auto& b:block){
        int req=0,y=bare_mask(b,goal);
        for(int j=0;j<b.f->m;++j)req|=int(!(cover>>b.cols[j]&1))<<j;
        int target=b.f->best[b.st][req*b.f->q+y];
        int d=b.f->dist[b.st][target];
        corrected+=d;count+=d;
        if(emit){
          int offset=b.offset;
          if(locked&&b.st!=target)offset=pos(b.offset+b.f->perm[b.st][0]);
          while(b.st!=target){
            auto k=b.f->first[b.st][target];
            shift(b.offset+k.item,offset+k.place,ops);
            b.st=k.state;
          }
        }else b.st=target;
      }
      for(int a=0;a<H;++a){
        if(locked>>a&1)continue;
        int id=target[a];auto& group=racks[a];
        while(group[0]!=id){
          int first=group[0];if(emit)after(first,id,ops);++access;++count;
          group.erase(group.begin());group.insert(find(group.begin(),group.end(),id)+1,first);
        }
        if(moving[id]){
          if(emit){
            const auto& b=block[boundary[id]];
            const int z=b.offset+b.f->perm[b.st][0];
            int from=pos(id),to=pos(z);
            shift(id,to-(from<to),ops);
          }
          active_boundary[id]=boundary[id];
          ++selected;++count;active.push_back({a,id});group.erase(group.begin());
        }
      }
      if(emit){
        Mask shown=0,cov=0;
        for(int i:order){shown|=paper[i].ink&~cov;cov|=paper[i].printed;}
        assert(shown==goal&&int(ops.size())==count&&count<=2*KK);
      }
      total+=count;
      return ops;
    }
  };
  int training(const Layout& l,const vector<int>& seq){
    Machine s(*this,l);
    for(int id:seq)s.query(id,false);
    return s.total;
  }
  Layout design(){
    vector<int> orders;mt19937 rng(17424521);
    for(int i=0;i<160;++i){int j=rng()%p;while(!orders.empty()&&j==orders.back())j=rng()%p;orders.push_back(j);}
    Layout best=board(BLOCK,HANDLES,0);
    select(best,MOTIF_MODE,8);
    if constexpr(REFINE==3){
      // Every item occurs equally often, and no real requests have been read.
      vector<int> balanced,deck(PP);
      iota(deck.begin(),deck.end(),0);
      for(int pass=0;pass<3;++pass){
        shuffle(deck.begin(),deck.end(),rng);
        if(!balanced.empty()&&deck.front()==balanced.back())swap(deck[0],deck[1]);
        balanced.insert(balanced.end(),deck.begin(),deck.end());
      }
      int bound=training(best,balanced);
      static constexpr int hs[]={20,12,24,16,14,18,22,10};
      for(int t=0;Clock::now()+chrono::milliseconds(35)<stop;++t){
        auto layout=board(BLOCK,hs[t%8],t>=8?t:0);
        select(layout,MOTIF_MODE,(t%3==0)?8:(t%3==1)?6:9);
        if(Clock::now()>=stop)break;
        int value=training(layout,balanced);
        ++trials;
        if(value<bound){bound=value;best=move(layout);}
      }
    }else if constexpr(REFINE==2){
      // Independent catalogue-only validation sequences, known distribution.
      vector<int> other;for(int i=0;i<161;++i){int j=rng()%p;while(!other.empty()&&j==other.back())j=rng()%p;other.push_back(j);}
      auto assess=[&](const Layout& z){return training(z,orders)+training(z,other);};
      int bound=assess(best);
      const auto early=started+chrono::milliseconds(DESIGN_MS*53/100);
      for(int t=1;Clock::now()<early;++t){
        int hs[]={12,16,20,24};
        auto l=board(BLOCK,hs[t%4],t);
        select(l,MOTIF_MODE,6+2*(t%4));
        int val=assess(l);++trials;
        if(val<bound)best=move(l),bound=val;
      }
      auto here=best;int score=bound;
      auto refresh=[&](Motif& a){
        a.hit.clear();
        for(int i=0;i<p;++i){
          auto [mask,ix]=here.effect(a.mask,(code[i]^a.ink)&a.mask);
          if(popcount(mask)>=4)a.hit.push_back({mask,(uint16_t)i,(uint8_t)ix});
        }
      };
      for(int i=0;Clock::now()<stop && !here.selected.empty();++i){
        int j=rng()%here.selected.size();
        auto& a=here.selected[j];Motif previous=a;
        int mode=rng()%6;
        if(mode==0){
          int new_id=rng()%here.handles.size();
          int cnt=0;for(auto& x:here.selected)cnt+=x.anchor==new_id;
          if(cnt>=10||new_id==a.anchor)continue;
          a.anchor=new_id;Mask h=Mask(1)<<here.handles[new_id];
          a.mask=(a.mask&here.payload)|h;a.ink=(a.ink&here.payload)|(code[rng()%p]&h);
        }else if(mode<=2){
          int x=rng()%64;
          if(!(here.payload>>x&1))continue;
          if(mode==1){a.mask&=~(Mask(1)<<x);a.ink&=a.mask;}
          else{a.mask|=Mask(1)<<x;a.ink=(a.ink&~(Mask(1)<<x))|(code[rng()%p]&(Mask(1)<<x));}
        }else{
          int i=rng()%p,j=rng()%p;
          if(!previous.hit.empty()&&rng()%3!=0)i=previous.hit[rng()%previous.hit.size()].id;
          int work=0;
          for(int z=0;z<12;++z){
            int q=rng()%p,k=popcount(~(code[q]^code[i])&here.payload);
            if(k>work)work=k,j=q;
          }
          Mask h=Mask(1)<<here.handles[a.anchor];
          if(mode==3)a.mask=here.payload|h;
          else{
            a.mask=(here.payload&~(code[i]^code[j]))|h;
            if(mode==5)a.mask&=(~(code[i]^code[rng()%p])|h);
          }
          a.ink=a.mask&code[i];
        }
        if(a.mask==previous.mask&&a.ink==previous.ink){a=move(previous);continue;}
        refresh(a);
        if(a.hit.empty()){a=move(previous);continue;}
        int v=assess(here);++trials;
        if(v<=score+int(rng()%6)){
          score=v;
          if(v<bound){bound=v;best=here;}
        }else a=move(previous);
      }
    }else if constexpr(REFINE){
      int val=training(best,orders);
      for(int t=1;Clock::now()<stop;++t){
        const int h[]={12,16,20,24};
        auto plan=board(BLOCK,h[t%4],t);
        select(plan,MOTIF_MODE,6+2*(t%4));
        if(Clock::now()>=stop)break;
        int v=training(plan,orders);++trials;
        if(v<val){best=move(plan);val=v;}
      }
    }
    return best;
  }
  void solve(){
    Layout l=design();
    auto d=chrono::duration_cast<chrono::microseconds>(Clock::now()-started).count();
    Machine machine(*this,l);
    machine.print();
    for(int i=0;i<r;++i){
      int id;cin>>id;if(!cin||id<0)return;
      auto ops=machine.query(id);
      cout<<ops.size()<<'\n';
      for(auto [a,b]:ops)cout<<a<<' '<<b<<'\n';
      cout.flush();
    }
    cerr<<"Raw score = "<<machine.total<<" templates="<<machine.templates<<" handles="<<l.handles.size()
        <<" chosen="<<machine.selected<<" restored="<<machine.restored<<" access="<<machine.access
        <<" corrected="<<machine.corrected<<" exact_subsets="<<machine.tries<<" design_trials="<<trials
        <<" learned="<<generated<<" sticky_kept="<<machine.sticky_kept<<" setup_usec="<<d<<'\n';
  }
};
}
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Menu m;if(m.read())m.solve();
  return 0;
}

