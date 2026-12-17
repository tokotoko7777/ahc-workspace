namespace reverse3_63 {
using F=Problem::FState;
using Eng=Problem::CompactSearch;
constexpr int BIG=25000;
struct Limit { int64_t work=0,cap=0; Clock::time_point until=Clock::time_point::max(); bool alive=true; 
    bool step(){
        if(++work>cap||((work&63)==0&&Clock::now()>=until))alive=false;
        return alive;
    }
};
struct Counts {
    int windows=0,chosen=0,targets=0,emptyCuts=0,restored=0,oldFoodExact=0,terminal=0,
        anchors=0,rejoined=0,sameNeck=0,sameBody=0,suffixValid=0,suffixFailed=0,improvements=0,cutGain=0;
    int drop=0,cutTurns=0,receiveTurns=0,returnTurns=0;
    int64_t suffixSteps=0, returnWork=0, returnLeaf=0;
    int neckDiff=0, foodDiff=0, cutDiff=0, neutralResult=0, trueDiff=0;
    int failNeck=0, failFood=0, failCut=0, failOther=0;
    int forecastNeck=0, forecastFood=0, forecastCut=0, forecastOther=0;
    int onlyTransient=0,positiveSurvival=0,liveAfter=0,lostLength=0,keptErrors=0,nextDirectionReject=0,forecastReject=0;
};
static int dir(int x,int y,const Problem& p){
    for(int k=0;k<4;++k)if(p.adj[x][k]==y)return k;
    return -1;
}
static bool board(const F& a,const F& b,const Problem& p){
    return std::equal(a.food.begin(),a.food.begin()+p.n*p.n,b.food.begin());
}
static bool body(const F& a,const F& b){
    if(a.k!=b.k)return false;
    for(int j=0;j<a.k;++j)if(a.at(j)!=b.at(j))return false;
    return true;
}
enum Goal {FREE, EAT, CUT};
// The original body shifts by t for an unchanged-length walk. The most
// recent path visit moves to depth t-visit_time. No geometry copies are
// needed inside DFS; tests compare this predicate to both real simulators.
struct Paths {
    const Problem& p;
    const F& f;
    Limit& limit;
    Goal want;
    int goal,keep,rot,forbid=-1;
    std::function<bool(const std::string&)> terminal;
    std::array<int,256> dist,orig,last;
    std::string out;
    Paths(const Problem& x,const F& y,Limit& lim,Goal aim,int g,int k,int r):
        p(x),f(y),limit(lim),want(aim),goal(g),keep(k),rot(r) {
        dist.fill(BIG);orig.fill(BIG);last.fill(-BIG);
        for(int i=0;i<f.k;++i)orig[f.at(i)]=std::min(orig[f.at(i)],i);
        std::array<int,256> queue;
        int sz=0;queue[sz++]=goal;dist[goal]=0;
        for(int t=0;t<sz;++t){
            const int x=queue[t];
            for(int y:p.adj[x])if(y>=0&&!f.food[y]&&dist[y]==BIG){
                dist[y]=dist[x]+1;queue[sz++]=y;
            }
        }
    }
    int depth(int x,int t) const { return std::min(t+orig[x],t-last[x]); }
    bool inside(int g,int from,int prev,int t,int T) const {
        if(g<0||g==prev||(g==goal)!=(t+1==T))return false;
        if(dist[g]>T-t-1||((dist[g]^(T-t-1))&1))return false;
        const bool final=(t+1==T);
        const bool fed=f.food[g]>0;
        if(fed!=(final&&want==EAT))return false;
        if(final&&want==FREE&&from==forbid)return false;
        const int dep=depth(g,t);
        if(final&&want==CUT)return dep+2==keep&&dep>=2&&dep+2<f.k;
        if(fed)return dep>=f.k;
        return dep+2>=f.k;
    }
    bool dfs(int head,int prev,int t,int T){
        if(!limit.step())return false;
        if(t==T)return head==goal&&(!terminal||terminal(out));
        std::array<std::pair<int,int>,4> sel;
        for(int i=0;i<4;++i){const int d=(i+rot)&3,x=p.adj[head][d];sel[i]={x<0?BIG:dist[x],d};}
        // Keep degree four deterministic; favourable ties still vary by rot.
        std::stable_sort(sel.begin(),sel.end(),[](const auto& a,const auto& b){return a.first<b.first;});
        for(auto [_,d]:sel){
            const int x=p.adj[head][d];
            if(!inside(x,head,prev,t,T))continue;
            const int before=last[x];last[x]=t+1;out.push_back(char(d));
            if(dfs(x,head,t+1,T)){last[x]=before;return true;}
            out.pop_back();last[x]=before;
            if(!limit.alive)return false;
        }
        return false;
    }
    std::optional<std::string> path(int lo,int hi) {
        if(lo<0||hi<lo||!limit.alive)return {};
        const int h=f.head();
        if(dist[h]==BIG)return {};
        for(int d=std::max(lo,dist[h]);d<=hi;d++)if(((d^dist[h])&1)==0){
            if(d==0){if(want==FREE&&h==goal&&f.at(1)!=forbid&&(!terminal||terminal(std::string{})))return std::string{};continue;}
            out.clear();
            if(dfs(h,f.at(1),0,d))return out;
            if(!limit.alive)break;
        }
        return {};
    }
};
static bool play_neutral(Eng& e,F& f,const std::string& op,int lastKind=FREE,int range=-1) {
    const int before=f.k;
    for(int j=0;j<int(op.size());++j){
        const int d=op[j];
        const int oldk=f.k;
        if(!e.apply(f,d))return false;
        if(j+1!=int(op.size())||lastKind==FREE){
            if(f.k!=oldk)return false;
        }else if(lastKind==EAT){if(f.k!=oldk+1)return false;}
        else if(f.k!=range)return false;
    }
    return lastKind==FREE?f.k==before:lastKind==EAT?f.k==before+1:f.k==range;
}
struct Drop{ F f;std::vector<int> route,col; };
static std::optional<Drop> cut(const Problem& p,Eng& e,const F& a,const std::string& path,int keep){
    if(path.empty()||keep>=a.k||keep<5)return {};
    F b=a;
    const int n=path.size();
    for(int i=0;i<n-1;++i){if(!e.apply(b,path[i])||b.k!=a.k)return {};}
    Drop out;out.f=b;
    std::array<bool,256> distinct{};
    for(int i=keep;i<b.k;++i){
        const int x=b.at(i-1),v=b.col[i];
        if(a.food[x]||distinct[x])return {};
        distinct[x]=true;out.route.push_back(x);out.col.push_back(v);
    }
    if(!e.apply(out.f,path.back())||out.f.k!=keep)return {};
    for(int i=0;i<keep;++i)if(out.f.col[i]!=a.col[i])return {};
    std::array<uint8_t,256> newFood=a.food;
    for(int i=0;i<int(out.route.size());++i)newFood[out.route[i]]=out.col[i];
    if(newFood!=out.f.food)return {};
    return out;
}
struct Rebuilt { F f;std::string moves;int mode=0; };
static std::optional<Rebuilt> retrieve(const Problem& p,Eng& e,Limit& lim,const F& orig,
                                    const Drop& in,bool reversed,int maxWalk,int rotation) {
    F b=in.f;const int n=in.route.size();
    const int i0=reversed?n-1:0;
    Paths nav(p,b,lim,EAT,in.route[i0],0,rotation);
    auto path=nav.path(1,maxWalk);
    if(!path||!play_neutral(e,b,*path,EAT)||b.col[b.k-1]!=in.col[i0])return {};
    std::string moves=*path;
    for(int j=1;j<n;++j){
        const int i=reversed?n-1-j:j,prev=b.k;
        const int d=dir(b.head(),in.route[i],p);
        if(d<0||!e.apply(b,d)||b.k!=prev+1||b.col[b.k-1]!=in.col[i])return {};
        moves.push_back(char(d));
    }
    if(b.k!=orig.k||!board(b,orig,p))return {};
    for(int j=0;j<orig.k-n;++j)if(b.col[j]!=orig.col[j])return {};
    for(int j=0;j<n;++j)if(b.col[orig.k-n+j]!=in.col[reversed?n-1-j:j])return {};
    return Rebuilt{b,move(moves),int(reversed)};
}
struct Result {
    std::string op;
    int cost=0,step=0,cut=0,pickup=0,home=0,anchor=0,E0=0,E1=0,M0=0,M1=0;
    Counts c;
};
static int truth(const Problem& p,const std::string& a){
    State x=p.initial;
    if(a.size()>100000)return INT_MAX/4;
    for(unsigned d:a)if(d>=4||!p.apply(x,d))return INT_MAX/4;
    return p.score(x,a.size());
}
static Result solve(const Problem& p,const std::string& before,bool reverse,Limit& lim,int tries=24,int maxCut=13,
                    int maxPick=17,int maxHome=15,int nRot=2,int mode=0) {
    Result ans;ans.op=before;ans.cost=truth(p,before);
    assert(ans.cost<INT_MAX/4&&before.size()<65000);
    Eng e(p,ans.cost,{});
    std::vector<F> past(1,e.root());
    for(unsigned d:before){
        auto x=past.back();assert(e.apply(x,d));past.push_back(x);
    }
    auto& c=ans.c;const auto final=past.back();
    ans.E0=ans.E1=final.e;ans.M0=ans.M1=p.m-final.k;
    std::vector<int> minLen(past.size());int low=p.m;
    for(int i=int(past.size());i--;){low=std::min(low,int(past[i].k));minLen[i]=low;}
    struct Win{int gain,time,drop,geom,survives;};
    std::vector<Win> work;
    for(int t=1;t<int(past.size());++t){
        const auto& a=past[t];
        if(a.k<=6||a.k<=past[t-1].k)continue;
        for(int n=2;n<=std::min(9,int(a.k)-5);++n){
            int e0=0,e1=0,effects=0;
            for(int j=0;j<n;++j){
                const int at=a.k-n+j;
                const int prev=a.col[at]!=p.goal[at],next=a.col[a.k-1-j]!=p.goal[at];
                e0+=prev;e1+=next;
                if(at<minLen[t])effects+=prev-next;
            }
            if(e0>e1&&effects<=0)++c.onlyTransient;
            if(effects>0)++c.positiveSurvival;
            if((mode&1)?effects<=0:e0<=e1)continue;
            const int ret=a.k-n;int best=BIG;
            for(int d=1;d<=maxCut&&d<ret;++d){
                const int x=a.at(ret-d-1);
                const int h=e.taxi(a.head(),x);
                if(h<=d&&((h^d)&1)==0)best=std::min(best,d);
            }
            ++c.windows;
            if(best<BIG)work.push_back({(mode&1)?effects:e0-e1,t,n,best,effects});
        }
    }
    std::stable_sort(work.begin(),work.end(),[](Win a,Win b){
        return std::tuple{-a.gain,a.geom,-a.time,a.drop}<std::tuple{-b.gain,b.geom,-b.time,b.drop};
    });
    const auto save=[&](const F& q,std::string code,int t,int cut,int recover,int home,int anchor){
        const int cost=e.cost(q);
        if(cost>=ans.cost||code.size()>100000||code.size()!=q.time)return;
        if(truth(p,code)!=cost)return;
        ans.op=move(code);ans.cost=cost;ans.step=t;ans.cut=cut;ans.pickup=recover;ans.home=home;ans.anchor=anchor;
        ans.E1=q.e;ans.M1=p.m-q.k;
        ++c.improvements;
    };
    for(auto w:work){
        if(!lim.alive||Clock::now()>=lim.until||c.chosen>=tries)break;
        ++c.chosen;
        const int t=w.time;const auto& s=past[t];const int retain=s.k-w.drop;
        std::unordered_set<std::string> unique;
        for(int d=1;d<=maxCut&&d<retain&&lim.alive;++d){
            const int end=s.at(retain-d-1),direct=e.taxi(s.head(),end);
            if(direct>d||((d^direct)&1))continue;
            ++c.targets;
            for(int rot=0;rot<nRot&&lim.alive;++rot){
                Paths nav(p,s,lim,CUT,end,retain,rot);
                auto path=nav.path(d,d);if(!path||!unique.insert(*path).second)continue;
                auto q=cut(p,e,s,*path,retain);
                if(!q)continue;
                ++c.emptyCuts;
                for(int rot2=0;rot2<nRot&&lim.alive;++rot2){
                    auto v=retrieve(p,e,lim,s,*q,reverse,maxPick,rot2);
                    if(!v)continue;
                    ++c.restored;++c.oldFoodExact;c.drop+=w.drop;c.cutTurns+=d;c.receiveTurns+=v->moves.size();
                    c.cutGain+=int(s.e)-v->f.e;
                    const std::string prefix=before.substr(0,t)+*path+v->moves;
                    if(e.cost(v->f)<ans.cost){++c.terminal;save(v->f,prefix,t,d,v->moves.size(),0,-1);}
                    int limAnchor=t;
                    while(limAnchor+1<int(past.size())&&limAnchor<t+((mode&8)?16:6)&&past[limAnchor+1].k==s.k&&board(past[limAnchor+1],s,p))++limAnchor;
                    for(int a=t;a<=limAnchor&&lim.alive;++a){
                        ++c.anchors;Paths h(p,v->f,lim,FREE,past[a].head(),0,rot2);
                        if((mode&2)&&a<int(before.size()))h.forbid=p.adj[past[a].head()][before[a]];
                        if(mode&4)h.terminal=[&](const std::string& op){
                            F chk=v->f;
                            if(!play_neutral(e,chk,op)||chk.k!=s.k||!board(chk,past[a],p))return false;
                            for(int at=a;at<std::min(a+8,int(before.size()));++at){
                                const int x=p.adj[chk.head()][before[at]];
                                const bool edFood=x>=0&&chk.food[x]!=past[at].food[x];
                                const bool neck=x==chk.at(1);
                                const bool ok=e.apply(chk,before[at]);
                                if(!ok||chk.k!=past[at+1].k){
                                    ++c.forecastReject;
                                    if(!ok&&neck)++c.forecastNeck;
                                    else if(edFood)++c.forecastFood;
                                    else if(ok)++c.forecastCut;
                                    else ++c.forecastOther;
                                    return false;
                                }
                            }
                            return true;
                        };
                        const int64_t oldwork=lim.work;
                        auto home=h.path(0,maxHome);
                        c.returnWork+=lim.work-oldwork;
                        if(!home)continue;
                        ++c.returnLeaf;
                        F r=v->f;
                        if(!play_neutral(e,r,*home)||r.head()!=past[a].head()||r.k!=s.k||!board(r,past[a],p))continue;
                        ++c.rejoined;c.sameNeck+=r.at(1)==past[a].at(1);c.sameBody+=body(r,past[a]);c.returnTurns+=home->size();
                        bool ok=true;int first=0;
                        for(int i=a;i<int(before.size());++i){
                            ++c.suffixSteps;
                            const int x=p.adj[r.head()][before[i]];
                            const bool fd=x>=0&&r.food[x]!=past[i].food[x];
                            const bool nd=x==r.at(1);
                            if(!e.apply(r,before[i])){
                                if(nd)++c.failNeck;
                                else if(fd)++c.failFood;
                                else ++c.failOther;
                                if(!first)first=nd?1:fd?2:4;
                                ok=false;break;
                            }
                            const bool cd=r.k!=past[i+1].k;
                            if(!first&&(fd||cd))first=fd?2:3;
                        }
                        if(first==1)++c.neckDiff;
                        if(first==2)++c.foodDiff;
                        if(first==3)++c.cutDiff;
                        if(first==4)++c.trueDiff;
                        if(!first)++c.neutralResult;
                        if(ok&&first==3)++c.failCut;
                        if(!ok){++c.suffixFailed;continue;}
                        ++c.suffixValid;
                        c.liveAfter+=w.survives>0;
                        c.lostLength+=r.k<final.k;
                        c.keptErrors+=int(final.e)-r.e;
                        if(e.cost(r)<ans.cost)
                            save(r,prefix+*home+before.substr(a),t,d,v->moves.size(),home->size(),a);
                    }
                }
            }
        }
    }
    return ans;
}
} // namespace reverse3_63
