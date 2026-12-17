#define main archived_main_056
#include "frozen40.cpp"
#undef main
namespace candidate {
using VI=std::vector<int>;
constexpr int N=3, V=9, DELTA[4]={-3,3,-1,1}, MAX_NODES=50000;
const char CHR[]="UDLRS";
struct Inst {std::string id; Problem p; std::vector<VI> alt; VI classic;};
struct Result {Program ans; bool found=false;uint64_t nodes=0, hits=0,checks=0;
 int through=1; bool full=true;};
struct Slot {int i, j, d, hits, times, key, p; bool live;};
Inst input() {
 Inst f;
 int E,K,X,T,R;
 cin>>f.id>>E>>K>>X>>T>>R;
 auto &p=f.p;p.n=N;p.k=K;p.t=T;p.adj.resize(V);p.stops.resize(K);
 for(int i=0;i<E;++i){int a,b;cin>>a>>b;p.adj[a].push_back(b);p.adj[b].push_back(a);}
 for(auto& t:p.stops)cin>>t;
 f.classic.resize(X);for(auto& d:f.classic)cin>>d;
 for(int i=0;i<R;++i){int n;cin>>n;VI v(n);for(auto& d:v)cin>>d;f.alt.push_back(v);}
 assert(T>X&&T-X<=2);
 return f;
}
std::array<std::array<int,5>,V> table(const Problem&p){
 std::array<std::array<int,5>,V> z{};
 for(int i=0;i<V;++i){
    for(int j=0;j<4;++j){
       const int v=i+DELTA[j];
       z[i][j]=(find(p.adj[i].begin(),p.adj[i].end(),v)==p.adj[i].end())?i:v;
    }
    z[i][4]=i;
 }
 return z;
}
VI physical(const Problem&p,const VI&steps){
 auto a=table(p);
 VI path{p.stops[0]};
 int s=1;
 for(int d:steps){
    assert(d>=0&&d<4&&s<p.k);
    const int u=path.back(),v=a[u][d];
    assert(u!=v);
    path.push_back(v);
    if(v==p.stops[s])++s;
 }
 assert(s==p.k&&path.size()<=size_t(p.t+1));
 return path;
}
VI waits(const VI& path,VI sites){
 VI res;
 for(int i=0;i<int(path.size());++i){
    res.push_back(path[i]);
    for(int x:sites)if(i==x){
        assert(i<int(path.size())-1);res.push_back(path[i]);
    }
 }
 return res;
}
std::vector<std::pair<int,int>> capture(const Problem&p,const VI&path,const Program&r){
 auto a=table(p);VI ids(r.C*r.Q,-1),col=r.initial;int q=0;
 std::vector<std::pair<int,int>>out;
 assert(r.initial.size()==V&&r.C>=1&&r.Q>=1&&r.rules.size()<=size_t(p.t));
 for(int i=0;i<int(r.rules.size());++i){
    auto x=r.rules[i];
    assert(0<=x.c&&x.c<r.C&&0<=x.q&&x.q<r.Q&&0<=x.a&&x.a<r.C&&0<=x.s&&x.s<r.Q&&0<=x.d&&x.d<=4);
    assert(ids[x.c*r.Q+x.q]<0);ids[x.c*r.Q+x.q]=i;
 }
 for(int i=0;i+1<int(path.size());++i){
    int u=path[i],v=path[i+1],c=col[u];
    assert(0<=c&&c<r.C);
    int id=ids[c*r.Q+q];assert(id>=0);
    out.emplace_back(c,q);
    auto rule=r.rules[id];
    assert(a[u][rule.d]==v);
    col[u]=rule.a;q=rule.s;
 }
 return out;
}
std::vector<Slot> pick(const Problem&p,const VI& path,const VI&ds,const Program&w,int& has,int& count_union){
 auto a=table(p);auto seq=capture(p,path,w);
 struct U {int cnt=0,dir=-1,first=-1;};
 std::vector<U>t(w.C*w.Q);
 for(int i=0;i<int(seq.size());++i){
   auto [c,q]=seq[i];auto &z=t[c*w.Q+q];
   if(!z.cnt)z={0,ds[i],i};
   assert(z.dir==ds[i]);++z.cnt;
 }
 std::vector<Slot> all;
 std::set<int> un;
 for(int i=0;i<int(seq.size());++i){
    int u=path[i],h=0,b=-1;
    for(int k=0;k<int(t.size());++k)if(t[k].cnt>0&&a[u][t[k].dir]==u){
        ++h;un.insert(k);
        if(b<0||tuple(-t[k].cnt,t[k].dir,t[k].first)<tuple(-t[b].cnt,t[b].dir,t[b].first))b=k;
    }
    if(h){
       auto v=t[b];
       bool live=find(path.begin()+i+1,path.end()-1,u)!=path.end()-1;
       all.push_back({i,v.first,v.dir,h,v.cnt,b,u,live});
    }
 }
 has=all.size();count_union=un.size();
 sort(all.begin(),all.end(),[](auto x,auto y){return tuple(-x.hits,!x.live,x.i)<tuple(-y.hits,!y.live,y.i);});
 std::vector<Slot>out;std::set<int> seen;
 for(auto r:all)if(seen.insert(r.p).second){out.push_back(r);if(out.size()==6)break;}
 return out;
}
VI compute_masks(const Problem&p,const VI&path,bool alias) {
 auto a=table(p);
 VI out;
 for(int i=0;i+1<int(path.size());++i) {
    int u=path[i],v=path[i+1],mask=0;
    for(int d=0;d<5;++d)if(a[u][d]==v&&(u!=v||d==4||alias))mask|=1<<d;
    assert(mask);
    out.push_back(mask);
 }
 return out;
}
Result solve(const Problem&p,const VI&path,bool allow,int l,int r,int top,bool rev) {
 Result res;
 assert(int(path.size())-1<=p.t);
 const VI mask=compute_masks(p,path,allow);
 const int m=mask.size();
 assert((l<0&&r<0)||(0<=l&&l<r&&r<m));
 for(int sum=2;sum<=top;++sum)for(int c=1;c<sum;++c){
    int C=c,Q=sum-C;
    VI init(V,-1),paint(V,-1);
    std::vector<Rule> rules(C*Q,{-1,-1,-1,-1,-1});
    auto dfs=[&](auto &dfs,int z,int q,int mc,int mq,int anchor)->bool{
        if(z==m){
            res.ans=Program{C,Q,init,{}};
            for(int &x:res.ans.initial)if(x<0)x=0;
            for(auto x:rules)if(x.d>=0)res.ans.rules.push_back(x);
            res.found=true;
            return true;
        }
        if(res.nodes>=MAX_NODES){res.full=false;return false;}
        ++res.nodes;
        const int v=path[z];
        const int old=paint[v];
        int n=old<0?min(C,mc+2):1;
        for(int k=0;k<n;++k) {
            const int c=old<0?(rev?n-1-k:k):old;
            const int mc2=max(mc,c);
            int key=c*Q+q;
            int mark=z==l?key:anchor;
            if(z==r&&key!=mark)continue;
            if(old<0)init[v]=c;
            auto &x=rules[key];
            if(x.d>=0) {
                ++res.checks;
                if(mask[z]>>x.d&1) {
                    ++res.hits;paint[v]=x.a;
                    if(dfs(dfs,z+1,x.s,max(mc2,x.a),max(mq,x.s),mark))return true;
                    paint[v]=old;
                }
            }else{
                for(int d=0;d<5;++d)if(mask[z]>>d&1){
                    int A=z+1==m?1:min(C,mc2+2);
                    int B=z+1==m?1:min(Q,mq+2);
                    for(int i=0;i<A;++i)for(int j=0;j<B;++j){
                        ++res.checks;
                        int ac=rev?A-1-i:i,aq=rev?B-1-j:j;
                        x={c,q,ac,aq,d};paint[v]=ac;
                        if(dfs(dfs,z+1,aq,max(mc2,ac),max(mq,aq),mark))return true;
                        x={-1,-1,-1,-1,-1};paint[v]=old;
                        if(!res.full)goto done_new;
                    }
                }
            }
            done_new:
            if(old<0)init[v]=-1;
            if(!res.full)return false;
        }
        return false;
    };
    if(dfs(dfs,0,0,-1,0,-1)){
        res.through=sum-1;
        capture(p,path,res.ans);
        assert(res.ans.cost()==sum);
        return res;
    }
    if(!res.full){res.through=sum-1;return res;}
    if(c==sum-1)res.through=sum;
 }
 return res;
}
void vi(const VI& x){
 cout<<'[';
 for(int i=0;i<int(x.size());++i){if(i)cout<<',';cout<<x[i];}
 cout<<']';
}
void prog(const Program&p){
 cout<<'['<<p.C<<','<<p.Q<<',';vi(p.initial);cout<<",[";
 for(int k=0;k<int(p.rules.size());++k){
    if(k)cout<<',';
    auto x=p.rules[k];cout<<'['<<x.c<<','<<x.q<<','<<x.a<<','<<x.s<<','<<x.d<<']';
 }
 cout<<"]]";
}
void arm(const VI& path,const Result& r){
 cout<<"{\"path\":";vi(path);
 cout<<",\"checked\":"<<r.checks<<",\"hits\":"<<r.hits<<",\"nodes\":"<<r.nodes
     <<",\"through\":"<<r.through<<",\"full\":"<<r.full<<",\"program\":";
 if(r.found)prog(r.ans);else cout<<"null";
 cout<<'}';
}
void do_one(Inst f) {
 auto &p=f.p;
 const VI classic=physical(p,f.classic);
 p.positions.assign(classic.begin(),classic.end()-1);p.dirs=f.classic;
 const int X=f.classic.size(),Qmax=min(X,2+int(2*sqrt(double(X))));
 FlatCompile fc(X);WildCompile wc(X);
 Program old;old.C=10000;
 int oq=0,om=0,progs=0;
 for(int q=1;q<=Qmax;++q)for(int m=0;m<7;++m){
    const Program s=m<6?fc.compile(p,q,m):wc.compile(p,q,2);
    ++progs;
    capture(p,classic,s);
    if(tuple(s.cost(),s.C,s.Q)<tuple(old.cost(),old.C,old.Q)){
        old=s;oq=q;om=m;
    }
 }
 assert(p.positions==VI(classic.begin(),classic.end()-1)&&p.dirs==f.classic);
 int possible,keys;
 const auto slots=pick(p,classic,f.classic,old,possible,keys);
 const int slack=p.t-X,top=min(6,old.cost()-1);
 cout<<"{\"name\":\""<<f.id<<"\",\"old\":";prog(old);
 cout<<",\"old_args\":["<<oq<<','<<om<<"],\"old_tries\":"<<progs
     <<",\"hit_i\":"<<possible<<",\"keys_with_hit\":"<<keys<<",\"top\":"<<top<<",\"slots\":[";
 for(int k=0;k<int(slots.size());++k){
    if(k)cout<<',';
    auto s=slots[k];
    const VI dp=waits(classic,{s.i});
    const int j=s.j+(s.j>=s.i);
    const int l=min(s.i,j),r=max(s.i,j);
    const auto d=solve(p,dp,true,l,r,top,k&1);
    if(d.found){
       const auto rd=capture(p,dp,d.ans);
       assert(rd[l]==rd[r]&&rd[s.i]==rd[j]);
       const auto rule0=*find_if(d.ans.rules.begin(),d.ans.rules.end(),[&](auto x){return std::pair{x.c,x.q}==rd[l];});
       assert(rule0.d==f.classic[s.j]&&rule0.d==s.d);
    }
    VI si{s.i};
    if(slack==2&&(k&1))si.push_back(slots[(k+1)%slots.size()].i);
    const VI sp=waits(classic,si);
    const auto sm=solve(p,sp,false,-1,-1,top,k&1);
    const bool alt=k<int(f.alt.size());
    const VI rp=alt?physical(p,f.alt[k]):classic;
    const auto real=solve(p,rp,false,-1,-1,top,alt?(k&1):!(k&1));
    cout<<"{\"item\":["<<s.i<<','<<s.j<<','<<s.d<<','<<s.hits<<','<<s.times<<','<<s.key
        <<','<<s.p<<','<<s.live<<"],\"mapped\":["<<s.i<<','<<j<<"],\"S_pauses\":";
    vi(si);cout<<",\"R_new\":"<<alt<<",\"D\":";arm(dp,d);
    cout<<",\"S\":";arm(sp,sm);cout<<",\"R\":";arm(rp,real);
    cout<<",\"shadow_alias_nodes\":"<<d.nodes<<'}';
 }
 cout<<"]}\n";
}
}
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 int n;cin>>n;assert(0<n&&n<=96);
 for(int i=0;i<n;++i)candidate::do_one(candidate::input());
 std::string extra;assert(!(cin>>extra));
}
