#pragma GCC optimize("O3")
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using Money=long long;
struct Project { Money work,value; };
struct Card { int type; Money work,price=0; };

struct Policy {
    int level=0;
    double market_rate=18.;
    std::vector<Project> p;
#if defined(AHC029_TURNOVER) || defined(AHC029_GROWTH_RESERVE)
    std::vector<int> birth;
#endif
    long long unit() const {return 1LL<<level;}

    void observe(const std::vector<Card>& offers) {
        double top=1;
        for(const auto& c:offers) if(c.type==0||c.type==1) {
            const double work=double(c.work)/unit();
            const double price=double(c.price)/unit()/(c.type==1?p.size():1.);
            if(price<=1.18*work) top=std::max(top,work*(c.type==1?1.45:1.));
        }
        market_rate=.955*market_rate+.045*top;
    }
    double utility(const Card& c,int target,int remaining,Money money) const {
        const double scale=unit();
        if(c.type==4) return level<20?1e30:-1e30;
#ifndef AHC029_MARKET_FORECAST
        (void)money;
        auto abandon=[&](const Project& q) {
            if(remaining<4) return -1e20;
#if defined(AHC029_TURNOVER) || defined(AHC029_GROWTH_RESERVE)
            if(remaining>=30 && birth[&q-p.data()]<level) {
                // Old projects with short remaining work are still cheap to finish.
                const double h=q.work/scale,v=q.value/scale;
                if(h>=9 && v<=h+7)
                    return scale*(9.+std::min(18.,.34*h)-.26*v);
            }
#endif
            return q.work>80*scale && q.value<.91*q.work?10.*scale:-8.*scale;
        };
        auto work=[&](const Project& q) {
            if(q.work<=c.work) return double(q.value);
            if(remaining==1) return 0.;
            return double(q.value)*c.work/q.work;
        };
#else
        const double tau=std::max(3.,std::min(remaining,4)*std::max(8.,market_rate))*scale;
        auto potential=[&](Money h,Money v){return v*std::exp(-h/tau);};
        double replacement=0.;
        if(remaining>5) {
            for(double h:{5.,9.,18.,36.,72.,144.,216.})
                replacement+=potential(h*scale,h*scale*1.067);
            replacement/=7.;
        }
        auto work=[&](const Project& q) {
            if(q.work<=c.work)
                return q.value*(1.+(money<32*scale?.14:0.))+.30*replacement;
            if(remaining==1) return 0.;
            const double fraction=double(c.work)/q.work;
            const double marginal=potential(q.work-c.work,q.value)-potential(q.work,q.value);
            const double terminal=remaining<9 ? std::min(1.,remaining*market_rate*scale/q.work) : 1.;
            return (.44*q.value*fraction+1.55*marginal)*terminal;
        };
        auto abandon=[&](const Project& q) {
            if(remaining<5) return -1e20;
            // Value an empty slot only against the known market throughput,
            // and avoid using scarce turns to replace a nearly ready job.
            double lost=potential(q.work,q.value);
            return .66*(replacement-lost)-scale*(3.+.13*market_rate);
        };
#endif
        if(c.type==0) return work(p[target]);
        if(c.type==2) return abandon(p[target]);
        double total=0.;
        for(const auto& q:p) total+=c.type==1?work(q):abandon(q);
        return total;
    }

    std::pair<double,int> target_for(const Card& c,int remaining,Money money) const {
        int where=0;
        double best=utility(c,0,remaining,money);
        if(c.type==0||c.type==2) for(int j=1;j<int(p.size());++j) {
            auto u=utility(c,j,remaining,money);
            if(u>best) best=u,where=j;
        }
        return {best,where};
    }
};
#include <bits/stdc++.h>
using namespace std;
#ifndef AHC029_MODE
#define AHC029_MODE 2
#endif
// Own saved starting policy: https://github.com/tokotoko7777/ahc-workspace/tree/94c34b158aa59b9a2d75153bd452ffa67faab2bd

namespace reroll {
using Clock=std::chrono::steady_clock;
constexpr int SC=32, BLOCKS=16, MAXM=8, MAXN=7;
struct SmallProject{uint16_t work,value;};
struct Choice {
    int card=-1,project=0;
    bool operator==(const Choice&)const=default;
};
struct Env{
    Money normal=0,all=0;
};
using Draws=array<array<SmallProject,MAXM>,SC>;
using Bank=array<Draws,BLOCKS>;

Bank bank(){
    // Local, deterministic quadrature over the public distribution only.
    // Project sizes use midpoint strata in b; independent permutations and
    // antithetic Normal noise for each successive replacement.
    mt19937 rng(2900731);
    normal_distribution<double> normal(0.,.5);
    Bank b{};
    for(auto& z:b)for(int j=0;j<MAXM;++j){
        array<int,SC> bins;
        iota(bins.begin(),bins.end(),0);
        shuffle(bins.begin(),bins.end(),rng);
        array<double,SC> noise;
        for(int q=0;q<SC/2;++q){
            noise[q]=normal(rng);
            noise[q+SC/2]=-noise[q];
        }
        shuffle(noise.begin(),noise.end(),rng);
        for(int q=0;q<SC;++q){
            const double mass=2.+6.*(bins[q]+.5)/SC;
            const int h=lround(exp2(mass));
            const int v=lround(exp2(clamp(mass+noise[q],0.,10.)));
            z[q][j]={uint16_t(h),uint16_t(v)};
        }
    }
    return b;
}

Env usable(const vector<Card>& hand,int used,Money unit){
    Env e{unit,0}; // exactly one guaranteed free replacement in the next hand
    for(int i=0;i<int(hand.size());++i)if(i!=used){
        const auto& c=hand[i];
        if(c.type==0)e.normal=max(e.normal,c.work);
        if(c.type==1)e.all=max(e.all,c.work);
    }
    return e;
}

struct Evaluation{
    Money paid=0,certain_next=0,total=0;
    int filled=0;
};
Evaluation evaluate(const vector<Project>& state,const vector<Card>& hand,Choice action,
                    Money unit,const Draws& next){
    const auto c=hand[action.card];
    assert(0<=c.type&&c.type<4);
    const Env later=usable(hand,action.card,unit);
    Money paid=0,normal=0,all=0;
    int fill=0;
    for(int i=0;i<int(state.size());++i){
        const auto p=state[i];
        bool affected=c.type==1||c.type==3||i==action.project;
        Money work=p.work;
        if(affected){
            if(c.type>=2){++fill;continue;}
            if(work<=c.work){paid+=p.value;++fill;continue;}
            work-=c.work;
        }
        if(work<=later.normal)normal=max(normal,p.value);
        if(work<=later.all)all+=p.value;
    }
    Money total=paid*SC;
    // Hypothetical new projects are generated only for the post-action empty
    // slots. Every candidate receives the same ordered draw sequence in each
    // scenario. We never use future case inputs or try to identify their seed.
    const Money cap_normal=later.normal/unit,cap_all=later.all/unit;
    if(fill==0)total+=SC*max(normal,all);
    else for(const auto& row:next){
        Money one=normal,sum=all;
        for(int t=0;t<fill;++t){
            const auto [h,v]=row[t];
            if(h<=cap_normal)one=max(one,unit*v);
            if(h<=cap_all)sum+=unit*v;
        }
        total+=max(one,sum);
    }
    return {paid,max(normal,all),total,fill};
}

// For a single currently visible project: use up to two played labor cards.
// First is a real hand card; second can be another card or newly acquired free.
// This bound is *not* added across projects.
Money capacity_two(const vector<Card>& hand,Money unit){
    Money a=0,b=unit;
    for(const auto& c:hand)if(c.type<2){
        if(c.work>a){b=max(b,a);a=c.work;}
        else b=max(b,c.work);
    }
    return a? a+b:0;
}

struct Counts {
    int opportunities=0,orig_cancel=0,veto_evals=0,veto=0,pro_evals=0,proposals=0,pro=0,protected_targets=0;
    int deadline_skips=0;
    Money useful_model_gain=0;
};

Choice choose(const Policy& p,const vector<Card>& hand,Choice base,Choice work,
              const Draws& draw,int remaining,int mode,Counts& stat){
    if(p.level==0||remaining<2||work.card<0||hand[base.card].type==4)return base;
    bool has_cancel=false;
    for(const auto& c:hand)has_cancel|=(c.type==2||c.type==3);
    if(!has_cancel)return base;
    ++stat.opportunities;
    const bool orig_cancel=hand[base.card].type>=2;
    stat.orig_cancel+=orig_cancel;
    if(!orig_cancel&&mode==1)return base;
    const Money unit=p.unit();
    const auto w=evaluate(p.p,hand,work,unit,draw);
    if(orig_cancel){
        ++stat.veto_evals;
        const auto removed=evaluate(p.p,hand,base,unit,draw);
        if(w.total>removed.total){
            ++stat.veto;
            stat.useful_model_gain+=(w.total-removed.total)/(SC*unit);
            return work;
        }
        return base;
    }
    if(w.paid!=0||w.certain_next!=0)return base;
    ++stat.pro_evals;
    const Money cap=capacity_two(hand,unit);
    const bool quick=any_of(p.p.begin(),p.p.end(),[&](Project p){return p.work<=cap;});
    Choice best=base;
    Money bt=w.total;
    for(int q=0;q<int(hand.size());++q){
        const int type=hand[q].type;
        if(type!=2&&type!=3)continue;
        const int lim=type==2?p.p.size():1;
        for(int j=0;j<lim;++j){
            // A new cancellation may not remove a job with a guaranteed
            // two-labor-card completion even if the baseline aims elsewhere.
            if(type==3?quick:p.p[j].work<=cap){++stat.protected_targets;continue;}
            ++stat.proposals;
            const Choice o{q,j};
            const auto z=evaluate(p.p,hand,o,unit,draw);
            if(z.total>bt){best=o;bt=z.total;}
        }
    }
    if(best!=base){
        ++stat.pro;
        stat.useful_model_gain+=(bt-w.total)/(SC*unit);
    }
    return best;
}
} // namespace reroll

#ifndef AHC029_UNIT
int main() {
    const auto started=reroll::Clock::now();
    const auto stop=started+std::chrono::milliseconds(1550);
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int n,m,k,t;
    if(!(std::cin>>n>>m>>k>>t)) return 1;
    Policy policy;
    std::vector<Card> hand(n),offer(k);
    policy.p.resize(m);
#if defined(AHC029_TURNOVER) || defined(AHC029_GROWTH_RESERVE)
    policy.birth.resize(m);
#endif
    for(auto& x:hand) std::cin>>x.type>>x.work;
    for(auto& p:policy.p) std::cin>>p.work>>p.value;
    Money money=0;
    reroll::Counts counts;
    reroll::Bank scenarios;
    if constexpr(AHC029_MODE)scenarios=reroll::bank();
    for(int turn=0;turn<t;++turn) {
        const int rem=t-turn;
        int c=0,j=0;
        double best=-1e100,best_work=-1e100;
        reroll::Choice work;
        for(int i=0;i<n;++i) {
            auto [value,where]=policy.target_for(hand[i],rem,money);
#if defined(AHC029_TURNOVER) || defined(AHC029_GROWTH_RESERVE)
            if(policy.level && rem>30 && hand[i].type<2 && hand[i].work*4<policy.unit()*10)
                value+=4.*policy.unit(); // recycle weak labor, unless a stronger payoff wins
#endif
            if(value>best) c=i,j=where,best=value;
            if(hand[i].type<2 && value>best_work)best_work=value,work={i,where};
        }
        if constexpr(AHC029_MODE){
            if(reroll::Clock::now()<stop){
                const auto use=reroll::choose(policy,hand,{c,j},work,scenarios[turn%reroll::BLOCKS],rem,AHC029_MODE,counts);
                c=use.card;j=use.project;
            }else ++counts.deadline_skips;
        }
        if(hand[c].type==4) {
            if(policy.level>=20) return 1;
            ++policy.level;
        }
#if defined(AHC029_TURNOVER) || defined(AHC029_GROWTH_RESERVE)
        const Card used=hand[c];
        for(int i=0;i<m;++i) {
            const bool touched=used.type==1||used.type==3||i==j;
            const bool replaced=((used.type==2||used.type==3)||
                                 (used.type<2&&policy.p[i].work<=used.work));
            if(touched && replaced) policy.birth[i]=policy.level;
        }
#endif
        std::cout<<c<<' '<<j<<'\n'<<std::flush;
        for(auto& p:policy.p) if(!(std::cin>>p.work>>p.value)) return 1;
        if(!(std::cin>>money)) return 1;
        for(auto& x:offer) if(!(std::cin>>x.type>>x.work>>x.price)) return 1;
        policy.observe(offer);
        int pick=0;
        best=-1e100;
        int queued=0;
        for(int i=0;i<n;++i) if(i!=c&&hand[i].type==4) ++queued;
        if(rem>1) for(int i=0;i<k;++i) {
            const auto& x=offer[i];
            if(x.price>money) continue;
            if(x.type==4&&(rem<140||policy.level+queued>=20)) continue;
#ifdef AHC029_GROWTH_RESERVE
            // Reserve 5 units at the new level, not 5 at the current level.
            if(x.type==4 && money-x.price<10*policy.unit()) continue;
#endif
            auto [value,where]=policy.target_for(x,rem-1,money);
            (void)where;
            double net=value-x.price;
            if(x.type==4) {
                // Compare prices if there is more than one growth offer.
                net=1e25-.001*double(x.price);
                if(pick&&offer[pick].type==4 && x.price>=offer[pick].price) continue;
                if(pick&&offer[pick].type==4) best=-1e100;
            }
            if(net>best) pick=i,best=net;
        }
#ifdef AHC029_STATS
        if(rem==1)std::cerr<<"REROLL "<<counts.opportunities<<' '<<counts.orig_cancel<<' '
             <<counts.veto_evals<<' '<<counts.veto<<' '<<counts.pro_evals<<' '
             <<counts.proposals<<' '<<counts.pro<<' '<<counts.protected_targets<<' '
             <<counts.deadline_skips<<' '<<counts.useful_model_gain<<' '<<policy.level<<' '<<(money-offer[pick].price)<<'\n';
#endif
        std::cout<<pick<<'\n'<<std::flush;
        hand[c]=offer[pick];money-=offer[pick].price;
    }
    return 0;
}
#endif
