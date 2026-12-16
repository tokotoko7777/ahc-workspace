#ifndef STOP30_JOIN_MODE
#define STOP30_JOIN_MODE 0
#endif
namespace joinstop30 {
struct Entry{
    double n=0.;
    Mask maybe,always;
    void add(double m,const Mask& a,const Mask& b){
        assert(m>=0.);
        if(m==0.)return;
        if(n>0.)always&=b;else always=b;
        n+=m;maybe|=a;
    }
};
struct Poly{array<Entry,21> at;int deg=0;};
Poly product(const Poly& a,const Poly& b){
    Poly out;out.deg=a.deg+b.deg;assert(out.deg<=20);
    for(int i=0;i<=a.deg;++i)if(a.at[i].n>0.)
        for(int j=0;j<=b.deg;++j)if(b.at[j].n>0.)
          out.at[i+j].add(a.at[i].n*b.at[j].n,a.at[i].maybe|b.at[j].maybe,a.at[i].always|b.at[j].always);
    return out;
}
using Atom=array<Entry,2>;
std::optional<Poly> factor(const Solver& s,const signatures30::Exact& z,int c,Clock::time_point until){
    if(!z.complete)return nullopt;
    vector<vector<Atom>> atoms(z.vars.size());
    size_t work=0;
    for(int f=0;f<int(z.vars.size());++f){
        int x=z.vars[f];
        auto& a=atoms[f];a.resize(z.atoms[f].size());
        for(int j=0;j<int(a.size());++j){
            const auto& h=z.atoms[f][j];work+=h.sites.size();
            if(work>=8192){if(Clock::now()>=until)return nullopt;work%=8192;}
            if(!h.maybe[c]||h.always[c])
                a[j][int(h.always[c])].add(double(h.sites.size()),h.maybe,h.always);
            else for(int id:h.sites){
                const auto& p=s.shapes[x].pos[id];
                a[j][int(p.mask[c])].add(1.,p.mask,p.mask);
            }
        }
    }
    auto half=[&](const signatures30::Bucket& b){
        Poly ans;
        for(const auto& row:b.r){
            if((++work&31)==0&&Clock::now()>=until)return optional<Poly>{};
            Poly t;t.at[0].n=1.;
            for(int k=0;k<int(atoms.size());++k){
               if(row.group[k]==UINT16_MAX)continue;
               const auto& a=atoms[k][row.group[k]];
               Poly u;u.deg=1;u.at[0]=a[0];u.at[1]=a[1];
               t=product(t,u);
            }
            ans.deg=max(ans.deg,t.deg);
            for(int i=0;i<=t.deg;++i)ans.at[i].add(t.at[i].n,t.at[i].maybe,t.at[i].always);
        }
        return optional<Poly>{move(ans)};
    };
    Poly out;
    for(auto [l,r]:z.couples){
        if(Clock::now()>=until)return nullopt;
        auto a=half(*l);if(!a)return nullopt;
        auto b=half(*r);if(!b)return nullopt;
        auto f=product(*a,*b);
        out.deg=max(out.deg,f.deg);
        for(int x=0;x<=f.deg;++x)out.at[x].add(f.at[x].n,f.at[x].maybe,f.at[x].always);
    }
    assert(out.deg==int(z.vars.size()));
    return out;
}
std::optional<Poly> project(const Solver&s,const vector<shared_ptr<const signatures30::Exact>>& book,int q,Clock::time_point stop){
    Poly base;base.at[0].n=1.;
    for(const auto& z:book){
        if(!z)return nullopt;
        auto x=factor(s,*z,q,stop);
        if(!x)return nullopt;
        base=product(base,*x);
    }
    return base;
}
struct V{double solve=0.,ready=0.,risk=0.,entropy=0.;};
V score(const Poly& p,double exact_cap){
    V a;double sum=0.;
    for(int q=0;q<=p.deg;++q)sum+=p.at[q].n;
    assert(sum>0.);
    for(int q=0;q<=p.deg;++q)if(p.at[q].n>0.){
        const auto& z=p.at[q];
        double v=z.n/sum,diff=(z.maybe^z.always).count();
        a.solve+=v*(diff==0);
        a.ready+=v*(diff>0&&z.n<=exact_cap);
        a.risk+=v*diff;
        a.entropy-=v*log(v);
    }
    return a;
}
struct S{int calls=0,complete=0,scored=0,timeouts=0,rank_risk=0,rank_ready=0,changed=0,both_zero=0;long long micros=0;} st;
int choose(const Solver& s,const vector<shared_ptr<const signatures30::Exact>>& book,
           const signatures30::Weight& w,const Mask& must,const Mask& may,int old,Clock::time_point until){
    ++st.calls;double productCount=1.;
    for(const auto& z:book){
        if(!z||!z->complete)return old;
        productCount*=z->count;
    }
    assert(!book.empty());
    ++st.complete;
    auto t0=Clock::now();
    auto finish=[&](int q){
        st.micros+=chrono::duration_cast<chrono::microseconds>(Clock::now()-t0).count();
        return q;
    };
    auto limit=min(until,t0+chrono::milliseconds(7));
    if(t0>=limit)return finish(old);
    array<double,Limit> qscore{};
    for(int k=0;k<s.m;++k){
        const auto& f=s.shapes[k];array<double,Limit> prob{};
        for(int j=0;j<int(f.pos.size());++j)if(f.pos[j].active){
            double z=w[k].empty()?1./f.active_count:w[k][j];
            for(int c:f.pos[j].cells)prob[c]+=z;
        }
        for(int c=0;c<s.L;++c){double a=clamp(prob[c],0.,1.);qscore[c]+=a*(1.-a);}
    }
    vector<pair<double,int>> v;
    for(int c=0;c<s.L;++c)if(s.observed[c]<0&&s.lower[c]<s.upper[c]&&c!=old)
        v.emplace_back(-qscore[c]*(must[c]?.85:may[c]?1.25:.70),c);
    sort(v.begin(),v.end());
    vector<int> cand{old};for(int k=0;k<min(4,int(v.size()));++k)cand.push_back(v[k].second);
    if(cand.size()<=1)return finish(old);
    vector<V> weights;
    vector<Poly> outcomes;
    for(int c:cand){
        auto p=project(s,book,c,limit);
        if(!p||Clock::now()>=limit){++st.timeouts;return finish(old);}
        weights.push_back(score(*p,AHC030_WORLD_CAP));
        outcomes.push_back(move(*p));
    }
    ++st.scored;
    int risk=0,ready=0;
    auto better=[](const V& x,const V& y){
        if(x.solve>y.solve+1.e-10)return true;
        if(y.solve>x.solve+1.e-10)return false;
        if(x.ready>y.ready+1.e-10)return true;
        if(y.ready>x.ready+1.e-10)return false;
        return x.risk+1.e-9<y.risk;
    };
    double max_ready=0.;
    for(int j=0;j<int(weights.size());++j){
        if(weights[j].risk+1.e-9<weights[risk].risk)risk=j;
        if(better(weights[j],weights[ready]))ready=j;
        max_ready=max(max_ready,weights[j].solve+weights[j].ready);
    }
    st.rank_risk+=risk!=0;
    // Do not reinterpret identical proof/availability merely as a different
    // candidate score in this arm. The expected certificate work is a tie-break.
    if(weights[ready].solve<=weights[0].solve+1.e-10&&weights[ready].ready<=weights[0].ready+1.e-10)ready=0;
    st.rank_ready+=ready!=0;
    st.both_zero+=max_ready<=1.e-10;
    const int sel=STOP30_JOIN_MODE==1?risk:ready;
    if(sel){
        auto e=[](double d){return llround(1.e6*d);};
        const auto a=weights[0],b=weights[sel];
        cout<<"#JOINSTOP "<<s.operations<<' '<<old<<' '<<cand[sel]<<' '
            <<e(a.solve)<<' '<<e(b.solve)<<' '<<e(a.ready)<<' '<<e(b.ready)<<' '
            <<e(a.risk)<<' '<<e(b.risk)<<' '<<llround(log(productCount)*1.e6)<<'\n';
    }
    if(sel){
        for(int i:{0,sel}){
            cout<<"#JT "<<s.operations<<' '<<cand[i]<<' '<<outcomes[i].deg;
            for(int x=0;x<=outcomes[i].deg;++x){
                const auto& z=outcomes[i].at[x];
                if(z.n==0.)cout<<" -";
                else if(z.maybe==z.always)cout<<' '<<z.always.to_string();
                else if(z.n<=AHC030_WORLD_CAP)cout<<" R";
                else cout<<" F";
            }
            cout<<'\n';
        }
    }
    if constexpr(STOP30_JOIN_MODE!=0){st.changed+=sel!=0;return finish(cand[sel]);}
    return finish(old);
}
void report(){
    cout<<"#JOINSTOPS "<<st.calls<<' '<<st.complete<<' '<<st.scored<<' '<<st.timeouts<<' '
        <<st.rank_risk<<' '<<st.rank_ready<<' '<<st.changed<<' '<<st.both_zero<<' '<<st.micros<<'\n';
}
}
