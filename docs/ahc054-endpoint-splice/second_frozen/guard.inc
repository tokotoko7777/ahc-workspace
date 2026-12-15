#ifndef AHC054_GUARD
#define AHC054_GUARD 1
#endif
#ifndef AHC054_GUARD_LIMIT
#define AHC054_GUARD_LIMIT 32
#endif
namespace guard54{
struct Stats{int checks=0,losses=0,fallback=0,ratio=0,deadline=0,prior_eq=0;};
Stats st;
vector<char> elect(const Problem& p,const vector<char>& base,const vector<char>& candidate,Clock::time_point end) {
    if(base==candidate){st.prior_eq=1;return base;}
    constexpr int R=AHC054_GUARD_LIMIT;
    vector<int> order(p.n*p.n);iota(order.begin(),order.end(),0);order.erase(order.begin()+p.start);
    mt19937 rng(527142591);
    Fictional replay(p);
    double reference=0,delta=0,sq=0;
    vector<double> rel;
    for(int k=0;k<R;++k){
        shuffle(order.begin(),order.end(),rng);
        if(Clock::now()+chrono::milliseconds(3)>=end){++st.deadline;break;}
        int a=replay.evaluate(base,order,end),b=replay.evaluate(candidate,order,end);
        if(a<=0||b<=0){++st.deadline;break;}
        reference+=a;
        const double d=b-a;delta+=d;sq+=d*d;rel.push_back(double(b)/a);
        st.losses+=a-b>max(280.0,(AHC054_GUARD==1?.47:.42)*a);
        ++st.checks;
        if(st.losses>(AHC054_GUARD==1?3:1)){st.fallback=1;return base;}
    }
    const int n=rel.size();
    if(n<16){st.fallback=2;return base;}
    sort(rel.begin(),rel.end());
    const double m=delta/n,err=sqrt(max(0.,(sq-n*m*m)/(n-1))/n);
    st.ratio=lround(1000*rel[n/2]);
    const double required=max(reference/n*(AHC054_GUARD==1?.025:.045),err*(AHC054_GUARD==1?.20:.45));
    if(m<required){st.fallback=3;return base;}
    return candidate;
}
}
