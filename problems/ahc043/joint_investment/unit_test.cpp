#pragma GCC optimize("O3")
#define AHC043_TEST 1
#include "study.cpp"

Schedule naive(Position p,int rails,Money nr,int T){
    int waits=0;
    for(int i=0;i<=rails;i++){
        const int cost=i<rails?100:5000;
        while(p.cash<cost&&p.day<T){p.cash+=p.rate;p.day++;waits++;}
        if(p.day>=T)return {{T+1,0,0},0,false};
        p.cash-=cost;
        if(i==rails)p.rate=nr;
        p.cash+=p.rate;p.day++;
    }
    return {p,waits,true};
}
int main(){
    mt19937 r(430241);
    long long feasible=0;
    for(int j=0;j<220000;j++){
        int rails=r()%120, cap=1+r()%800,start=r()%cap;
        Money cash=r()%20000, rate=r()%400, extra=r()%700;
        if(j%4==0)cash=r()%200;
        if(j%6==0)rate=0;
        if(j%9==0)rate=r()%100;
        auto base=Position{start,cash,rate};
        auto a=exact_schedule(base,rails,rate+extra,cap);
        auto b=naive(base,rails,rate+extra,cap);
        assert(a.ok==b.ok);
        if(a.ok){
            assert(a.end.day==b.end.day&&a.end.cash==b.end.cash&&a.end.rate==b.end.rate&&a.waits==b.waits);
            ++feasible;
        }
    }
    long long semantic_calls=0;
    for(int test=0;test<140;test++){
        const int n=18,m=80;
        vector<int> h(m),w(m);
        vector<Money> weights(m);
        for(int i=0;i<m;i++){
            h[i]=r()%(n*n);
            do{w[i]=r()%(n*n);}
            while(abs(h[i]/n-w[i]/n)+abs(h[i]%n-w[i]%n)<=4);
            weights[i]=abs(h[i]/n-w[i]/n)+abs(h[i]%n-w[i]%n);
        }
        Network g(n,100,30000,h,w,weights);
        for(int j=0;j<12;j++){
            int site=r()%g.size;
            g.tile[site]=0;g.fares.add(g.coverage[site]);
            auto x=masks(g,m);
            for(int k=0;k<g.size;k++){
                assert(one_site_delta(g.coverage[k],x,weights)==g.fares.delta(g.coverage[k]));
                ++semantic_calls;
            }
        }
    }
    const int n=50,T=210;
    const int a=15*n+12,b=15*n+18,h=10*n+12,w=10*n+18;
    vector<int> home(51,h),office(51,w);
    vector<Money> weights(home.size(),6);
    for(int i=0;i<4;i++)home[i]=a,office[i]=b;
    Network base(n,T,19800,home,office,weights);
    base.step(0,a);base.build(base.shortest_first(a,b));
    assert(base.fares.value()==24);
    Diagnostics c,d;
    Network ctrl=base, act=base;
    const auto x=choose_joint(ctrl,weights,false,c,Clock::time_point::max());
    const auto y=choose_joint(act,weights,true,d,Clock::time_point::max());
    assert(x.a.empty()&&!y.b.empty()&&y.first<0&&y.inc==0&&y.second==47*6&&y.value>0);
    assert(y.day_b>y.day_a&&y.wait_b>0);
    commit(act,y);
    assert(act.fares.value()==24+47*6);
    cout<<"220000 wait schedule comparisons; "<<feasible<<" feasible and all forecasts exact.\n";
    cout<<semantic_calls<<" one-site coverage deltas matched the generic paired updater.\n";
    cout<<"Complementary commuter fixture: first "<<y.first<<", second income +"<<y.second
        <<", joint value +"<<y.value<<", station days "<<y.day_a<<"/"<<y.day_b
        <<" and second waits "<<y.wait_b<<".\n";
}
