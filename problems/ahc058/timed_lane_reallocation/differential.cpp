#define main bundled_ahc058_entry
#include "final_solver.cpp"
#undef main

// Direct independently written state replay. All lanes are recomputed every
// turn; the "after" temporary is not the production kernel above.
static i128 naive(const ProductionProblem& g,Tape58 const& tape,
                  array<i128,501>* balance=nullptr) {
    array<array<int,4>,10> p{};
    array<array<i128,4>,10> b{},after{};
    for(auto& row:b)row.fill(1);
    i128 s=1;
    if(balance)(*balance)[0]=s;
    for(int t=0;t<500;++t) {
        int a=tape[t];
        if(a>=0) {
            int j=a%10,l=a/10;
            s-=g.cost[l][j]*(++p[j][l]);
            if(s<0)return -1;
        }
        for(int j=0;j<10;++j){
            s+=g.production[j]*b[j][0]*p[j][0];
            for(int l=0;l<3;++l)after[j][l]=b[j][l]+b[j][l+1]*p[j][l+1];
            after[j][3]=1;
        }
        b=after;
        if(balance)(*balance)[t+1]=s;
    }
    return s;
}
static i128 gross(const ProductionProblem& g,const Tape58& tape,int j,int unit_t,int unit_l) {
    array<i128,4> b{1,1,1,1};array<int,4> p{};
    i128 accum=0;
    for(int t=0;t<500;++t){
        if(tape[t]>=0&&tape[t]%10==j)++p[tape[t]/10];
        if(t==unit_t)++p[unit_l];
        accum+=g.production[j]*b[0]*p[0];
        for(int l=0;l<3;++l)b[l]+=b[l+1]*p[l+1];
    }
    return accum;
}
static void test_price(const ProductionProblem& g,ProductionProblem::State s) {
    auto base=s.apples;
    for(int j=0;j<10;++j)base+=g.future_production(j,s);
    auto p=g.frozen_prices(s);
    if(p.value!=base)abort();
    for(int j=0;j<10;++j)for(int l=0;l<4;++l){
        const auto old=g.future_production(j,s);++s.power[l][j];
        const auto now=g.future_production(j,s);--s.power[l][j];
        if(now-old!=p.derivative[l][j])abort();
    }
}
int main() {
    mt19937_64 rng(58110037);
    int n_price=0,n_timed=0,n_cross=0,n_clean=0,n_time=0,n_invalid=0,n_rebase=0;
    double ref=0,fast=0;
    for(int iter=0;iter<96;++iter) {
        ProductionProblem g;
        for(auto& a:g.production)a=1+rng()%100;
        for(int l=0;l<4;++l)for(int j=0;j<10;++j)
            g.cost[l][j]=(1+rng()%100)*(1LL<<(4*l));
        g.cost[0][0]=1;
        ProductionProblem::State initial;
        for(auto& b:initial.count)b.fill(1);
        auto s=initial;
        Tape58 tape{};
        int focus=rng()%10;
        for(int t=0;t<500;++t){
            int a=rng()%6==0?-1:(t==0?0:(rng()%4)*10+((rng()%7<5)?focus:rng()%10));
            if(t==0)a=0;
            if(a>=0&&s.apples<g.upgrade_cost(s,a))a=-1;
            tape[t]=a;
            if(t%37==0){test_price(g,s);++n_price;}
            g.advance(s,a);
        }
        auto log=make_unique<Ledger58>();
        auto prices=make_unique<Influence58>();
        const auto total=ledger58(g,initial,tape,log.get());
        if(naive(g,tape)!=total||total!=s.apples)abort();
        price58(g,*log,*prices);
        for(int i=0;i<130;++i){
            const int t=rng()%500,j=rng()%10,l=rng()%4;
            if(gross(g,tape,j,t,l)-gross(g,tape,j,500,l)!=(*prices)[t][j][l])abort();
            ++n_timed;
            const int a=tape[t];
            if(a>=0&&j!=a%10){
                auto edit=tape;
                edit[t]=l*10+j;
                auto true_value=naive(g,edit);
                if(true_value>=0){
                    const i128 expected=total+(*prices)[t][j][l]-g.cost[l][j]*(log->end_power[j][l]+1)-
                        (*prices)[t][a%10][a/10]+g.cost[a/10][a%10]*log->end_power[a%10][a/10];
                    if(true_value!=expected)abort();
                    ++n_cross;
                }
            }
        }
        // Costs can be intentionally wasteful at late turns. The entire
        // bulk-deleted schedule must be pointwise no poorer and still legal.
        auto cleaned=tape;
        n_clean+=clean58(cleaned,3,*log,*prices);
        array<i128,501> balan{};
        if(naive(g,cleaned,&balan)<0)abort();
        for(int t=0;t<=500;++t)if(balan[t]<log->balance[t])abort();
        OneLane58 kernel(g,*log,tape,focus,3);
        vector<Tape58> candidates;
        vector<int> first;
        Tape58 cand{};
        for(int i=0;i<512;++i){
            const auto p=propose58(kernel,tape,cand,rng,i&1);
            if(p.first<500){candidates.push_back(cand);first.push_back(p.first);}
        }
        vector<i128> want(candidates.size()), got(candidates.size());
        auto beg=Clock58::now();
        for(size_t i=0;i<candidates.size();++i)want[i]=naive(g,candidates[i]);
        ref+=chrono::duration<double,milli>(Clock58::now()-beg).count();
        beg=Clock58::now();
        for(size_t i=0;i<candidates.size();++i)got[i]=kernel.evaluate(candidates[i],first[i]);
        fast+=chrono::duration<double,milli>(Clock58::now()-beg).count();
        if(want!=got)abort();
        n_time+=want.size();n_invalid+=count(want.begin(),want.end(),-1);
        // Commit real prefix changes, reject illegal drafts, then test the
        // same representation again from the newly accepted state.
        for(int i=0;i<100;++i){
            const auto p=propose58(kernel,tape,cand,rng,i&1);
            if(p.first==500)continue;
            const auto a=kernel.evaluate(cand,p.first),b=naive(g,cand);
            if(a!=b)abort();
            ++n_rebase;
            if(a>=0 && i%4==0){
                tape=cand;
                if(kernel.evaluate<true>(tape,p.first)!=a)abort();
            }
        }
    }
    cout<<"states="<<n_price<<" per_state_derivatives=40"
        <<" lifetime="<<n_timed<<" cross_lane="<<n_cross<<" bulk_removed="<<n_clean
        <<" fixed_trace="<<n_time<<" infeasible="<<n_invalid<<" prefix_rebase="<<n_rebase
        <<" naive_ms="<<ref<<" one_lane_ms="<<fast<<" factor="<<ref/fast<<'\n';
}
