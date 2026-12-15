#pragma GCC optimize("O3")
#define AHC043_SEED_PORTFOLIO 1
#include <bits/stdc++.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <limits>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>
// MIT, https://github.com/tokotoko7777/ahc-workspace/blob/46cbc1ff5548f82b99e16300ca1a5c3ca51984ca/library/paired-coverage-reward.hpp
#include <cassert>
#include <utility>
#include <vector>

// Each weighted item pays once as soon as both its sides are covered.
// An event is 2*item+side, where side is 0 or 1. Coverage only increases.
class PairedCoverageReward {
    std::vector<long long> weight_;
    std::vector<unsigned char> live_,staged_;
    std::vector<int> touched_;
    long long value_=0;
public:
    explicit PairedCoverageReward(std::vector<long long> weights)
        : weight_(std::move(weights)),live_(weight_.size()),staged_(weight_.size()) {
        touched_.reserve(weight_.size());
    }
    long long value() const {return value_;}
    void add(const std::vector<int>& events) {
        for(int e:events) {
            assert(0<=e && e/2<int(live_.size()));
            auto& x=live_[e/2];
            if(x==3) continue;
            x|=1<<(e&1);
            if(x==3) value_+=weight_[e/2];
        }
    }
    long long delta(const std::vector<int>& events) {
        long long result=0;
        touched_.clear();
        for(int e:events) {
            assert(0<=e && e/2<int(live_.size()));
            int j=e/2;
            if(live_[j]==3) continue;
            if(!staged_[j]) touched_.push_back(j);
            staged_[j]|=1<<(e&1);
        }
        for(int i:touched_) {
            if((live_[i]|staged_[i])==3) result+=weight_[i];
            staged_[i]=0;
        }
        return result;
    }
};


using Money=long long;
struct Transfer {int type, cell;};
struct Network {
    const int n,t,size;
    Money cash;
    PairedCoverageReward fares;
    std::vector<Transfer> actions;
    std::vector<std::array<int,4>> adj;
    std::vector<std::vector<int>> area,coverage;
    std::vector<int> tile;

    Network(int n_,int turns,Money initial,const std::vector<int>& homes,
            const std::vector<int>& offices,const std::vector<Money>& prices)
        :n(n_),t(turns),size(n*n),cash(initial),fares(prices),adj(size),area(size),
         coverage(size),tile(size,-1) {
        for(int p=0;p<size;++p) {
            const int r=p/n,c=p%n;
            adj[p]={c?p-1:-1,c+1<n?p+1:-1,r?p-n:-1,r+1<n?p+n:-1};
            for(int i=-2;i<=2;++i) for(int j=-2;j<=2;++j)
                if(std::abs(i)+std::abs(j)<=2 && 0<=r+i && r+i<n && 0<=c+j && c+j<n)
                    area[p].push_back((r+i)*n+c+j);
        }
        for(int i=0;i<int(homes.size());++i) {
            for(int p:area[homes[i]]) coverage[p].push_back(2*i);
            for(int p:area[offices[i]]) coverage[p].push_back(2*i+1);
        }
    }
    int dist(int a,int b) const {return std::abs(a/n-b/n)+std::abs(a%n-b%n);}
    void step(int type=-1,int cell=-1) {
        if(type>=0) {
            const int cost=type?100:5000;
            assert(cash>=cost);
            cash-=cost;
            tile[cell]=type;
            if(type==0) fares.add(coverage[cell]);
        }
        cash+=fares.value();
        actions.push_back({type,cell});
        assert(int(actions.size())<=t);
    }
    void pay_step(int type,int cell) {
        const int cost=type?100:5000;
        while(cash<cost) {
            assert(fares.value()>0);
            step();
        }
        step(type,cell);
    }
    int rail(int a,int b,int c) const {
        constexpr std::array<int,16> shapes{0,0,0,1,0,4,5,0,0,3,6,0,2,0,0,0};
        int mask=0;
        for(int d=0;d<4;++d) if(adj[b][d]==a || adj[b][d]==c) mask|=1<<d;
        assert(shapes[mask]>0);
        return shapes[mask];
    }
    std::vector<int> shortest_first(int a,int b) const {
        std::vector<int> path{a};
        while(a/n!=b/n) a+=(a/n<b/n?n:-n),path.push_back(a);
        while(a%n!=b%n) a+=(a%n<b%n?1:-1),path.push_back(a);
        return path;
    }
    void build(const std::vector<int>& path) {
        for(int j=1;j+1<int(path.size());++j)
            pay_step(rail(path[j-1],path[j],path[j+1]),path[j]);
        pay_step(0,path.back());
    }
    bool start(const std::vector<int>& homes,const std::vector<int>& offices,
               const std::vector<Money>& prices) {
        // Only 13*13 possible station pairs per commuter; accumulating exact
        // fare at those pairs avoids scoring millions of pairs independently.
        std::vector<int> earnings(size*size);
        for(int i=0;i<int(homes.size());++i)
            for(int a:area[homes[i]]) for(int b:area[offices[i]])
                earnings[std::min(a,b)*size+std::max(a,b)]+=prices[i];
        Money best=0;
        int from=-1,to=-1,want=0;
        for(int a=0;a<size;++a) for(int b=a+1;b<size;++b) {
            if(!earnings[a*size+b]) continue;
            const int d=dist(a,b), cost=10000+100*(d-1);
            if(cost>cash || d+1>t) continue;
            Money value=1LL*(t-d)*earnings[a*size+b]-cost;
            if(value>best) best=value,from=a,to=b,want=earnings[a*size+b];
        }
        if(from<0) return false;
        step(0,from);
        build(shortest_first(from,to));
        assert(fares.value()==want);
        return true;
    }
    int finish_day(int rails) const {
        Money money=cash,income=fares.value();
        int day=actions.size();
        for(int i=0;i<=rails;++i) {
            const int cost=i==rails?5000:100;
            if(money<cost) {
                if(!income) return t+1;
                Money wait=(cost-money+income-1)/income;
                day+=wait;money+=wait*income;
            }
            ++day;
            if(day>t) return day;
            money+=income-cost;
        }
        return day;
    }
    bool extend() {
        std::vector<int> dist(size,-1),prev(size,-1),q;
        for(int i=0;i<size;++i) if(tile[i]==0) {
            dist[i]=0;
            q.push_back(i);
        }
        for(int j=0;j<int(q.size());++j) {
            int v=q[j];
            for(int p:adj[v]) if(p>=0 && tile[p]==-1 && dist[p]<0) {
                dist[p]=dist[v]+1;
                prev[p]=v;
                q.push_back(p);
            }
        }
        Money best=0;
        int at=-1;
        for(int p=0;p<size;++p) {
            if(tile[p]==0 || (tile[p]==-1 && dist[p]<0) || coverage[p].empty()) continue;
            Money delta=fares.delta(coverage[p]);
            if(!delta) continue;
            const int rails=std::max(0,dist[p]-1), day=finish_day(rails);
            if(day>t) continue;
            const Money gain=delta*(t-day+1)-5000-100*rails;
            if(gain>best) best=gain,at=p;
        }
        if(at<0) return false;
        std::vector<int> path{at};
        if(tile[at]==-1) for(int p=prev[at];p>=0;p=prev[p]) path.push_back(p);
        std::reverse(path.begin(),path.end());
        build(path);
        return true;
    }
};
#if defined(AHC043_SEED_PORTFOLIO) || defined(AHC043_GEOMETRY_CONTROL)
using Clock=std::chrono::steady_clock;
struct Start {int a,b,rate,dist;long long base;};

static std::vector<Start> seeds(const Network& model,const std::vector<int>& home,
                                const std::vector<int>& office,const std::vector<Money>& fare) {
    const int n2=model.size;
    std::vector<int> earns(n2*n2);
    for(int i=0;i<int(home.size());++i)
        for(int a:model.area[home[i]]) for(int b:model.area[office[i]])
            earns[std::min(a,b)*n2+std::max(a,b)]+=fare[i];
    std::vector<Start> possible;
    for(int a=0;a<n2;++a) for(int b=a+1;b<n2;++b) {
        const int rate=earns[a*n2+b];
        if(!rate) continue;
        const int d=model.dist(a,b),cost=10000+100*(d-1);
        if(cost>model.cash || d+1>model.t) continue;
        long long base=1LL*rate*(model.t-d)-cost;
        if(base>0) possible.push_back({a,b,rate,d,base});
    }
    if(possible.empty()) return {};
    std::vector<long long> exposure(n2);
    for(int p=0;p<n2;++p)
        for(int e:model.coverage[p]) exposure[p]+=fare[e/2];

    auto top=[&](int profile,const std::vector<Start>& prior,bool spatial) {
        int idx=-1;
        long long value=std::numeric_limits<long long>::lowest();
        for(int i=0;i<int(possible.size());++i) {
            const auto& s=possible[i];
            if(spatial && std::any_of(prior.begin(),prior.end(),[&](const Start& q){
                const int match=std::min(model.dist(s.a,q.a)+model.dist(s.b,q.b),
                                         model.dist(s.a,q.b)+model.dist(s.b,q.a));
                return match<6;
            })) continue;
            const auto cost=10000+100*(s.dist-1);
            const auto saved=model.cash-cost;
            const auto lag=std::max(0LL,5000-saved-s.rate);
            auto wait=(lag+s.rate-1)/s.rate;
            const int delay=s.dist+1+std::min<Money>(1000,wait);
            const auto breadth=exposure[s.a]+exposure[s.b];
            const auto uncovered=std::max(0LL,breadth-2LL*s.rate);
            long long merit=s.base;
            switch(profile) {
                case 1: merit=1'000'000LL*s.rate/(16+delay);break;
                case 2: merit-=5'000LL*delay;break;
                case 3: merit+=200*uncovered;break;
                case 4: merit+=500*uncovered;break;
                case 5: merit+=500*uncovered-3'000LL*delay;break;
                case 6: merit+=300*std::min(exposure[s.a],exposure[s.b]);break;
            }
            if(merit>value) value=merit,idx=i;
        }
        return idx;
    };
    const auto first=possible[top(0,{},false)];
    std::vector<Start> result{first,first};
    for(int p=1;p<=6;++p) {
        const int idx=top(p,result,true);
        result.push_back(idx>=0 ? possible[idx] : first);
    }
    return result;
}
static std::vector<int> initial_path(Network& model,const Start& s,int shape) {
    if(shape==0) return model.shortest_first(s.a,s.b);
    if(shape==1) {
        auto path=model.shortest_first(s.b,s.a);
        std::reverse(path.begin(),path.end());
        return path;
    }
    // All paths remain Manhattan-shortest; score reachable minor station
    // upgrades along a partial ordering of the rectangle between the ends.
    model.fares.add(model.coverage[s.a]);
    model.fares.add(model.coverage[s.b]);
    const int n=model.n;
    const int r0=s.a/n,c0=s.a%n,r1=s.b/n,c1=s.b%n;
    const int h=std::abs(r1-r0)+1,w=std::abs(c1-c0)+1;
    const int sr=r1>=r0?1:-1,sc=c1>=c0?1:-1;
    std::vector<long long> dp(h*w);
    std::vector<int> trace(h*w,-1);
    auto cell=[&](int i,int j){return (r0+i*sr)*n+c0+j*sc;};
    for(int i=0;i<h;++i) for(int j=0;j<w;++j) {
        if(!i && !j) continue;
        const int p=cell(i,j),q=i*w+j;
        const Money upside=model.fares.delta(model.coverage[p]);
        const auto x=uint32_t(p*77411U+shape*31157U);
        const auto noise=((x^(x>>13))*0x9e3779b9U)>>27;
        const long long bonus=(8-shape)*upside+(shape-1)*noise;
        int from=(i>0 && (!j || dp[q-w]>dp[q-1])) ? q-w : q-1;
        dp[q]=dp[from]+bonus;
        trace[q]=from;
    }
    std::vector<int> path;
    for(int q=h*w-1;q>=0;q=trace[q]) path.push_back(cell(q/w,q%w));
    std::reverse(path.begin(),path.end());
    return path;
}
#endif


#ifndef AHC043_MODE
#define AHC043_MODE 1
#endif
#ifndef AHC043_TIME
#define AHC043_TIME 2350
#endif
#ifndef AHC043_TRACE
#define AHC043_TRACE 0
#endif
#ifndef AHC043_FAST_FARE
#define AHC043_FAST_FARE 1
#endif
#ifndef AHC043_EARLY
#define AHC043_EARLY 5
#endif
using namespace std;
constexpr int NEAR_CANDIDATES=10;
constexpr int STATION_PRICE=5000,TRACK_PRICE=100;
struct Position {int day; Money cash,rate;};
struct Schedule {Position end;int waits;bool ok;};
static Money wait_for(Money cost,Money money,Money rate){
    if(cost<=money)return 0;
    if(!rate)return 1000000000;
    return (cost-money+rate-1)/rate;
}
// Earliest feasible schedule of k identical rail purchases, then one station.
// No new service before the station; service begins on its construction turn.
Schedule exact_schedule(Position p,int rails,Money new_income,int limit){
    const Position invalid{limit+1,0,0};
    Money w=0;
    if(rails>0){
        const Money need=TRACK_PRICE+(rails-1)*max<Money>(0,TRACK_PRICE-p.rate);
        w=wait_for(need,p.cash,p.rate);
        if(p.day+w+rails>=limit)return {invalid,0,false}; // room for the station
        p.cash+=(w+rails)*p.rate-1LL*TRACK_PRICE*rails;
        p.day+=w+rails;
    }
    const Money u=wait_for(STATION_PRICE,p.cash,p.rate);
    if(p.day+u+1>limit)return {invalid,0,false};
    p.day+=u+1;
    p.cash+=u*p.rate-STATION_PRICE+new_income;
    p.rate=new_income;
    return {p,int(w+u),true};
}
Money at_end(Position p,int T){return p.cash+1LL*(T-p.day)*p.rate;}

struct Routes {
    vector<int> dist,prev;
    Routes(const Network& g,const vector<int>& tile):dist(g.size,-1),prev(g.size,-1){
        vector<int> q;q.reserve(g.size);
        for(int a=0;a<g.size;a++)if(tile[a]==0){dist[a]=0;q.push_back(a);}
        for(int i=0;i<(int)q.size();i++){
            const int u=q[i];
            for(int v:g.adj[u])if(v>=0&&tile[v]==-1&&dist[v]<0){
                dist[v]=dist[u]+1;prev[v]=u;q.push_back(v);
            }
        }
    }
    int rails(const vector<int>& tile,int p)const{
        if(tile[p]==0)return -1;
        if(tile[p]>=1)return 0;
        return dist[p]<0?-1:dist[p]-1;
    }
    vector<int> path(int a)const{
        vector<int> p{a};
        while(prev[a]>=0){a=prev[a];p.push_back(a);}
        reverse(p.begin(),p.end());
        return p;
    }
};

struct Diagnostics {
    long long rounds=0,rebuild=0,pair_evals=0,nonpositive_opportunities=0,
        proposed=0,joins=0,negative=0,zero=0,poor=0,compound_gain=0;
    long long look_examined=0,shared=0;
    long long winning_joins=0,winning_poor=0,winning_zero=0,winning_shared=0;
    int opening_count=0,winner=-1;
    uint64_t open_hash=1469598103934665603ULL;
};
struct Candidate {
    int cell,rails;
    Money delta,gain,latent;
    Position after;
};
struct Decision {
    vector<int> a,b;
    Money value=0,first=0,inc=0,second=0,synergy=0;
    int day_a=0,day_b=0,wait_a=0,wait_b=0;
    Money cash_a=0,cash_b=0;
    bool shared=false;
};

vector<unsigned char> masks(const Network& s,int m){
    vector<unsigned char> has(m);
    for(int p=0;p<s.size;p++)if(s.tile[p]==0)
        for(int e:s.coverage[p])has[e/2]|=1u<<(e&1);
    return has;
}
// In AHC043 home and work are >4 apart; a Manhattan-radius-2
// station cannot cover both ends of one rider. Unlike a generic batch of
// events, one station needs only a test of the already-covered opposite end.
Money one_site_delta(const vector<int>& events,const vector<unsigned char>& active,const vector<Money>& w){
    Money v=0;
    for(int e:events)if(active[e/2]==(2u>>(e&1)))v+=w[e/2];
    return v;
}
vector<int> with_track(const Network& g,const vector<int>& first){
    auto tile=g.tile;
    for(int j=1;j+1<(int)first.size();j++){
        assert(tile[first[j]]==-1);
        tile[first[j]]=g.rail(first[j-1],first[j],first[j+1]);
    }
    tile[first.back()]=0;
    return tile;
}

Decision choose_joint(Network& net,const vector<Money>& weight,bool allow_unprofitable,
                      Diagnostics& d,Clock::time_point end,int quota=NEAR_CANDIDATES){
    ++d.rounds;
    const Position start{int(net.actions.size()),net.cash,net.fares.value()};
    const Money passive=at_end(start,net.t);
    const Routes original(net,net.tile);
    ++d.rebuild;
    const auto active=masks(net,weight.size());
    vector<Candidate> viable;
    viable.reserve(net.size);
    Decision winner;
    for(int a=0;a<net.size;a++){
        const int rails=original.rails(net.tile,a);
        if(rails<0||net.coverage[a].empty())continue;
        const Money delta=AHC043_FAST_FARE?one_site_delta(net.coverage[a],active,weight)
                                             :net.fares.delta(net.coverage[a]);
        const auto s=exact_schedule(start,rails,start.rate+delta,net.t);
        if(!s.ok)continue;
        Money hidden=0;
        for(int e:net.coverage[a])if(active[e/2]==0)hidden+=weight[e/2];
        const Money gain=at_end(s.end,net.t)-passive;
        viable.push_back({a,rails,delta,gain,hidden,s.end});
        if(gain>winner.value){
            winner={};
            winner.a=original.path(a);
            winner.value=winner.first=gain;
            winner.inc=delta;winner.day_a=s.end.day;winner.wait_a=s.waits;winner.cash_a=s.end.cash;
        }
    }
    if(viable.empty())return winner;
    vector<int> order(viable.size());
    iota(order.begin(),order.end(),0);
    vector<int> pick;
    const int direct=quota/2;
    auto take=[&](auto&& comp,int amount,bool latent){
        sort(order.begin(),order.end(),comp);
        for(int i:order){
            const auto& v=viable[i];
            if((latent&&!v.latent)||(!latent&&v.gain<=0))continue;
            bool block=false;
            for(int j:pick)if(j==i||(latent&&net.dist(v.cell,viable[j].cell)<3)){block=true;break;}
            if(!block){
                pick.push_back(i);
                if(--amount==0)break;
            }
        }
    };
    take([&](int a,int b){return pair(viable[a].gain,-viable[a].cell)>
                                 pair(viable[b].gain,-viable[b].cell);},direct,false);
    auto priority=[&](const Candidate& a){
        const Money steps=a.after.day-start.day;
        // Dormant fares are used only for proposing first sites. The actual
        // second-station revenue and dates are recomputed on the built route.
        return 1000LL*a.latent*(net.t-a.after.day+1)/(steps+12);
    };
    take([&](int a,int b){return pair(priority(viable[a]),-viable[a].cell)>
                                 pair(priority(viable[b]),-viable[b].cell);},
         quota-int(pick.size()),true);
    for(int i:pick){
        if(Clock::now()>=end)break;
        const auto& f=viable[i];
        const vector<int> a=original.path(f.cell);
        auto tile=with_track(net,a);
        const Routes second(net,tile);
        ++d.rebuild;
#if AHC043_FAST_FARE
        auto second_mask=active;
        for(int e:net.coverage[f.cell])second_mask[e/2]|=1u<<(e&1);
        auto extra_for=[&](int b){return one_site_delta(net.coverage[b],second_mask,weight);};
#else
        auto fares=net.fares; // only mutable fare state, not the Network.
        fares.add(net.coverage[f.cell]);
        assert(fares.value()==f.after.rate);
        auto extra_for=[&](int b){return fares.delta(net.coverage[b]);};
#endif
        for(int b=0;b<net.size;b++){
            const int length=second.rails(tile,b);
            if(length<0||net.coverage[b].empty())continue;
            const Money extra=extra_for(b);
            ++d.pair_evals;
            if(!extra)continue;
            const auto s=exact_schedule(f.after,length,f.after.rate+extra,net.t);
            if(!s.ok)continue;
            const Money val=at_end(s.end,net.t)-passive;
            if(f.gain<=0&&val>0)++d.nonpositive_opportunities;
            // Equal candidate checks for the ablation. It merely refuses to
            // commit a pair whose first station isn't independently profitable.
            if(val>winner.value&&(allow_unprofitable||f.gain>0)){
                winner.a=a;
                winner.b=second.path(b);
                winner.shared=winner.b.front()==f.cell || (net.tile[b]==-1&&tile[b]>0);
                winner.value=val;
                winner.first=f.gain;
                winner.inc=f.delta;
                winner.second=extra;
                const auto a0=exact_schedule(start,f.rails,start.rate+f.delta,net.t);
                winner.day_a=f.after.day;winner.wait_a=a0.waits;winner.cash_a=f.after.cash;
                winner.day_b=s.end.day;winner.wait_b=s.waits;winner.cash_b=s.end.cash;
                winner.synergy=extra-(AHC043_FAST_FARE?one_site_delta(net.coverage[b],active,weight):net.fares.delta(net.coverage[b]));
            }
        }
    }
    if(!winner.a.empty()){
        ++d.proposed;
        if(!winner.b.empty()){
            ++d.joins;
            d.shared+=winner.shared;
            d.compound_gain+=winner.synergy;
            if(winner.first<=0)++d.poor;
            if(winner.first<0)++d.negative;
            if(!winner.inc)++d.zero;
        }
    }
    return winner;
}

void commit(Network& net,const Decision& x){
    assert(!x.a.empty());
    const Position prev{int(net.actions.size()),net.cash,net.fares.value()};
    net.build(x.a);
    assert(int(net.actions.size())==x.day_a&&net.cash==x.cash_a&&net.fares.value()==prev.rate+x.inc);
    if(!x.b.empty()){
        net.build(x.b);
        assert(int(net.actions.size())==x.day_b&&net.cash==x.cash_b
            &&net.fares.value()==prev.rate+x.inc+x.second);
    }
    assert(at_end(Position{int(net.actions.size()),net.cash,net.fares.value()},net.t)
          ==at_end(prev,net.t)+x.value);
}

struct Opening {Start start;vector<int> path;};

pair<Money,vector<Transfer>> optimize(Network& model,const vector<int>& home,
        const vector<int>& office,const vector<Money>& fares,Clock::time_point deadline,Diagnostics& stats){
    const auto initial=seeds(model,home,office,fares);
    vector<Opening> openings;
    for(int i=0;i<(int)initial.size();i++){
        auto pure=model;
        openings.push_back({initial[i],initial_path(pure,initial[i],i)});
    }
    Money value=model.cash;
    vector<Transfer> solution(model.t,{-1,-1});
    auto save=[&](Network& n,int opening,bool modified,array<long long,4> used={0,0,0,0}){
        Money actual=n.cash+(n.t-int(n.actions.size()))*n.fares.value();
        if(actual<=value)return;
        while(int(n.actions.size())<n.t)n.step();
        assert(actual==n.cash);
        value=actual;solution=move(n.actions);
        stats.winner=2*opening+int(modified);
        stats.winning_joins=used[0];stats.winning_poor=used[1];
        stats.winning_zero=used[2];stats.winning_shared=used[3];
    };
    auto launch=[&](const Opening& o){
        Network s=model;
        s.step(0,o.start.a);
        s.build(o.path);
        assert(s.fares.value()==o.start.rate);
        return s;
    };
    // Protected complete old portfolio, built by the same start cells/paths.
    vector<Money> saved_values;
    for(int j=0;j<(int)openings.size()&&Clock::now()<deadline;j++){
        auto net=launch(openings[j]);
        for(auto [x,y]:net.actions) {
            stats.open_hash^=uint64_t((x+2)*3000+y+1);
            stats.open_hash*=1099511628211ULL;
        }
        ++stats.opening_count;
        while(Clock::now()<deadline&&net.extend()){}
        saved_values.push_back(net.cash+(net.t-int(net.actions.size()))*net.fares.value());
        save(net,j,false);
    }
    if(AHC043_MODE==0)return {value,move(solution)};
    vector<int> work(saved_values.size());
    iota(work.begin(),work.end(),0);
    sort(work.begin(),work.end(),[&](int a,int b) {
        return pair(saved_values[a],-a)>pair(saved_values[b],-b);
    });
    for(int j:work){
        if(Clock::now()>=deadline)break;
        auto net=launch(openings[j]);
        ++stats.look_examined;
        array<long long,4> begin{stats.joins,stats.poor,stats.zero,stats.shared};
        for(int k=0;k<AHC043_EARLY&&Clock::now()<deadline;k++){
            auto x=choose_joint(net,fares,AHC043_MODE==2,stats,deadline);
            if(x.a.empty())break;
            commit(net,x);
        }
        while(Clock::now()<deadline&&net.extend()){}
        save(net,j,true,{stats.joins-begin[0],stats.poor-begin[1],
                         stats.zero-begin[2],stats.shared-begin[3]});
    }
    return {value,move(solution)};
}
#ifndef AHC043_TEST
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    const auto limit=Clock::now()+std::chrono::milliseconds(AHC043_TIME);
    int n,m,t;Money initial;
    if(!(std::cin>>n>>m>>initial>>t))return 1;
    vector<int> home(m),office(m);
    vector<Money> fares(m);
    for(int i=0,a,b,c,d;i<m;i++){
        std::cin>>a>>b>>c>>d;
        home[i]=a*n+b;office[i]=c*n+d;
        fares[i]=std::abs(a-c)+std::abs(b-d);
    }
    Network network(n,t,initial,home,office,fares);
    Diagnostics stats;
    auto [value,output]=optimize(network,home,office,fares,limit,stats);
    for(auto [a,c]:output){
        if(a<0)std::cout<<"-1\n";
        else std::cout<<a<<' '<<c/n<<' '<<c%n<<'\n';
    }
    if(AHC043_TRACE){
        std::cerr<<"Model = "<<value<<'\n';
        std::cerr<<"opens "<<stats.opening_count<<' '<<stats.open_hash<<' '<<stats.winner<<' '
                 <<stats.look_examined<<'\n';
        std::cerr<<"joint "<<stats.rounds<<' '<<stats.rebuild<<' '<<stats.pair_evals<<' '
            <<stats.nonpositive_opportunities<<' '<<stats.proposed<<' '<<stats.joins<<' '
            <<stats.poor<<' '<<stats.negative<<' '<<stats.zero<<' '<<stats.compound_gain<<' '
            <<stats.shared<<' '<<stats.winning_joins<<' '<<stats.winning_poor<<' '
            <<stats.winning_zero<<' '<<stats.winning_shared<<'\n';
    }
}
#endif
