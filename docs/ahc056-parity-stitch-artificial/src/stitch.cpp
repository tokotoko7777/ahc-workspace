#define main archived_main_056
#include "frozen40.cpp"
#undef main
// Frozen-path artificial entry only. Never calls the archived main/solve/timer.
namespace lab {
using Vi=std::vector<int>;
const int n=5;
const int jump[4]={-n,n,-1,1};
const int cap=8192;
struct A {int c,q,d,ac,aq;};
using Events=std::vector<A>;
using M=std::array<Vi,2>;
struct Bound {int nodes=0;int64_t checks=0;bool full=true;int limit=cap;
    bool tick(){if(nodes>=limit){full=false;return false;}++nodes;return true;}};
struct Ans {Program p; Bound b;};
struct T {Problem p; Vi nu; std::string name; int toy=0;};
int maxv(const Vi& a){return *max_element(a.begin(),a.end());}
int labelC(const Events& a){int x=0;for(auto r:a)x=max(x,r.c);return x+1;}
int labelQ(const Events& a){int x=0;for(auto r:a)x=max(x,r.q);return x+1;}
Program no(){Program x;x.C=10000;return x;}
bool ok(const Program& p){return p.C<10000;}
Program emit(const T& t,const Vi& c,const Vi& q){
 int C=maxv(c)+1,Q=maxv(q)+1;
 assert(C>0&&Q>0);
 const int z=q[0];
 auto rq=[z](int k){return k<0?k:k==0?z:k==z?0:k;};
 Program f{C,Q,Vi(n*n,-1),{}};
 Vi ids(C*Q,-1);
 for(int i=0;i<int(c.size());++i){
    const int v=t.p.positions[i];
    if(f.initial[v]<0)f.initial[v]=c[i];
    Rule r{c[i],rq(q[i]),t.nu[i]>=0?c[t.nu[i]]:-1,
           i+1<int(q.size())?rq(q[i+1]):-1,t.p.dirs[i]};
    const int k=r.c*Q+r.q;
    if(ids[k]<0){ids[k]=f.rules.size();f.rules.push_back(r);}
    else{
        auto& s=f.rules[ids[k]];
        if(s.d!=r.d||(s.a>=0&&r.a>=0&&s.a!=r.a)
                   ||(s.s>=0&&r.s>=0&&s.s!=r.s))return no();
        if(s.a<0)s.a=r.a;
        if(s.s<0)s.s=r.s;
    }
 }
 for(auto& x:f.initial)if(x<0)x=0;
 for(auto& a:f.rules){if(a.a<0)a.a=0;if(a.s<0)a.s=0;}
 return f;
}
std::pair<Vi,Vi> capture(const T& t,const Program& f){
 assert(ok(f)&&f.C>0&&f.Q>0&&f.initial.size()==n*n);
 Vi l(f.C*f.Q,-1);
 for(int i=0;i<int(f.rules.size());++i) {
     auto x=f.rules[i];
     assert(0<=x.c&&x.c<f.C&&0<=x.q&&x.q<f.Q&&0<=x.a&&x.a<f.C
            &&0<=x.s&&x.s<f.Q&&0<=x.d&&x.d<4);
     assert(l[x.c*f.Q+x.q]==-1);
     l[x.c*f.Q+x.q]=i;
 }
 auto state=f.initial;
 for(int c:state)assert(0<=c&&c<f.C);
 int where=t.p.stops.front(),q=0,stop=1;
 Vi cs,qs;
 for(int i=0;i<int(t.p.positions.size());++i){
    assert(where==t.p.positions[i]&&stop<t.p.k);
    int id=l[state[where]*f.Q+q];
    assert(id>=0);
    auto x=f.rules[id];
    assert(x.d==t.p.dirs[i]);
    cs.push_back(state[where]);qs.push_back(q);
    state[where]=x.a;q=x.s;
    int z=where+jump[x.d];
    assert(find(t.p.adj[where].begin(),t.p.adj[where].end(),z)!=t.p.adj[where].end());
    where=z;if(where==t.p.stops[stop])++stop;
 }
 assert(stop==t.p.k);
 return {cs,qs};
}
Vi dense(Vi a){
 Vi v=a;
 sort(v.begin(),v.end());v.erase(unique(v.begin(),v.end()),v.end());
 for(int& x:a) x=lower_bound(v.begin(),v.end(),x)-v.begin();
 return a;
}
Program normal(const T& t,const Program& p) {
 auto [a,b]=capture(t,p);
 auto f=emit(t,dense(a),dense(b));
 assert(ok(f)&&f.cost()<=p.cost());
 return f;
}
Events events(const T& t,const Program& p){
 auto [c,q]=capture(t,p);
 Events a;
 for(int j=0;j<int(c.size());++j)
    a.push_back({c[j],q[j],t.p.dirs[j],t.nu[j]<0?-1:c[t.nu[j]],j+1<int(q.size())?q[j+1]:-1});
 return a;
}
Program single(const T& t){
 std::vector<std::string> words;
 const int m=t.p.positions.size();
 for(int i=0;i<m;++i){
    std::string w;
    for(int j=i;j>=0;j=t.nu[j])w+=char('a'+t.p.dirs[j]);
    words.push_back(w);
 }
 std::set<std::string> v(words.begin(),words.end());
 std::vector<std::string> z;
 for(auto x:v){bool ext=false;for(auto y:v)if(x!=y&&y.starts_with(x))ext=true;
               if(!ext)z.push_back(x);}
 auto extension=[&](const std::string& w){
    auto i=find_if(z.begin(),z.end(),[&](const auto& y){return y.starts_with(w);});
    assert(i!=z.end());return int(i-z.begin());
 };
 // A short observed suffix does not choose its next representative afresh:
 // the deterministic rule must advance its CURRENT maximal representative.
 Program f{int(z.size()),1,Vi(n*n,-1),{}};
 for(int i=0;i<m;++i){
    const int p=t.p.positions[i];
    if(f.initial[p]<0)f.initial[p]=extension(words[i]);
 }
 for(auto& x:f.initial)if(x<0)x=0;
 for(int c=0;c<f.C;++c)
     f.rules.push_back({c,0,extension(z[c].substr(1)),0,int(z[c][0]-'a')});
 return f;
}
Ans exact_sched(const T& t,const Program& seed,int mode){
 const int m=t.p.positions.size();
 Vi q(m);
 for(int j=0;j<m;++j)q[j]=mode==0?j*2/m:j%2;
 auto [cs,qs]=capture(t,seed);
 assert(qs==q);
 Ans out{seed,{}};
 int L=1;
 for(int state=0;state<2;++state){
    std::set<std::pair<int,int>> req;
    for(int j=0;j+1<m;++j)if(q[j]==state)req.emplace(t.p.dirs[j],q[j+1]);
    int need=0;
    if(q.back()==state&&none_of(req.begin(),req.end(),[&](auto x){return x.first==t.p.dirs.back();}))need=1;
    L=max(L,int(req.size())+need);
 }
 Vi c(m,-1);
 auto good=[&](int i) {
    for(int x=0;x<=i;++x)for(int y=0;y<x;++y){
        ++out.b.checks;
        if(q[x]!=q[y]||c[x]!=c[y])continue;
        if(t.p.dirs[x]!=t.p.dirs[y]||(x+1<m&&q[x+1]!=q[y+1]))return false;
        if(t.nu[x]>=0&&t.nu[y]>=0&&t.nu[x]<=i&&t.nu[y]<=i&&c[t.nu[x]]!=c[t.nu[y]])return false;
    }
    return true;
 };
 for(int budget=L;budget<out.p.C;++budget){
    auto dfs=[&](auto& f,int i,int m0)->bool{
       if(i==m){out.p=emit(t,c,q);assert(ok(out.p));return true;}
       for(int x=0;x<=min(m0+1,budget-1);++x){
          if(!out.b.tick())return false;
          c[i]=x;
          if(good(i)&&f(f,i+1,max(m0,x)))return true;
          if(!out.b.full)return false;
       }
       return false;
    };
    if(dfs(dfs,0,-1)||!out.b.full)break;
 }
 return out;
}
void merge(Vi& a,int x,int y){
 int u=a[x],v=a[y];
 if(u==v)return;
 for(auto& s:a)if(s==v)s=u;
 a=dense(a);
}
bool closure(const Events& a,Vi& c,Vi& q,Bound& b) {
 for(;;){
    const int Q=maxv(q)+1,C=maxv(c)+1;
    struct R{int d=-1,ac=-1,aq=-1;};
    std::vector<R> seen(C*Q);
    bool again=false;
    for(auto x:a){
       ++b.checks;
       auto &v=seen[c[x.c]*Q+q[x.q]];
       if(v.d>=0&&x.d!=v.d)return false;
       v.d=x.d;
       if(x.ac>=0){
           if(v.ac>=0&&c[v.ac]!=c[x.ac]){merge(c,v.ac,x.ac);again=true;break;}
           v.ac=x.ac;
       }
       if(x.aq>=0){
           if(v.aq>=0&&q[v.aq]!=q[x.aq]){merge(q,v.aq,x.aq);again=true;break;}
           v.aq=x.aq;
       }
    }
    if(!again)return true;
 }
}
Program quotient_emit(const T&t,const Events&a,const Vi&c,const Vi&q){
 Vi x,y;
 for(auto r:a){x.push_back(c[r.c]);y.push_back(q[r.q]);}
 return emit(t,x,y);
}
Ans exact_global(const T&t,const Program& p,int limit=cap){
 Events a=events(t,p);
 Vi c(p.C),q(p.Q);iota(c.begin(),c.end(),0);iota(q.begin(),q.end(),0);
 Ans ans{p,{}};ans.b.limit=limit;
 std::set<std::pair<Vi,Vi>> memo;
 auto dfs=[&](auto& f,const Vi& c,const Vi& q)->void{
    if(!memo.emplace(c,q).second)return;
    int value=maxv(c)+maxv(q)+2;
    if(value<ans.p.cost()){
        ans.p=quotient_emit(t,a,c,q);assert(ok(ans.p)&&ans.p.cost()==value);
    }
    int target=0;
    for(auto r:a)target|=1<<r.d;
    int dirs=std::popcount(unsigned(target));
    int LB=dirs<=1?2:dirs<=2?3:4;
    if(ans.p.cost()==LB)return; // certifies the optimum for this restricted branch set too
    for(int side=0;side<2;++side) {
       const auto& z=side?q:c;
       for(int i=0;i<int(z.size());++i)for(int j=0;j<i;++j)if(z[i]!=z[j]){
           if(!ans.b.tick())return;
           Vi cc=c,qq=q;
           if(side)merge(qq,i,j);else merge(cc,i,j);
           if(closure(a,cc,qq,ans.b))f(f,cc,qq);
           if(!ans.b.full||ans.p.cost()==LB)return;
       }
    }
 };
 dfs(dfs,c,q);return ans;
}
struct Phases{
 const T& t;
 Events a;
 M colors,states; // local->old global labels, indexed separately on E/O
 std::array<std::vector<A>,2> keys;
 explicit Phases(const T& t,const Program&p):t(t),a(events(t,p)){
    for(int i=0;i<int(a.size());++i){
       const auto r=a[i];int u=i&1;
       colors[u].push_back(r.c);states[u].push_back(r.q);
       auto at=std::find_if(keys[u].begin(),keys[u].end(),[&](A x){return x.c==r.c&&x.q==r.q;});
       if(at==keys[u].end())keys[u].push_back(r);
       else{
           assert(at->d==r.d);
           if(r.ac>=0){assert(at->ac<0||at->ac==r.ac);at->ac=r.ac;}
           if(r.aq>=0){assert(at->aq<0||at->aq==r.aq);at->aq=r.aq;}
       }
    }
    for(auto* xs:{&colors,&states})for(auto& a:*xs){
       sort(a.begin(),a.end());a.erase(unique(a.begin(),a.end()),a.end());
    }
    auto id=[](const Vi& a,int v){
       if(v<0)return -1;
       const auto it=lower_bound(a.begin(),a.end(),v);
       assert(it!=a.end()&&*it==v);return int(it-a.begin());
    };
    for(int u=0;u<2;++u)for(auto& r:keys[u]){
       r.c=id(colors[u],r.c);r.q=id(states[u],r.q);r.ac=id(colors[u],r.ac);r.aq=id(states[u^1],r.aq);
    }
 }
 int cc(int side)const{return colors[side].size();}
 int qq(int side)const{return states[side].size();}
 int lower()const{return max(cc(0),cc(1))+max(qq(0),qq(1));}
 Vi ident(const M&m)const{
    Vi x(m[0].size(),-1);
    for(int u=0;u<int(x.size());++u){
       auto it=lower_bound(m[1].begin(),m[1].end(),m[0][u]);
       if(it!=m[1].end()&&*it==m[0][u])x[u]=it-m[1].begin();
    }
    return x;
 }
 Program render(const Vi& c,const Vi& q)const{
    auto lab=[](const M&m,const Vi& a){
        M x;
        const int X=m[0].size(),Y=m[1].size();
        x[0].resize(X);iota(x[0].begin(),x[0].end(),0);
        x[1].assign(Y,-1);
        for(int i=0;i<X;++i)if(a[i]>=0){
            assert(a[i]<Y&&x[1][a[i]]<0);x[1][a[i]]=i;
        }
        int next=X;
        for(int& y:x[1])if(y<0)y=next++;
        return x;
    };
    M c0=lab(colors,c),q0=lab(states,q);
    Vi c1,q1;
    for(int i=0;i<int(a.size());++i){
        int h=i&1;
        int ci=lower_bound(colors[h].begin(),colors[h].end(),a[i].c)-colors[h].begin();
        int qi=lower_bound(states[h].begin(),states[h].end(),a[i].q)-states[h].begin();
        c1.push_back(c0[h][ci]);q1.push_back(q0[h][qi]);
    }
    return emit(t,dense(c1),dense(q1));
 }
 bool allmatch(const Vi& c,const Vi&q,Bound& b)const{
    for(auto l:keys[0])for(auto r:keys[1]){
       ++b.checks;
       if(c[l.c]!=r.c||q[l.q]!=r.q)continue;
       if(l.d!=r.d)return false;
       if(l.ac>=0&&r.ac>=0&&c[l.ac]!=r.ac)return false;
       if(l.aq>=0&&r.aq>=0&&q[r.aq]!=l.aq)return false;
    }
    return true;
 }
 Ans exact(int limit=cap)const{
    auto ci=ident(colors),qi=ident(states);
    Ans y{render(ci,qi),{}};y.b.limit=limit;
    assert(ok(y.p)&&allmatch(ci,qi,y.b));
    const int bound=lower();
    if(y.p.cost()==bound)return y;
    const int cv=cc(0)+cc(1)+qq(0)+qq(1);
    // -1 = source left unmatched; -2 = not assigned yet on E.
    Vi c(cc(0),-2),q(qq(0),-2);
    auto walk=[&](auto& self,int side,int i,int used,int color_pairs,int state_pairs)->void{
       if(!y.b.full||y.p.cost()==bound)return;
       auto& z=side?q:c;
       const auto& orig=side?qi:ci;
       const int R=side?qq(1):cc(1);
       int gain=color_pairs+state_pairs+min(int(z.size())-i,R-std::popcount(unsigned(used)));
       if(!side)gain+=min(qq(0),qq(1));
       if(cv-gain>=y.p.cost())return;
       if(i==int(z.size())){
          if(!side){self(self,1,0,0,color_pairs,0);return;}
          if(!y.b.tick())return;
          if(allmatch(c,q,y.b)){
             Program y0=render(c,q);assert(ok(y0)&&cv-color_pairs-state_pairs==y0.cost());
             if(y0.cost()<y.p.cost())y.p=move(y0);
          }
          return;
       }
       auto go=[&](int x){
          if(!y.b.full||(x>=0&&(used>>x&1)))return;
          if(!y.b.tick())return;
          z[i]=x;
          self(self,side,i+1,used|(x<0?0:1<<x),
               color_pairs+(!side&&x>=0),state_pairs+(side&&x>=0));
          z[i]=-2;
       };
       go(orig[i]);
       for(int x=0;x<R;++x)if(x!=orig[i])go(x);
       if(orig[i]>=0)go(-1);
    };
    walk(walk,0,0,0,0,0);
    return y;
 }
 Program separated(bool split_color)const{
    Vi c(cc(0),-1),q(qq(0),-1);
    if(split_color){for(int j=0;j<min(qq(0),qq(1));++j)q[j]=j;}
    else{for(int j=0;j<min(cc(0),cc(1));++j)c[j]=j;}
    auto z=render(c,q);
    assert(ok(z)&&z.cost()==(split_color?cc(0)+cc(1)+max(qq(0),qq(1)):max(cc(0),cc(1))+qq(0)+qq(1)));
    return z;
 }
};
Program toy(const T& t) {
 if(t.toy==2)return emit(t,Vi{0,2,0,2,1,0,1},Vi{0,2,1,0,1,2,0});
 assert(t.toy==3);
 return emit(t,Vi{3,0,3,1,3,1,2,1},Vi(8,0));
}
std::string encode(const Program& p){
 std::ostringstream os;
 os<<'['<<p.C<<','<<p.Q<<",[";
 for(int j=0;j<int(p.initial.size());++j){if(j)os<<',';os<<p.initial[j];}
 os<<"],[";
 for(int i=0;i<int(p.rules.size());++i){
   if(i)os<<',';
   auto x=p.rules[i];os<<'['<<x.c<<','<<x.q<<','<<x.a<<','<<x.s<<','<<x.d<<']';
 }
 os<<"]]";
 return os.str();
}
void best(Program& a,Program b){if(b.cost()<a.cost())a=move(b);}
void show_bound(const Bound& b){cout<<'['<<b.full<<','<<b.nodes<<','<<b.checks<<']';}
T read(){
 T t;Problem& p=t.p;int E,K,X;
 cin>>t.name>>E>>K>>X>>t.toy;
 p.n=n;p.t=X;p.k=K;p.adj.resize(n*n);p.stops.resize(K);
 for(int i=0;i<E;++i){int x,y;cin>>x>>y;p.adj[x].push_back(y);p.adj[y].push_back(x);}
 for(int& x:p.stops)cin>>x;
 p.dirs.resize(X);for(int& x:p.dirs)cin>>x;
 int cur=p.stops[0],k=1;
 for(auto x:p.dirs){
   p.positions.push_back(cur);
   int z=cur+jump[x];
   assert(find(p.adj[cur].begin(),p.adj[cur].end(),z)!=p.adj[cur].end());
   assert((cur/n+cur%n)%2!=(z/n+z%n)%2);
   cur=z;if(k<K&&cur==p.stops[k])++k;
 }
 assert(k==K&&cur==p.stops.back());
 t.nu.resize(X);
 Vi back(n*n,-1);
 for(int i=X-1;i>=0;--i){t.nu[i]=back[p.positions[i]];back[p.positions[i]]=i;}
 return t;
}
void trial(const T& t){
 Problem p=t.p;
 const int m=p.t;
 FlatCompile fc(m);WildCompile wc(m);
 const int qmax=min(m,2+int(2*sqrt(double(m))));
 Program fixed=no(),manual=no(),two[2];
 std::vector<Program> pool;
 int compile_count=0;
 for(int q=1;q<=max(2,qmax);++q){
    if(q>m&&q!=2)continue;
    for(int mode=0;mode<7;++mode){
       Program f=normal(t,(mode==6?wc.compile(p,q,2):fc.compile(p,q,mode)));
       compile_count++;
       assert(p.positions==t.p.positions&&p.dirs==t.p.dirs);
       best(fixed,f);
       if(q==2&&mode<2)two[mode]=f;
       if(q<=qmax)pool.push_back(move(f));
    }
 }
 if(t.toy){manual=normal(t,toy(t));pool.push_back(manual);}
 auto solok=single(t);
 auto p2=exact_sched(t,two[1],1),b2=exact_sched(t,two[0],0);
 stable_sort(pool.begin(),pool.end(),[](auto&a,auto&b){return tuple(a.cost(),a.C,a.Q)<tuple(b.cost(),b.C,b.Q);});
 std::set<std::pair<Vi,Vi>> used;
 std::vector<Program> parents;
 for(auto& a:pool)if(used.insert(capture(t,a)).second){
    parents.push_back(a);if(parents.size()==4)break;
 }
 assert(!parents.empty());
 Program dg=no(),dq=no(),pc=no(),pq=no();
 std::vector<std::tuple<Program,Ans,Ans,Program,Program,int>> each;
 for(auto& a:parents){
   Phases y(t,a);
   auto g=exact_global(t,a),d=y.exact();
   auto c=y.separated(true),q=y.separated(false);
   best(dg,g.p);best(dq,d.p);best(pc,c);best(pq,q);
   each.emplace_back(a,g,d,c,q,y.lower());
 }
 std::vector<std::pair<std::string,Program>> arms={{"F",fixed},{"Q1",solok},{"P2",two[1]},{"B2",two[0]},
  {"P2_exact",p2.p},{"B2_exact",b2.p},{"G",dg},{"PC",pc},{"PQ",pq},{"D",dq}};
 for(const auto&[k,f]:arms){capture(t,f);}
 cout<<"{\"name\":\""<<t.name<<"\",\"compiled\":"<<compile_count<<",\"p2proof\":";
 show_bound(p2.b);cout<<",\"b2proof\":";show_bound(b2.b);
 cout<<",\"arms\":{";
 for(int i=0;i<int(arms.size());++i){if(i)cout<<',';cout<<'\"'<<arms[i].first<<"\":"<<encode(arms[i].second);}
 cout<<"},\"parents\":[";
 auto one=[&](const auto& it){
    auto& [f,g,d,c,q,lb]=it;
    cout<<"{\"raw\":"<<encode(f)<<",\"g\":"<<encode(g.p)<<",\"d\":"<<encode(d.p)
        <<",\"pc\":"<<encode(c)<<",\"pq\":"<<encode(q)<<",\"lb\":"<<lb<<",\"gproof\":";
    show_bound(g.b);cout<<",\"dproof\":";show_bound(d.b);cout<<'}';
 };
 for(int i=0;i<int(each.size());++i){if(i)cout<<',';one(each[i]);}
 cout<<']';
 if(t.toy){
    Phases y(t,manual);
    Ans g=exact_global(t,manual),d=y.exact();
    auto mx=std::make_tuple(manual,g,d,y.separated(true),y.separated(false),y.lower());
    cout<<",\"hand\":";one(mx);
    auto g0=exact_global(t,manual,0),d0=y.exact(0);
    assert(g0.p.cost()==manual.cost()&&d0.p.cost()==manual.cost());
    assert(capture(t,g0.p)==capture(t,manual));
    cout<<",\"budget0\":{\"g\":"<<encode(g0.p)<<",\"d\":"<<encode(d0.p)<<",\"gproof\":";
    show_bound(g0.b);cout<<",\"dproof\":";show_bound(d0.b);cout<<'}';
 }
 cout<<"}\n";
}
}
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 int n;cin>>n;assert(n>=2);
 for(int k=0;k<n;++k) lab::trial(lab::read());
 std::string unexpected;assert(!(cin>>unexpected));
}
