#include <set>
#include <random>
#include <cstdint>
#ifndef A23_TURN_ARM
#define A23_TURN_ARM 0
#endif
#ifndef A23_TURN_MS
#define A23_TURN_MS 250
#endif
#ifndef A23_TURN_LIMIT
#define A23_TURN_LIMIT 80
#endif
#ifndef A23_TURN_CACHE
#define A23_TURN_CACHE 1
#endif
namespace turn23 {
using Clock=std::chrono::steady_clock;
using TP=Clock::time_point;
constexpr int nmax=400,tmax=100;
constexpr int ALL=15,ONE_A=2,ONE_B=4,TWO=8,OLD=16;
struct Ring{
    std::vector<int> lane,side;
    int a=0,b=0;
};
std::vector<Ring> make_rings(const std::vector<std::vector<int>>& g,int h,int w){
    const int n=g.size();
    std::set<std::pair<std::vector<int>,std::vector<int>>> seen;
    std::vector<Ring> out;
    auto has=[&](int a,int b){return std::find(g[a].begin(),g[a].end(),b)!=g[a].end();};
    auto add=[&](const std::vector<int>& circle){
        const int z=circle.size();
        if(z<4||z>16)return;
        for(int off=0;off<z/2;++off){
            if(z>8&&off%2)continue;
            Ring x;x.a=circle[off];x.b=circle[(off+z/2)%z];
            std::vector<int> A,B;
            for(int q=1;q<z;++q)if(q!=z/2){
                int v=circle[(off+q)%z],side=q<z/2?1:2;
                (side==1?A:B).push_back(v);
                x.lane.push_back(v);x.side.push_back(side);
            }
            std::sort(A.begin(),A.end());std::sort(B.begin(),B.end());
            if(B<A)std::swap(A,B);
            if(seen.emplace(A,B).second)out.push_back(std::move(x));
        }
    };
    // Actual simple cycles; no crossing a waterway and no inference from coordinates alone.
    for(int a=0;a<n;++a)for(int b:g[a])if(a<b){
        std::vector<int> d(n,-1),p(n,-1),q{a};d[a]=0;
        for(size_t j=0;j<q.size()&&d[b]<0;++j)if(d[q[j]]<10)for(int v:g[q[j]])if(d[v]<0&&!(q[j]==a&&v==b)){
            d[v]=d[q[j]]+1;p[v]=q[j];q.push_back(v);
        }
        if(d[b]<0)continue;
        std::vector<int> cycle;
        for(int v=b;v>=0;v=p[v])cycle.push_back(v);
        add(cycle);
    }
    // Thin ladders provide lateral access even when their longer side is not
    // in the basis of shortest cycles.
    for(int orient=0;orient<2;++orient){
        int H=orient?w:h,W=orient?h:w;
        auto idx=[&](int y,int x){return orient?x*w+y:y*w+x;};
        for(int y=0;y+1<H;++y)for(int x=0;x+2<W;++x)for(int L=2;L<=6&&x+L<W;++L){
            std::vector<int> c;int rungs=0;
            for(int k=0;k<=L;++k){c.push_back(idx(y,x+k));rungs+=has(idx(y,x+k),idx(y+1,x+k));}
            if(rungs<3)continue;
            for(int k=L;k>=0;--k)c.push_back(idx(y+1,x+k));
            bool ok=true;
            for(size_t j=0;j<c.size();++j)ok&=has(c[j],c[(j+1)%c.size()]);
            if(ok)add(c);
        }
    }
    return out;
}
struct Board{
    int root,t,n;
    const std::vector<Crop>& crops;
    const std::vector<std::vector<int>>& g;
    std::vector<std::vector<int>> busy,demand,jobs;
    std::vector<std::vector<int>> lane;
    std::vector<int> idle,has;
    std::vector<int> seen,q;
    int stamp=0;
    Board(int r,int t_,const std::vector<Crop>& c,const std::vector<std::vector<int>>& G):
        root(r),t(t_),n(G.size()),crops(c),g(G),busy(2*t,std::vector<int>(n,-1)),
        demand(busy),jobs(2*t),lane(n),has(c.size()),seen(n),q(n){}
    void load(const std::vector<Task>& ans){
        for(auto& b:busy)std::fill(b.begin(),b.end(),-1);
        for(auto& b:demand)std::fill(b.begin(),b.end(),-1);
        for(auto& x:jobs)x.clear();
        for(auto& x:lane)x.clear();
        std::fill(has.begin(),has.end(),0);idle.clear();
        for(int i=0;i<int(ans.size());++i){
            auto [j,v,p]=ans[i];int d=crops[j].end;
            lane[v].push_back(i);has[j]=1;
            int a=2*(p-1),b=2*(d-1)+1;
            demand[a][v]=demand[b][v]=j;jobs[a].push_back(v);jobs[b].push_back(v);
            for(int x=a+1;x<b;++x){assert(busy[x][v]<0);busy[x][v]=j;}
        }
        for(int j=0;j<int(crops.size());++j)if(!has[j])idle.push_back(j);
    }
};
struct Stats {
    int64_t regions=0,patches=0,modeBfs=0,modeReuse=0,valid=0,stableFits=0,stableTrials=0,skip=0,hard=0,paths=0,upper[3]={},
        checks=0,admits=0,proposed=0,saved=0,removed=0,certGain=0,activeGain=0,
        wideGain=0,singleGain=0,doubleGain=0,oneFlexGain=0,adaptiveOnly=0,adaptiveAbove=0,source=0,maskCommit=0,multiple=0,switches=0,
        geometry_us=0,proof_us=0,pick_us=0,timeout=0;
};
struct State{
    int l=0,r=0,n=0;
    // Only [2*(l-1),2*r) are used.
    std::array<int,2*tmax> masks{};
    std::array<std::array<unsigned char,16>,2*tmax> reach{},required{};
    std::array<std::array<unsigned char,tmax+1>,16> occupied{};
    std::array<int,16> side{};
    std::vector<int> list;
};
struct Patch{
    std::vector<int> ids;
    std::vector<Task> add;
    int before=0,newer=0;
    int gain()const{return newer-before;}
};
long long micro(TP t){return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t).count();}
bool atlas(Board& b,const Ring& r,int lo,int hi,const std::vector<Task>& cur,State& o,Patch& p,Stats& stat,TP stop){
    auto start=Clock::now();
    const int n=r.lane.size();
    if(n>16||n<2)return false;
    o.l=lo;o.r=hi;o.n=n;o.list=r.lane;
    std::vector<int> member(b.n),gone(b.crops.size());
    for(int j=0;j<n;++j){
        int v=r.lane[j];member[v]=r.side[j];o.side[j]=r.side[j];
        for(int i:b.lane[v]){
            auto x=cur[i];const auto c=b.crops[x.crop];
            if(lo<=x.start&&c.end<=hi){gone[x.crop]=1;p.ids.push_back(i);p.before+=c.end-c.start+1;}
            else for(int d=std::max(lo,x.start);d<=std::min(hi,c.end);++d)o.occupied[j][d]=1;
        }
    }
    o.masks.fill(0);
    // Compress exterior passable components only if they touch root or a
    // ring cell. An unvisited exterior component cannot be reached in any
    // option, regardless of what internal paths are opened.
    constexpr int qcap=96;
    std::array<int,nmax> comp{},inside{};
    inside.fill(-1);
    for(int j=0;j<n;++j)inside[r.lane[j]]=j;
    std::array<std::array<int,4>,16> nearby{};
    std::array<int,16> count{};
    std::array<std::vector<int>,qcap> adj;
    std::array<std::array<char,qcap>,5> visited{};
    std::array<char,5> ready{};
    int ncomp=0;
    for(int ph=2*(lo-1);ph<2*hi;++ph){
        if((ph&3)==0&&Clock::now()>=stop){++stat.timeout;return false;}
        const auto& block=b.busy[ph];
        const auto clear=[&](int u){return block[u]<0||gone[block[u]];};
        const bool reuse=A23_TURN_CACHE && ph>2*(lo-1) && !(ph&1);
        if constexpr(A23_TURN_CACHE==2)if(reuse)assert(b.busy[ph]==b.busy[ph-1]);
        if(!clear(b.root)||inside[b.root]>=0)return false;
        if(!reuse){
            std::fill_n(comp.begin(),b.n,-1);
            ncomp=0;
            auto paint=[&](int u){
                if(inside[u]>=0||comp[u]>=0||!clear(u))return;
                int end=1;b.q[0]=u;comp[u]=ncomp;
                for(int k=0;k<end;++k)for(int x:b.g[b.q[k]])if(inside[x]<0&&comp[x]<0&&clear(x)){
                    comp[x]=ncomp;b.q[end++]=x;
                }
                ++ncomp;
            };
            paint(b.root);
            for(int j=0;j<n;++j)for(int u:b.g[r.lane[j]])paint(u);
            assert(ncomp+n<=qcap);
            for(auto& v:adj)v.clear();
            count.fill(0);
            for(int j=0;j<n;++j){
                for(int u:b.g[r.lane[j]]){
                    int z=inside[u]>=0?ncomp+inside[u]:comp[u];
                    if(z<0)continue;
                    nearby[j][count[j]++]=z;
                    adj[ncomp+j].push_back(z);if(z<ncomp)adj[z].push_back(ncomp+j);
                }
            }
        }
        for(int m=0;m<5;++m){
            const auto route=[&](int j){return m==4?block[r.lane[j]]<0:(m&r.side[j])!=0;};
            if(!reuse){
                ready[m]=0;
                bool available=true;
                std::array<char,16> on{};
                for(int j=0;j<n;++j)if(route(j)){
                    if(!clear(r.lane[j])){available=false;break;}on[j]=1;
                }
                if(!available)continue;
                ++stat.modeBfs;
                auto& walk=visited[m];walk.fill(0);
                int q[qcap]={0},end=1;walk[0]=1;
                for(int i=0;i<end;++i)for(int u:adj[q[i]])if(!walk[u]&&(u<ncomp||on[u-ncomp])){
                    walk[u]=1;q[end++]=u;
                }
                ready[m]=1;
            }else if(ready[m])++stat.modeReuse;
            if(!ready[m])continue;
            auto& walk=visited[m];
            const auto reaches=[&](int u){
                if(!clear(u))return false;
                if(inside[u]<0)return comp[u]>=0&&walk[comp[u]];
                int j=inside[u];if(walk[ncomp+j])return true;
                for(int k=0;k<count[j];++k)if(walk[nearby[j][k]])return true;
                return false;
            };
            bool ok=true;
            for(int v:b.jobs[ph])if(!gone[b.demand[ph][v]]&&!reaches(v)){ok=false;break;}
            if(!ok)continue;
            int bit=1<<m;o.masks[ph]|=bit;
            for(int j=0;j<n;++j){
                if(reaches(r.lane[j]))o.reach[ph][j]|=bit;
                if(route(j))o.required[ph][j]|=bit;
            }
        }
        if(!o.masks[ph]){++stat.hard;return false;}
    }
    stat.proof_us+=micro(start);
    return true;
}
// Maximum score on one lane given fixed other lanes and the current
// phase-option masks. An interval using the latest compatible planting
// day weakly dominates its earlier starts for same-lane conflicts.
std::vector<Task> lane(Board& b,const State& o,int j,int keep,
    const std::array<int,2*tmax>& global,std::vector<char>& used,const std::vector<int>& ids,Stats& stat){
    std::array<int,tmax+1> latest{},minP{},dp{},take{},prev{};
    int lp=o.l-1,lh=o.l-1,occ=o.l-1,last=0;
    for(int d=o.l;d<=o.r;++d){
        int q=2*(d-1),P=global[q]&keep,H=global[q+1]&keep;
        if(!(P&~o.required[q][j]))lp=d;
        if(o.occupied[j][d])occ=d;
        minP[d]=std::max(lp,std::max(lh,occ)+1);
        if(P&o.reach[q][j])last=d;
        latest[d]=last;
        if(!(H&~o.required[q+1][j]))lh=d;
    }
    take.fill(-1);
    std::array<std::vector<std::pair<int,int>>,tmax+1> by;
    for(int k:ids){
        if(used[k])continue;
        const auto c=b.crops[k];
        if(c.start<o.l||c.end>o.r)continue;
        ++stat.checks;
        int d=c.end,p=latest[c.start];
        if(p<minP[d]||!(global[2*(d-1)+1]&keep&o.reach[2*(d-1)+1][j]))continue;
        by[d].emplace_back(k,p);++stat.admits;
    }
    for(int d=o.l;d<=o.r;++d){
        dp[d]=dp[d-1];prev[d]=d-1;
        for(auto [k,p]:by[d]){
            int val=dp[p-1]+d-b.crops[k].start+1;
            if(val>dp[d]||(val==dp[d]&&take[d]>=0&&p-1>prev[d])){
                dp[d]=val;prev[d]=p-1;take[d]=k;
            }
        }
    }
    std::vector<Task> out;
    for(int d=o.r;d>=o.l;d=prev[d])if(take[d]>=0){
        int k=take[d],p=prev[d]+1;
        out.push_back({k,o.list[j],p});
    }
    return out;
}
void reserve(const Board& b,const State& o,int laneid,const Task& x,std::array<int,2*tmax>& cur){
    int p=2*(x.start-1),e=2*(b.crops[x.crop].end-1)+1;
    cur[p]&=o.reach[p][laneid];cur[e]&=o.reach[e][laneid];
    assert(cur[p]&&cur[e]);
    for(int i=p+1;i<e;++i){cur[i]&=~o.required[i][laneid];assert(cur[i]);}
}
int fill(Board& b,const Ring& r,const State& o,Patch& p,const std::vector<Task>& old,Stats& s,int mode,int order){
    const auto start=Clock::now();
    auto masks=o.masks;int n=r.lane.size();
    for(int q=2*(o.l-1);q<2*o.r;++q)if(!(masks[q]&=mode))return 0;
    ++s.paths;
    int id=(mode==TWO?2:(mode==ALL?0:1)),volume=0;
    for(int j=0;j<n;++j)for(int d=o.l;d<=o.r;++d)if(!o.occupied[j][d]){
        int pp=2*(d-1),hh=pp+1;
        if((masks[pp]&~o.required[pp][j])||(masks[hh]&~o.required[hh][j]))++volume;
    }
    s.upper[id]+=volume;
    std::vector<char> used(b.has.begin(),b.has.end());
    std::vector<int> ids=b.idle;
    for(int i:p.ids){int k=old[i].crop;ids.push_back(k);used[k]=0;}
    std::vector<int> pos(n);std::iota(pos.begin(),pos.end(),0);
    std::stable_sort(pos.begin(),pos.end(),[&](int x,int y){
        auto key=[&](int j){
            int cnt=0;
            for(int d=o.l;d<=o.r;++d)cnt+=(!o.occupied[j][d])+(!!(o.reach[2*(d-1)][j]&mode))+(!!(o.reach[2*(d-1)+1][j]&mode));
            return order==0?std::pair(cnt,j):std::pair(-cnt,-j);
        };
        return key(x)<key(y);
    });
    int score=0;std::vector<Task> add;
    for(int j:pos){
        for(auto x:lane(b,o,j,mode,masks,used,ids,s)){
            reserve(b,o,j,x,masks);
            assert(!used[x.crop]);used[x.crop]=1;
            score+=b.crops[x.crop].end-b.crops[x.crop].start+1;
            add.push_back(x);
        }
    }
    if(score>p.newer){p.newer=score;p.add=std::move(add);}
    if(mode==ALL){
        int prev=-1,sw=0;
        for(int q=2*(o.l-1);q<2*o.r;++q){
            int v=(masks[q]&1)?0:(masks[q]&2)?1:(masks[q]&4)?2:3;
            if(v&&prev>=0&&v!=prev)++sw;
            if(v)prev=v;
        }
        s.switches+=sw; bool fA=false,fB=false;
        for(int q=2*(o.l-1);q<2*o.r;++q){fA|=masks[q]==ONE_A;fB|=masks[q]==ONE_B;}
        s.multiple+=fA&&fB;
    }
    s.pick_us+=micro(start);
    return score;
}
int preserve(Board& b,const Ring& r,const State& o,Patch& p,const std::vector<Task>& old,Stats& stats,int mode,bool reversed){
    auto start=Clock::now();
    std::vector<std::vector<Task>> slots(o.n);
    for(int i:p.ids){
        const auto x=old[i];int who=std::find(r.lane.begin(),r.lane.end(),x.cell)-r.lane.begin();
        assert(who<o.n);slots[who].push_back(x);
    }
    std::vector<int> ids=b.idle;
    std::vector<char> baseline(b.has.begin(),b.has.end());
    for(int i:p.ids){int k=old[i].crop;ids.push_back(k);baseline[k]=0;}
    const auto setup=[&](int no,std::array<int,2*tmax>& mask,std::vector<char>& used){
        mask=o.masks;used=baseline;
        for(int q=2*(o.l-1);q<2*o.r;++q)mask[q]&=mode;
        for(int j=0;j<o.n;++j)if(j!=no)for(auto x:slots[j]){
            int a=2*(x.start-1),z=2*(b.crops[x.crop].end-1)+1;
            mask[a]&=o.reach[a][j];mask[z]&=o.reach[z][j];used[x.crop]=1;
            for(int k=a+1;k<z;++k)mask[k]&=~o.required[k][j];
        }
        return std::none_of(mask.begin()+2*(o.l-1),mask.begin()+2*o.r,[](int v){return !v;});
    };
    const auto earned=[&](const std::vector<Task>& s){
        int sum=0;for(auto x:s){auto c=b.crops[x.crop];sum+=c.end-c.start+1;}
        return sum;
    };
    std::array<int,2*tmax> mask;
    std::vector<char> used;
    if(!setup(-1,mask,used)){
        assert(false&&"retaining the original tape must prove its own original placements");
        return 0;
    }
    ++stats.stableFits;
    for(int step=0;step<o.n;++step){
        int j=reversed?o.n-1-step:step;
        if(!setup(j,mask,used))continue;
        ++stats.stableTrials;
        auto next=lane(b,o,j,mode,mask,used,ids,stats);
        if(earned(next)>earned(slots[j]))slots[j]=std::move(next);
    }
    int score=0;std::vector<Task> add;
    for(auto& z:slots){score+=earned(z);add.insert(add.end(),z.begin(),z.end());}
    if(score>p.newer){p.newer=score;p.add=std::move(add);}
    stats.pick_us+=micro(start);
    return score;
}
std::vector<Task> apply(const std::vector<Task>& before,const Patch& p){
    std::vector<char> kill(before.size());
    for(int q:p.ids)kill[q]=1;
    std::vector<Task> out;out.reserve(before.size()+p.add.size());
    for(int i=0;i<int(before.size());++i)if(!kill[i])out.push_back(before[i]);
    out.insert(out.end(),p.add.begin(),p.add.end());
    return out;
}
}
namespace turn23 {
struct Window{int ring,l,r,rank;};
std::vector<Window> tape(Board& b,const std::vector<Ring>& rings,const std::vector<Task>& cur,int count){
    std::vector<Window> out;if(rings.empty())return out;
    std::vector<int> eligible;
    for(int k=0;k<int(rings.size());++k)
        if(std::find(rings[k].lane.begin(),rings[k].lane.end(),b.root)==rings[k].lane.end())
            eligible.push_back(k);
    if(eligible.empty())return out;
    std::mt19937 rng(0x230065U+unsigned(b.root)*539U+unsigned(b.crops.size()));
    std::set<std::tuple<int,int,int>> seen;
    const int pool=std::max(180,count*4);
    for(int k=0;k<pool;++k){
        int z=eligible[rng()%eligible.size()];
        const auto& x=rings[z];
        const std::array<int,6> spans{10,16,23,31,46,100};
        int len=std::min(b.t,spans[k%spans.size()]);
        int lo=(rng()%(b.t-len+1))+1,hi=lo+len-1;
        if(!seen.emplace(z,lo,hi).second)continue;
        int old=0,available=int(x.lane.size())*len;
        for(int v:x.lane)for(int j:b.lane[v]){
            const auto a=cur[j];const auto c=b.crops[a.crop];
            if(a.start>=lo&&c.end<=hi)old+=c.end-c.start+1;
            else available-=std::max(0,std::min(hi,c.end)-std::max(lo,a.start)+1);
        }
        // Priority proxy only. An occupied area estimate is not a score and
        // cannot make a globally illegal proposal acceptable.
        int rank=(available-old)*8+std::min(140,available)*3/(1+len/14);
        rank+=int(rng()%121);
        out.push_back({z,lo,hi,rank});
    }
    std::sort(out.begin(),out.end(),[](const Window& a,const Window& b){return a.rank>b.rank;});
    if(int(out.size())>count)out.resize(count);
    return out;
}
Stats run(int root,int t,int h,int w,const std::vector<Crop>& crops,
    const std::vector<std::vector<int>>& adj,std::vector<Task>& cur,TP until,int mode,int limit){
    Stats s;
    if(!mode||Clock::now()>=until)return s;
    Board b(root,t,crops,adj);b.load(cur);
    auto start=Clock::now();
    const auto rings=make_rings(adj,h,w);
    s.regions=rings.size();auto cases=tape(b,rings,cur,limit);s.geometry_us=micro(start);
    for(auto window:cases){
        if(Clock::now()>=until){++s.timeout;break;}
        ++s.patches;
        const auto& ring=rings[window.ring];State st;Patch seed;
        if(!atlas(b,ring,window.l,window.r,cur,st,seed,s,until))continue;
        ++s.valid;s.removed+=seed.before;
        Patch choice=seed;int wide=-1,flex=-1;
        if(mode==1||mode==4||mode==5){
            Patch q=seed;
            fill(b,ring,st,q,cur,s,ALL,0);fill(b,ring,st,q,cur,s,ALL,1);
            wide=q.gain();s.wideGain+=std::max(0,wide);
            if(mode==1||mode==4)choice=std::move(q);
        }
        if(mode==2||mode==5){
            Patch q=seed;
            fill(b,ring,st,q,cur,s,ONE_A,0);fill(b,ring,st,q,cur,s,ONE_B,0);
            s.singleGain+=std::max(0,q.gain());
            if(mode==2)choice=std::move(q);
        }
        if(mode==6||mode==5){
            Patch q=seed;
            fill(b,ring,st,q,cur,s,ONE_A|1,0);fill(b,ring,st,q,cur,s,ONE_B|1,0);
            flex=q.gain();s.oneFlexGain+=std::max(0,flex);
            if(mode==6)choice=std::move(q);
        }
        if(mode==5&&wide>std::max(0,flex)){++s.adaptiveOnly;s.adaptiveAbove+=wide-std::max(0,flex);}
        if(mode>=7){
            Patch q=seed;
            const int allow=(mode==9?OLD:ALL|OLD);
            if(mode==7){
                fill(b,ring,st,q,cur,s,allow,0);fill(b,ring,st,q,cur,s,allow,1);
            }else preserve(b,ring,st,q,cur,s,allow,false);
            s.wideGain+=std::max(0,q.gain());
            choice=std::move(q);
        }
        if(mode==3||mode==5){
            Patch q=seed;
            fill(b,ring,st,q,cur,s,TWO,0);
            s.doubleGain+=std::max(0,q.gain());
            if(mode==3)choice=std::move(q);
        }
        if(choice.gain()<=0){++s.skip;continue;}
        ++s.proposed;
        auto next=apply(cur,choice);
        if(!gate_lns::exact_valid(root,t,crops,adj,next)){
            assert(false&&"phase certificate should imply real graph feasibility");
            continue;
        }
        ++s.saved;s.certGain+=choice.gain();
        if(mode!=4&&mode!=5&&mode!=10){
            s.activeGain+=choice.gain();
            cur=std::move(next);b.load(cur);
        }
    }
    return s;
}
void report(const Stats& s){
    std::cerr<<"turn_rings="<<s.regions<<" turn_patch="<<s.patches<<" turn_valid="<<s.valid
        <<" turn_bfs="<<s.modeBfs<<" turn_reuse="<<s.modeReuse<<" turn_hard="<<s.hard<<" turn_stable_fit="<<s.stableFits<<" turn_stable_trial="<<s.stableTrials<<" turn_checks="<<s.checks<<" turn_admits="<<s.admits
        <<" turn_switch="<<s.switches<<" turn_forcedBoth="<<s.multiple
        <<" turn_proposed="<<s.proposed<<" turn_cert="<<s.saved<<" turn_gain="<<s.activeGain
        <<" turn_cert_gain="<<s.certGain<<" turn_removed="<<s.removed<<" turn_adaptive_offers="<<s.wideGain
        <<" turn_one_offers="<<s.singleGain<<" turn_two_offers="<<s.doubleGain
        <<" turn_one_flex="<<s.oneFlexGain<<" turn_above_flex_n="<<s.adaptiveOnly<<" turn_above_flex_area="<<s.adaptiveAbove
        <<" turn_adaptive_upper="<<s.upper[0]<<" turn_one_upper="<<s.upper[1]<<" turn_two_upper="<<s.upper[2]
        <<" turn_geom_us="<<s.geometry_us<<" turn_proof_us="<<s.proof_us<<" turn_pick_us="<<s.pick_us
        <<" turn_timeout="<<s.timeout<<' ';
}
}
