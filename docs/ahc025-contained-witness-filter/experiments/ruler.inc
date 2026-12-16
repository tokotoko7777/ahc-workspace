#ifndef WB_MODE
#define WB_MODE 0
#endif
#ifndef WB_EXTRA
#define WB_EXTRA 0
#endif
#ifndef WB_BANK
#define WB_BANK 12
#endif
#ifndef WB_LOG
#define WB_LOG 0
#endif
#ifndef WB_DIAG
#define WB_DIAG 0
#endif
namespace ruler25 {
using namespace std;
using cert::Set;
using cert::Edge;
using cert::Clock;
using cert::Book;
struct Line { Set x,y,R; int a,c,j,donor,direction; bool auxiliary; };
struct Window {int positive=-1,negative=INT_MAX;};
struct Stat {int used=0,auxiliary=0,reused=0,closed=0,known=0,conflict=0,unshifted=0;} stat;
struct Ruler{
    vector<Set> refs;
};
Ruler build(const vector<int>& g,const Moments& m,mt19937* shuffleSeed=nullptr){
    auto a=g;
    sort(a.begin(),a.end(),[&](int i,int j){return tie(m.mean[i],i)<tie(m.mean[j],j);});
    if(shuffleSeed) {
        // Keep a comparable scale of small objects but vary which items belong
        // to each bag-pair-specific auxiliary basis.
        const int k=min<int>(a.size(),9);
        shuffle(a.begin(),a.begin()+k,*shuffleSeed);
    }
    Ruler r;r.refs.emplace_back();
    Set v;
    const int maxsize=min<int>(a.size(),8);
    for(int i=0;i<maxsize;++i){
        v.add(a[i]);
        if(i<4||i==5||i==7||i+1==maxsize)r.refs.push_back(v);
    }
    return r;
}
struct Bank{
    int d;
    vector<Window> branches;
    explicit Bank(int d0):d(d0),branches(d*d*d*2){}
    Window& at(const Line& z){return branches[(((z.a*d+z.c)*d+z.donor)*2)+(z.direction>0)];}
    bool known(const Line& z){
        if(!z.auxiliary)return false;
        const Window& r=at(z);
        return z.j<=r.positive||z.j>=r.negative;
    }
    void learn(const Line& z,int response){
        if(!z.auxiliary)return;
        const int s=response*z.direction;
        auto& w=at(z);
        if(s>=0)w.positive=max(w.positive,z.j);
        if(s<=0)w.negative=min(w.negative,z.j);
        assert(w.positive<=w.negative);
    }
};
void diag(const Balancer& b,const Moments& m,int step){
    if(!WB_DIAG)return;
    // Only estimated quantities and the assignment. Truth is read exclusively
    // by the external evaluator after the official interaction.
    cout<<"#basis "<<step;
    for(int a=0;a<b.d;++a)
        cout<<' '<<std::setprecision(12)<<forest025::sumMean(Set::from(b.group[a]),m);
    for(int i=0;i<b.n;++i)cout<<' '<<b.where[i];
    cout<<'\n';
}
void run(Balancer& b,Scale& sc,Book& book,Moments& m,mt19937 rng,Clock::time_point stop,int mode){
    const int D=b.d,N=b.n;
    assert(D>=3);
    const int B=min(WB_BANK,max(1,sc.queries/11));
    const auto deadline=min(stop-chrono::milliseconds(170),Clock::now()+chrono::milliseconds(145));
    const int oldCount=sc.queries;
    vector<Set> G(D);
    vector<Ruler> common(D);
    vector<Ruler> privateR(D*D*D);
    for(int g=0;g<D;++g){G[g]=Set::from(b.group[g]);common[g]=build(b.group[g],m);}
    if(mode==3)for(int a=0;a<D;++a)for(int c=a+1;c<D;++c)for(int lane=0;lane<D;++lane)
        if(lane!=a&&lane!=c)privateR[(a*D+c)*D+lane]=build(b.group[lane],m,&rng);
    vector<Line> proposals;
    auto enter=[&](Line z){
        assert(z.x&&z.y&&z.x.cut(z.y)==z.x);
        if(any_of(proposals.begin(),proposals.end(),[&](const auto& v){return (z.x==v.x&&z.y==v.y)||(z.x==v.y&&z.y==v.x);}))return;
        proposals.push_back(z);
    };
    for(int a=0;a<D;++a)for(int c=a+1;c<D;++c){
        enter({G[a],G[c],{},a,c,0,-1,0,false});
        if(mode==2){
            int K=0;
            for(int g:{a,c}){
                auto w=b.group[g];
                sort(w.begin(),w.end(),[&](int i,int j){
                    return pair(m.mean[i],i)<pair(m.mean[j],j);
                });
                for(int j=0;j<min<int>(5,w.size()-1);++j){
                    Set s=Set::one(w[j]);
                    if(g==a)enter({G[a].cut(s),G[c],{},a,c,0,-1,0,false});
                    else enter({G[a],G[c].cut(s),{},a,c,0,-1,0,false});
                    ++K;
                }
            }
        }else for(int lane=0;lane<D;++lane){
            if(lane==a||lane==c)continue;
            const auto& ref=mode==3?privateR[(a*D+c)*D+lane].refs:common[lane].refs;
            for(int j=1;j<int(ref.size());++j){
                const Set w=ref[j];
                enter({G[a],G[c]|w,w,a,c,j,lane,1,true});
                enter({G[a]|w,G[c],w,a,c,j,lane,-1,true});
            }
        }
    }
    vector<int> used(proposals.size());
    Bank bounds(D);
    vector<Set> seen;
    vector<pair<int,int>> previous;
    diag(b,m,0);
    for(int step=0;step<B&&sc.queries>2&&Clock::now()<deadline;++step){
        array<double,25> loads{},var{};
        vector<array<double,100>> cp(D);
        for(int g=0;g<D;++g){
            G[g].each([&](int i){loads[g]+=m.mean[i];for(int j=0;j<N;++j)cp[g][j]+=m.C[i][j];});
            G[g].each([&](int i){var[g]+=cp[g][i];});
        }
        const double mean=accumulate(loads.begin(),loads.begin()+D,0.)/D;
        double best=-1.;int take=-1;
        for(int it=0;it<int(proposals.size());++it){
            if(used[it]||bounds.known(proposals[it]))continue;
            const auto z=proposals[it];
            assert((z.x|z.y).size()==z.x.size()+z.y.size());
            if(const int k=book.infer(z.x,z.y);k!=cert::unknown){
                used[it]=1;++stat.known;bounds.learn(z,k);continue;
            }
            double u=0.,v=m.noise;
            auto dot=[&](int a,Set b){double v=0.;b.each([&](int j){v+=m.C[a][j];});return v;};
            z.x.each([&](int i){u+=m.mean[i];v+=dot(i,z.x)-dot(i,z.y);});
            z.y.each([&](int i){u-=m.mean[i];v+=dot(i,z.y)-dot(i,z.x);});
            if(v<1.e-8)continue;
            const double z0=u/sqrt(v);
            if(abs(z0)>4.)continue;
            const double pp=.5*erfc(-z0*.7071067811865475244),pdf=.39894228040143267794*exp(-.5*z0*z0);
            const double shrink=pdf*pdf/max(1.e-12,pp*(1.-pp));
            array<double,25> gx{};double sum=0.;
            for(int g=0;g<D;++g){
                z.x.each([&](int i){gx[g]+=cp[g][i];});z.y.each([&](int i){gx[g]-=cp[g][i];});sum+=gx[g];
            }
            double risk=0.;const double mid=sum/D;
            for(int g=0;g<D;++g){const double k=gx[g]-mid; risk+=k*k*(1.+.3*abs(loads[g]-mean));}
            const double path=gx[z.a]-gx[z.c];
            const double relevance=mode>=4?(.4*risk+.6*path*path):risk;
            double value=shrink*relevance/v;
            if(z.auxiliary&&mode==1){
                if(find(seen.begin(),seen.end(),z.R)!=seen.end())value*=1.035;
            }
            if(value>best){best=value;take=it;}
        }
        if(take<0||Clock::now()>=deadline)break;
        const auto bestLine=proposals[take];
        used[take]=1;
        const int actual=sc.cmp(bestLine.x.items(),bestLine.y.items());
        bounds.learn(bestLine,actual);++stat.used;
        if(bestLine.auxiliary){
            ++stat.auxiliary;
            if(find(seen.begin(),seen.end(),bestLine.R)!=seen.end())++stat.reused;
            else seen.push_back(bestLine.R);
        }else ++stat.unshifted;
        if(WB_DIAG&&bestLine.auxiliary){
            cout<<"#r "<<bestLine.a<<' '<<bestLine.c<<' '<<bestLine.donor<<' '<<bestLine.j<<' '<<bestLine.direction<<' '<<actual;
            bestLine.R.each([&](int i){cout<<' '<<i;});cout<<'\n';
        }
    }
    stat.closed=count_if(proposals.begin(),proposals.end(),[&](const auto& x){return bounds.known(x);});
    diag(b,m,1);
    if(oldCount>sc.queries){
        forest025::posteriorStart(b,m,rng,stop,30000);
        for(int i=0;i<N;++i)b.w[i]=max(.0001,m.mean[i]);
    }
    if(WB_LOG)cerr<<"H25 wb_used="<<stat.used<<" wb_aux="<<stat.auxiliary<<" wb_reused="<<stat.reused
                  <<" wb_closed="<<stat.closed<<" wb_existing="<<stat.known<<" wb_raw="<<stat.unshifted<<'\n';
}
} // namespace ruler25
