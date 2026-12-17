#define AHC048_UNIT
#include "portfolio.cpp"
#include <fstream>
#include <memory>
#include <ctime>
namespace residue48 {
using namespace std;
using dose48::Plate;
using dose48::C;
struct Budget{
    int need=0,ops=0,active=0,first=0,refills=0;
};
static int ceil_by(int u,int q){return (u+q-1)/q;}
static Budget budget(const vector<int>& amounts,int q,int h,int mixed){
    Budget out;out.need=h-mixed;out.ops=2*(h-mixed)+(2*q+1)*mixed;
    for(int v:amounts)if(v){
        const int ref=ceil_by(v,q)-1;
        out.need+=2+ref;out.ops+=q+2+(2*q+1)*ref;++out.active;out.first+=2;out.refills+=ref;
    }
    return out;
}
static int channel_turns(int v,int q){
    return v>0?q+2+(2*q+1)*(ceil_by(v,q)-1):0;
}
static int channel_pours(int v,int q){
    return v>0?ceil_by(v,q)+1:0;
}
static double dist(const C& a,const C& b){
    double d=0.;
    for(int j=0;j<3;++j){const double v=a[j]-b[j];d+=v*v;}
    return sqrt(d);
}
struct Check {
    vector<int> amounts;
    vector<double> error;
    int mixed=0;
    double E=0.;
    Budget b;
    long long score=0;
};
static Check inspect(const Plate& p){
    assert(int(p.recipes.size())==p.H&&p.q>=2&&p.q<=10);
    Check a;a.amounts.assign(p.K,0);a.error.resize(p.H);
    for(int i=0;i<p.H;++i){
        auto r=p.recipes[i];C x{};
        if(r[0]==255){assert(r[1]<p.K);x=p.tube[r[1]];}
        else{
            ++a.mixed;
            vector<int> t(p.K);
            for(int j=0;j<p.q;++j){
                assert(r[j]<p.K);
                ++t[r[j]];
                for(int k=0;k<3;++k)x[k]+=p.tube[r[j]][k]/p.q;
            }
            for(int k=0;k<p.K;++k){
                const int ready=p.q-a.amounts[k]%p.q;
                assert(t[k]<=ready);
                a.amounts[k]+=t[k];
            }
        }
        a.error[i]=dist(x,p.target[i]);a.E+=a.error[i];
    }
    a.b=budget(a.amounts,p.q,p.H,a.mixed);
    assert(a.b.need>=p.H&&a.b.ops<=p.T);
    a.score=1+1LL*p.D*(a.b.need-p.H)+llround(1e4*a.E);
    return a;
}
struct Term{int at,s,old_a;array<double,11> e;};
struct Trace{uint8_t from=255,x=255;};
struct Cache {
    struct Step {std::array<uint8_t,11> next{};uint8_t first=0,last=0;};
    const int q;std::vector<Step> list;
    explicit Cache(int Q):q(Q),list(Q*(Q+1)*(4*Q)) {
        for(int mod=0;mod<q;++mod)for(int s=0;s<=q;++s)for(int at=0;at<4*q;++at){
            const int flags=at/q,ra=at%q,rb=(mod+q-ra)%q;
            auto& b=list[(mod*(q+1)+s)*(4*q)+at];
            b.first=max(0,s-(q-rb));b.last=min(s,q-ra)+1;
            if(b.first>b.last)b.first=b.last;
            for(int x=b.first;x<b.last;++x){
                const int y=s-x,flag=flags|(x>0?1:0)|(y>0?2:0);
                b.next[x]=(ra+x)%q+flag*q;
            }
        }
    }
    const Step* begin(int mod,int s)const{return &list[(mod*(q+1)+s)*(4*q)];}
};
static const Cache& transitions(int q){
    static std::array<std::unique_ptr<const Cache>,11> caches;
    if(!caches[q])caches[q]=std::make_unique<const Cache>(q);
    return *caches[q];
}
struct Pick {
    vector<Term> terms;
    vector<int> take;
    long long cost=LLONG_MAX;
    double error=DBL_MAX;
    int pours=0,ops=0,arcs=0,merged=0,pruned_lanes=0,terminal=0,bound_reject=0;
};
static Pick optimize(const Plate& p,const Check& base,int a,int b,bool errors_only=false,bool speed=false,bool cutoff=false){
    Pick out;const int q=p.q;
    double inert=0;
    int sum=0;
    for(int i=0;i<p.H;++i){
        const auto& old=p.recipes[i];
        if(old[0]==255){inert+=base.error[i];continue;}
        int s=0,old_a=0;C other{};
        for(int j=0;j<q;++j){
            const int v=old[j];
            if(v==a||v==b){++s;old_a+=v==a;}
            else if(!speed)for(int k=0;k<3;++k)other[k]+=p.tube[v][k]/q;
        }
        if(!s){inert+=base.error[i];continue;}
        if(speed)for(int j=0;j<q;++j){
            const int v=old[j];if(v==a||v==b)continue;
            for(int k=0;k<3;++k)other[k]+=p.tube[v][k]/q;
        }
        Term now{i,s,old_a,{}};
        for(int x=0;x<=s;++x){
            C c=other;
            for(int k=0;k<3;++k)c[k]+=(p.tube[a][k]*x+p.tube[b][k]*(s-x))/q;
            now.e[x]=dist(c,p.target[i]);
        }
        out.terms.push_back(now);sum+=s;
    }
    if(out.terms.empty()){
        out.cost=base.score;out.error=base.E;out.ops=base.b.ops;out.pours=base.b.need;
        return out;
    }
    const int past_pours=base.b.need-channel_pours(base.amounts[a],q)-channel_pours(base.amounts[b],q);
    const int past_ops=base.b.ops-channel_turns(base.amounts[a],q)-channel_turns(base.amounts[b],q);
    cutoff &= !errors_only;
    const int m=out.terms.size();
    vector<array<double,3>> suffix;
    vector<array<uint16_t,2>> safe;
    const double other_price=1+1LL*p.D*(past_pours+ceil_by(sum,q)-p.H);
    if(cutoff){
        suffix.resize(m+1);
        safe.resize(m+1);
        safe[m][0]=safe[m][1]=(1U<<q)-1;
        for(int i=m;i--;){
            const auto& t=out.terms[i];
            double minerr=DBL_MAX;
            for(int x=0;x<=t.s;++x)minerr=min(minerr,t.e[x]);
            suffix[i][0]=suffix[i+1][0]+minerr;
            suffix[i][1]=suffix[i+1][1]+t.e[t.s];
            suffix[i][2]=suffix[i+1][2]+t.e[0];
            for(int v=0;v<2;++v)for(int r=0;r<q;++r){
                if(r+t.s>q)continue;
                if((safe[i+1][v]>>((r+t.s)%q))&1)
                    safe[i][v]|=1U<<r;
            }
        }
    }
    constexpr int capacity=40;
    array<double,capacity> current,next;
    vector<array<Trace,capacity>> history(out.terms.size());
    current.fill(DBL_MAX);current[0]=0;
    int total=0;
    const Cache* cache=speed?&transitions(q):nullptr;
    for(int layer=0;layer<int(out.terms.size());++layer){
        const auto& term=out.terms[layer];
        next.fill(DBL_MAX);
        const auto canBeat=[&](int at){
            if(!cutoff)return true;
            const int flags=at/q,ra=at%q;
            double lb=suffix[layer][0]*1e4+2*p.D;
            // A one-color suffix has fixed choices. Check whether staying
            // with one active color until the end is physically possible.
            if(!(flags&2)&&((safe[layer][0]>>ra)&1))
                lb=min(lb,suffix[layer][1]*1e4+p.D);
            if(!(flags&1)){
                const int rb=(total%q+q-ra)%q;
                if((safe[layer][1]>>rb)&1)
                    lb=min(lb,suffix[layer][2]*1e4+p.D);
            }
            const double lower=other_price+lb+(inert+current[at])*1e4;
            const bool ok=lower<=base.score+.50001;
            out.bound_reject+=!ok;
            return ok;
        };
        if(cache){
            const auto table=cache->begin(total%q,term.s);
            for(int at=0;at<4*q;++at)if(current[at]!=DBL_MAX&&canBeat(at)){
                const auto& step=table[at];
                out.pruned_lanes+=term.s+1-(step.last-step.first);
                for(int x=step.first;x<step.last;++x){
                    const auto dest=step.next[x];const double value=current[at]+term.e[x];
                    out.merged+=next[dest]!=DBL_MAX;++out.arcs;
                    if(value>=next[dest])continue;
                    next[dest]=value;history[layer][dest]={uint8_t(at),uint8_t(x)};
                }
            }
        }else for(int at=0;at<4*q;++at)if(current[at]!=DBL_MAX&&canBeat(at)){
            const int flags=at/q,ra=at%q,rb=(total%q+q-ra)%q;
            for(int x=0;x<=term.s;++x){
                const int y=term.s-x;
                if(x>q-ra||y>q-rb){++out.pruned_lanes;continue;}
                const int mask=flags|(x>0?1:0)|(y>0?2:0);
                const int there=(ra+x)%q+mask*q;
                const double value=current[at]+term.e[x];
                out.merged+=next[there]!=DBL_MAX;
                ++out.arcs;
                if(value>=next[there])continue;
                next[there]=value;history[layer][there]={uint8_t(at),uint8_t(x)};
            }
        }
        current=next;total+=term.s;
    }
    assert(total==sum);
    int last=-1;
    for(int t=0;t<4*q;++t)if(current[t]!=DBL_MAX){
        const int ra=t%q,rb=(total%q+q-ra)%q,flag=t/q;
        const int ca=(q-ra)%q,cb=(q-rb)%q;
        const int active=popcount(unsigned(flag));
        assert((total+ca+cb)%q==0);
        const int ceil_sum=(total+ca+cb)/q;
        const int extra=ceil_sum-active;
        assert(extra>=0);
        const int op=past_ops+(q+2)*active+(2*q+1)*extra;
        if(op>p.T)continue;
        const int pours=past_pours+active+ceil_sum;
        const double err=inert+current[t];
        const long long cost=1+1LL*p.D*(pours-p.H)+llround(1e4*err);
        ++out.terminal;
        const bool merit=last==-1||(errors_only?
               tuple{err,cost,op}<tuple{out.error,out.cost,out.ops}:
               tuple{cost,op,err}<tuple{out.cost,out.ops,out.error});
        if(merit){last=t;out.ops=op;out.pours=pours;out.cost=cost;out.error=err;}
    }
    assert(last>=0&&(!errors_only?out.cost<=base.score:out.error<=base.E+1e-10));
    out.take.resize(out.terms.size());
    for(int i=int(out.terms.size())-1;i>=0;--i){
        auto t=history[i][last];assert(t.from!=255&&t.x<=out.terms[i].s);
        out.take[i]=t.x;last=t.from;
    }
    assert(last==0);
    return out;
}
static void apply(Plate& p,const Pick&pck,int a,int b){
    for(int i=0;i<int(pck.terms.size());++i){
        const auto& t=pck.terms[i];
        const auto take=pck.take[i];
        if(t.old_a==take)continue;
        auto& r=p.recipes[t.at];
        int s=0;
        for(int j=0;j<p.q;++j)if(r[j]!=a&&r[j]!=b)r[s++]=r[j];
        for(int j=0;j<take;++j)r[s++]=uint8_t(a);
        for(int j=0;j<t.s-take;++j)r[s++]=uint8_t(b);
        assert(s==p.q);
        sort(r.begin(),r.begin()+p.q);
    }
}
struct Metric {
    int pairs=0, accepted=0, actions=0, paidSaved=0,maxDelta=0, errors_go_up=0;
    long long arcs=0, merged=0, rejected=0, floor_rejected=0;
};
static Check polish(Plate& p,bool errors_only,Metric&m,bool fast=false,bool bound=false){
    auto now=inspect(p);
    vector<tuple<int,double,int,int>> pairs;
    for(int a=0;a<p.K;++a)for(int b=a+1;b<p.K;++b){
        if(now.amounts[a]+now.amounts[b]==0)continue;
        int r=(p.q-now.amounts[a]%p.q)%p.q+(p.q-now.amounts[b]%p.q)%p.q;
        pairs.emplace_back(-r,dist(p.tube[a],p.tube[b]),a,b);
    }
    sort(pairs.begin(),pairs.end());
    for(auto [_,d,a,b]:pairs){
        ++m.pairs;
        auto best=optimize(p,now,a,b,errors_only,fast,bound);
        m.arcs+=best.arcs;m.merged+=best.merged;m.rejected+=best.pruned_lanes;m.floor_rejected+=best.bound_reject;
        if(tuple{best.cost,best.ops}>=tuple{now.score,now.b.ops})continue;
        int touches=0;for(int i=0;i<int(best.take.size());++i)touches+=best.terms[i].old_a!=best.take[i];
        if(!touches)continue;
        apply(p,best,a,b);
        auto next=inspect(p);
        assert(next.b.ops==best.ops&&next.b.need==best.pours&&abs(next.E-best.error)<1e-9);
        assert(next.score==best.cost&&next.score<=now.score);
        m.actions+=touches;m.paidSaved+=now.b.need-next.b.need;
        m.errors_go_up+=next.E>now.E+1e-12; ++m.accepted;
        now=move(next);
    }
    p.ops.clear();p.pours=0;p.used=0;p.count=now.amounts;
    p.emit();
    assert(p.pours==now.b.need&&int(p.ops.size())==now.b.ops&&p.used==now.b.active);
    return now;
}
static void emit(const Plate& p,const Check& c,const string& out,const string& arm){
    ofstream file(out+"."+arm+".out");assert(file);
    auto* old=cout.rdbuf(file.rdbuf());p.print();cout.rdbuf(old);
    cout<<setprecision(12)<<"result "<<arm<<' '<<c.score<<' '<<c.b.need<<' '<<c.b.ops<<' '<<c.b.active<<' '<<c.mixed<<' '<<c.E<<'\n';
}
}
