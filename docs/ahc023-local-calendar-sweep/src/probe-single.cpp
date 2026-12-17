#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

// Each day d queries an external exact legal phase contract twice: phase d−1
// with previously living crops, then phase d with next-day living crops.
// phase masks contain bits reachable at individual sites, or -1 if a fixed
// external operation is unreachable with that chosen mask. Ties are canonical.
namespace local_calendar {
constexpr int width=6,cut=(1<<width)-1,sites_max=3;
struct Lot {
    int latest,harvest,value,capacity;
};
struct Problem {
    int l=1,r=1,n=1;
    // ids[p]=0 means empty. Lot 0 is a dummy, not a valid action.
    std::vector<Lot> kind{{0,0,0,0}};
    std::vector<std::array<std::vector<int>,sites_max>> allow;
    std::vector<std::array<int,1<<sites_max>> phase;
};
struct Install {int p,site,kind;};
struct Work {
    long long transitions=0,retained=0;
    int peak=1;
};
struct Answer{
    int value=0;
    bool finished=true;
    std::vector<Install> path;
    Work work;
};
inline Answer optimize(const Problem& x,long long max_work){
    assert(1<=x.n&&x.n<=sites_max&&1<=x.l&&x.l<=x.r&&x.kind.size()<=cut+1&&max_work>0);
    const int days=x.r-x.l+1;
    assert(int(x.phase.size())==days+1&&int(x.allow.size())==days);
    struct Rec {int value,prev,adds;};
    std::vector<std::unordered_map<int,Rec>> tape(days+1);
    tape[0].emplace(0,Rec{0,0,0});
    Work count;
    for(int t=0;t<days;++t){
        int day=x.l+t;
        auto& src=tape[t];auto& next=tape[t+1];
        next.reserve(std::min<std::size_t>(32768,src.size()*4+8));
        for(const auto& [key,record]:src){
            int active=0;
            std::array<int,cut+1> stock{};
            std::array<int,sites_max> carry{};
            for(int i=0;i<x.n;++i)
                if(int c=key>>(width*i)&cut){
                    carry[i]=c;active|=1<<i;++stock[c];
                    assert(x.kind[c].harvest>=day);
                }
            int reach=x.phase[t][active];
            if(reach<0)continue;
            auto rec=[&](auto&& self,int i,int after,int pen,int harvest,int adds,int gain)->bool {
                if(i==x.n){
                    if(++count.transitions>max_work)return false;
                    int rr=x.phase[t+1][pen];
                    if(rr<0||(harvest&rr)!=harvest)return true;
                    const int q=record.value+gain;
                    auto z=next.try_emplace(after,Rec{q,key,adds}).first;
                    if(q>z->second.value||(q==z->second.value&&std::pair{key,adds}<
                                              std::pair{z->second.prev,z->second.adds}))
                        z->second={q,key,adds};
                    return true;
                }
                const int bit=1<<i,shift=width*i;
                if(const int c=carry[i]){
                    if(x.kind[c].harvest==day)return self(self,i+1,after,pen,harvest|bit,adds,gain);
                    return self(self,i+1,after|(c<<shift),pen|bit,harvest,adds,gain);
                }
                if(!self(self,i+1,after,pen,harvest,adds,gain))return false;
                if(!(reach&bit))return true;
                for(int c:x.allow[t][i]){
                    const auto k=x.kind[c];
                    assert(0<c&&c<int(x.kind.size())&&day<=k.latest&&k.harvest<=x.r&&k.harvest>=day);
                    if(stock[c]>=k.capacity)continue;
                    ++stock[c];
                    const bool due=k.harvest==day;
                    if(!self(self,i+1,after|(due?0:(c<<shift)),pen|(due?0:bit),harvest|(due?bit:0),
                             adds|(c<<shift),gain+k.value))return false;
                    --stock[c];
                }
                return true;
            };
            if(!rec(rec,0,0,0,0,0,0))return {0,false,{},count};
        }
        count.retained+=next.size();
        count.peak=std::max(count.peak,int(next.size()));
    }
    auto z=tape.back().find(0);
    if(z==tape.back().end())return {-1,true,{},count};
    Answer out{z->second.value,true,{},count};
    int state=0;
    for(int t=days;t>0;--t){
        const auto back=tape[t].at(state);
        for(int i=0;i<x.n;++i)if(int c=back.adds>>(width*i)&cut)out.path.push_back({x.l+t-1,i,c});
        state=back.prev;
    }
    assert(state==0);
    std::reverse(out.path.begin(),out.path.end());
    return out;
}
}

using namespace std;
namespace cs=local_calendar;
constexpr int window_span=9,workJobs=12;
constexpr long long workLimit=200000;
struct Crop{int s,d;int value()const{return d-s+1;}};
struct Install{int k,v,p;};
struct Board {
    int T,H,W,root,n;vector<vector<int>> g;vector<Crop> c;
    Board(istream& f) {
        int r;f>>T>>H>>W>>r;n=H*W;root=r*W;
        g.resize(n);
        auto add=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int i=0;i+1<H;++i){string x;f>>x;assert(x.size()==size_t(W));
            for(int j=0;j<W;++j)if(x[j]=='0')add(i*W+j,(i+1)*W+j);
        }
        for(int i=0;i<H;++i){string x;f>>x;assert(x.size()==size_t(W-1));
            for(int j=0;j+1<W;++j)if(x[j]=='0')add(i*W+j,i*W+j+1);
        }
        int K;f>>K;c.resize(K);
        for(auto& x:c){f>>x.s>>x.d;assert(1<=x.s&&x.s<x.d&&x.d<=T);}
        assert(f);
    }
};
struct Schedule{
    const Board &b;vector<Install> a;vector<vector<Install>> by;
    vector<vector<unsigned char>> blocked;vector<char> used;
    Schedule(const Board& b0,istream& f):b(b0),by(b.n),
       blocked(b.T+1,vector<unsigned char>(b.n)),used(b.c.size()) {
        int z;f>>z;
        for(int j=0;j<z;++j){int k,r,c,p;f>>k>>r>>c>>p;--k;int v=r*b.W+c;
            assert(0<=k&&k<int(b.c.size())&&!used[k]&&0<=r&&r<b.H&&0<=c&&c<b.W&&1<=p&&p<=b.c[k].s);
            used[k]=true;a.push_back({k,v,p});by[v].push_back(a.back());
            for(int d=p;d<b.c[k].d;++d)blocked[d][v]=1;
        }
        for(auto& seq:by){
            sort(seq.begin(),seq.end(),[](auto x,auto y){return x.p<y.p;});
            for(size_t i=1;i<seq.size();++i)assert(b.c[seq[i-1].k].d<seq[i].p);
        }
        assert(f);
    }
};
struct Job{array<int,3> site;int l,r,headroom,turns,inside;};
struct Lot { int s,d; vector<int> ids; };
struct Common{
    Job j; vector<Lot> stock;
    array<vector<Install>,3> released;
    vector<Install> fixed;
    vector<array<int,8>> reach;
    vector<int> before,needs;
    array<vector<unsigned char>,3> taken;
};
bool inJob(const Board& b,const Job&j,const Install&u){
    return j.l<=u.p&&b.c[u.k].d<=j.r;
}
int siteof(const Job&j,int v){
    for(int i=0;i<3;++i)if(j.site[i]==v)return i;
    return -1;
}
pair<vector<Job>,int> propose(const Schedule&s){
    const auto&b=s.b;set<array<int,3>> triples;
    for(int v=0;v<b.n;++v)if(v!=b.root)for(int u:b.g[v])for(int w:b.g[v])
        if(u<w&&u!=b.root&&w!=b.root){
            array<int,3> a{u,v,w};sort(a.begin(),a.end());
            set<int> outside;
            for(int x:a)for(int y:b.g[x])if(!binary_search(a.begin(),a.end(),y))outside.insert(y);
            if(outside.size()>=2)triples.insert(a);
        }
    vector<Job> all;
    for(auto a:triples)for(int l=1;l+window_span-1<=b.T;l+=4){
        int r=l+window_span-1,h=3*window_span,g=0,mutable_cnt=0;
        bool allowed=true;
        for(int v:a){
            int slots=window_span;
            for(auto t:s.by[v]){
                int D=b.c[t.k].d;
                if(l<=t.p&&D<=r){g+=b.c[t.k].value();++mutable_cnt;}
                else slots-=max(0,min(r,D)-max(l,t.p)+1);
            }
            if(slots<2){allowed=false;break;}
            h-=window_span-slots;
        }
        if(!allowed||mutable_cnt==0||h<=g)continue;
        auto mask=[&](int d){return s.blocked[d][a[0]]|(s.blocked[d][a[1]]<<1)|(s.blocked[d][a[2]]<<2);};
        int turns=0;
        for(int d=l;d<=r;++d)turns+=popcount(unsigned(mask(d)^mask(d-1)));
        all.push_back({a,l,r,h-g,turns,mutable_cnt});
    }
    array<vector<Job>,2> tape{all,all};
    for(int kind=0;kind<2;++kind){
        auto& order=tape[kind];
        sort(order.begin(),order.end(),[&](auto a,auto b){
            auto ka=kind?pair{a.turns,a.headroom}:pair{a.headroom,a.turns};
            auto kb=kind?pair{b.turns,b.headroom}:pair{b.headroom,b.turns};
            if(ka!=kb)return ka>kb;
            return tie(a.l,a.site)<tie(b.l,b.site);
        });
    }
    vector<Job> out;
    auto extend=[&](int kind,int n){
        for(auto j:tape[kind]){
            if(any_of(out.begin(),out.end(),[&](const Job& o){
                if(min(j.r,o.r)-max(j.l,o.l)+1<4)return false;
                for(int v:j.site)if(siteof(o,v)>=0)return true;
                return false;
            }))continue;
            out.push_back(j);if(--n==0)break;
        }
    };
    extend(0,workJobs/2);extend(1,workJobs/2);
    int first=out.size();
    extend(0,workJobs);extend(1,workJobs);
    return {std::move(out),first};
}
vector<char> arrival(const Board& b,const vector<unsigned char>& closed){
    vector<char> reach(b.n);
    if(closed[b.root])return reach;
    vector<int> q(b.n);int h=0,t=0;
    q[t++]=b.root;reach[b.root]=1;
    while(h<t)for(int u:b.g[q[h++]])if(!closed[u]&&!reach[u]){reach[u]=1;q[t++]=u;}
    return reach;
}
Common assemble(const Schedule&s,const Job&j){
    const auto&b=s.b;
    Common q;q.j=j;
    int days=j.r-j.l+1;
    q.reach.resize(days+1);q.before.assign(days+1,0);q.needs.assign(days+1,0);
    vector<vector<unsigned char>> fixedBlocked(days+1,vector<unsigned char>(b.n));
    vector<vector<int>> fixedNeeded(days+1);
    vector<char> locked= s.used;
    set<pair<int,int>> preferred;
    for(int i=0;i<3;++i)q.taken[i].assign(days,0);
    for(auto u:s.a){
        const int i=siteof(j,u.v);
        const int P=u.p,D=b.c[u.k].d;
        if(i>=0&&inJob(b,j,u)){
            q.released[i].push_back(u);locked[u.k]=false;
            preferred.emplace(D,b.c[u.k].s);
            for(int a=P;a<D;++a)q.before[a-j.l+1]|=1<<i;
            q.needs[P-j.l]|=1<<i;
            q.needs[D-j.l+1]|=1<<i;
            continue;
        }
        q.fixed.push_back(u);
        for(int a=max(j.l-1,P);a<=min(j.r,D-1);++a)fixedBlocked[a-j.l+1][u.v]=1;
        if(i>=0)for(int a=max(P,j.l);a<=min(j.r,D);++a)q.taken[i][a-j.l]=1;
        for(int a:{P-1,D})if(j.l-1<=a&&a<=j.r)fixedNeeded[a-j.l+1].push_back(u.v);
    }
    map<pair<int,int>,vector<int>> available;
    for(int k=0;k<int(b.c.size());++k)if(!locked[k]&&b.c[k].s>=j.l&&b.c[k].d<=j.r)
        available[{b.c[k].d,b.c[k].s}].push_back(k);
    for(int d=j.l;d<=j.r;++d){
        auto a=available.lower_bound({d,0}),z=available.upper_bound({d,b.T});if(a==z)continue;
        auto last=prev(z),most=a;
        for(auto k=a;k!=z;++k)if(k->second.size()>most->second.size())most=k;
        preferred.emplace(a->first);preferred.emplace(last->first);preferred.emplace(most->first);
    }
    q.stock.push_back({0,0,{}});
    for(auto key:preferred){
        assert(available.contains(key));
        auto [d,s]=key;q.stock.push_back({s,d,std::move(available.at(key))});
    }
    assert(q.stock.size()<64);
    for(int p=0;p<=days;++p)for(int m=0;m<8;++m){
        auto closed=fixedBlocked[p];
        for(int i=0;i<3;++i)if(m>>i&1)closed[j.site[i]]=1;
        auto rr=arrival(b,closed);int v=0;
        if(any_of(fixedNeeded[p].begin(),fixedNeeded[p].end(),[&](int cell){return !rr[cell];}))v=-1;
        else for(int i=0;i<3;++i)if(rr[j.site[i]])v|=1<<i;
        q.reach[p][m]=v;
    }
    return q;
}
struct Patch {
    int gain=0;
    cs::Answer report;
    vector<Install> out;
};
Patch solve(const Board&b,const Common&q,int free,long long cap=workLimit){
    const auto& j=q.j;
    int hold=7^free,days=j.r-j.l+1,base=0;vector<char> held(b.c.size());
    for(int i=0;i<3;++i)for(auto s:q.released[i]){
        if(hold>>i&1)held[s.k]=true;
        else base+=b.c[s.k].value();
    }
    cs::Problem z;z.l=j.l;z.r=j.r;z.n=3;
    z.phase.resize(days+1);z.allow.resize(days);
    for(int c=1;c<int(q.stock.size());++c){
        const auto &k=q.stock[c];
        const int count=count_if(k.ids.begin(),k.ids.end(),[&](int id){return !held[id];});
        z.kind.push_back({k.s,k.d,k.d-k.s+1,count});
    }
    for(int d=0;d<=days;++d)for(int mask=0;mask<8;++mask){
        int v=q.reach[d][mask|(hold&q.before[d])],required=hold&q.needs[d];
        z.phase[d][mask]=v>=0&&(required&v)==required?v:-1;
    }
    for(int d=0;d<days;++d)for(int i=0;i<3;++i)if(free>>i&1)
        for(int c=1;c<int(z.kind.size());++c){
            const auto k=z.kind[c];if(!k.capacity ||d+j.l>k.latest)continue;
            bool ok=true;
            for(int a=d;a<=k.harvest-j.l;++a)if(q.taken[i][a]){ok=false;break;}
            if(ok)z.allow[d][i].push_back(c);
        }
    Patch p;
    p.report=cs::optimize(z,cap);
    if(!p.report.finished)return p;
    assert(p.report.value>=base);
    if(p.report.value<=base)return p;
    p.gain=p.report.value-base;
    vector<int> curr(z.kind.size());vector<unsigned char> opened(b.c.size());
    for(const auto& i:q.fixed){p.out.push_back(i);opened[i.k]=1;}
    for(int i=0;i<3;++i)if(hold>>i&1)for(auto s:q.released[i]){p.out.push_back(s);opened[s.k]=1;}
    for(auto s:p.report.path){
        auto& rank=curr[s.kind];const auto& ids=q.stock[s.kind].ids;
        while(rank<int(ids.size())&&opened[ids[rank]])++rank;
        assert(rank<int(ids.size()));
        const int id=ids[rank++];p.out.push_back({id,j.site[s.site],s.p});opened[id]=1;
    }
    return p;
}
int merit(const Board&b,const vector<Install>&p){
    int z=0;for(auto u:p)z+=b.c[u.k].value();return z;
}
void store(const Board&b,const vector<Install>&v,string file){
    ofstream g(file);g<<v.size()<<'\n';
    for(auto s:v)g<<s.k+1<<' '<<s.v/b.W<<' '<<s.v%b.W<<' '<<s.p<<'\n';
}
// For directly formed/repositioned crops, does *no* common path exist at
// the two real operating phases? This is a diagnostic on the selected plan.
int alternate(const Board&b,const vector<Install>&v,const Job&j,bool&checked){
    vector<vector<unsigned char>> blocked(b.T+1,vector<unsigned char>(b.n));
    for(auto s:v)for(int p=s.p;p<b.c[s.k].d;++p)blocked[p][s.v]=1;
    int switches=0;
    for(auto s:v)if(siteof(j,s.v)>=0&&inJob(b,j,s)){
        const int d=b.c[s.k].d;
        auto &a=blocked[s.p-1],&z=blocked[d];
        assert(arrival(b,a)[s.v]&&arrival(b,z)[s.v]);checked=true;
        auto common=a;for(int k=0;k<b.n;++k)common[k]|=z[k];
        switches+=!arrival(b,common)[s.v];
    }
    return switches;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 2;
    ifstream f(argv[1]),g(argv[2]);Board b(f);Schedule s(b,g);
    const int old=merit(b,s.a);auto begin=clock();
    auto [jobs,core]=propose(s);
    struct Summary{int kept=0,peak=0,solved=0,capped=0,gain=0,p=0,pos=0,alt=0,early=0;
        long long iter=0,states=0,us=0;vector<Install> out;};
    array<Summary,4> r;long long share=0,share_extra=0;int extra=0;
    auto use=[&](const Common&q,int index,int which,Summary& stats,long long cap){
        auto start=clock();auto z=solve(b,q,which,cap);stats.us+=clock()-start;
        stats.iter+=z.report.work.transitions;
        stats.states+=z.report.work.retained;
        stats.peak=max(stats.peak,z.report.work.peak);
        if(!z.report.finished){++stats.capped;return;}
        ++stats.solved;stats.pos+=z.gain>0;
        if(z.gain>stats.gain){
            const auto&j=q.j;
            assert(merit(b,z.out)==old+z.gain);
            stats.gain=z.gain;stats.p=index+1;stats.out=std::move(z.out);
            stats.kept=0;stats.early=0;
            for(auto u:stats.out)if(siteof(j,u.v)>=0&&inJob(b,j,u)){
                ++stats.kept;stats.early+=u.p<b.c[u.k].s;
            }
            bool valid=false;stats.alt=alternate(b,stats.out,j,valid);assert(valid);
        }
    };
    for(int k=0;k<core;++k){
        auto t=clock();auto q=assemble(s,jobs[k]);share+=clock()-t;
        for(int which=1;which<=7;++which)
            use(q,k,which,r[popcount(unsigned(which))-1],workLimit);
    }
    // Additional strong pair control, with its exact same initial pair
    // results and the triad's remaining transition budget (if any).
    r[3]=r[1];
    for(int k=core;k<int(jobs.size())&&r[3].iter+1<r[2].iter;++k){
        auto t=clock();auto q=assemble(s,jobs[k]);share_extra+=clock()-t;++extra;
        for(int which:{3,5,6}){
            long long left=r[2].iter-r[3].iter-1;
            if(left<=0)break;
            use(q,k,which,r[3],min(workLimit,left));
        }
    }
    long long elapsed=(clock()-begin)*1000000LL/CLOCKS_PER_SEC;
    cout<<"INFO "<<core<<' '<<extra<<' '<<old<<' '<<(share*1000000LL/CLOCKS_PER_SEC)
        <<' '<<(share_extra*1000000LL/CLOCKS_PER_SEC)<<' '<<elapsed<<'\n';
    for(int d=0;d<4;++d){
        auto& a=r[d];
        cout<<"ARM "<<d+1<<' '<<a.gain<<' '<<a.solved<<' '<<a.capped<<' '<<a.iter<<' '<<a.states<<' '<<a.peak
            <<' '<<a.pos<<' '<<a.p<<' '<<a.kept<<' '<<a.alt<<' '<<a.early<<' '<<(a.us*1000000LL/CLOCKS_PER_SEC)<<'\n';
        store(b,a.gain?a.out:s.a,string(argv[3])+"."+to_string(d+1));
    }
    return 0;
}
