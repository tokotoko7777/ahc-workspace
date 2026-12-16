
namespace forest025 {
struct GroupOrder {
    int n;
    array<uint32_t,26> known{},strict{};
    explicit GroupOrder(int g):n(g){for(int i=0;i<n;++i)known[i]=1u<<i;}
    void closure(){
        for(int j=0;j<n;++j)for(int i=0;i<n;++i)if((known[i]>>j)&1u){
            if((strict[i]>>j)&1u)strict[i]|=known[j];
            strict[i]|=strict[j];known[i]|=known[j];
        }
        for(int i=0;i<n;++i)assert(!((strict[i]>>i)&1u));
    }
    int infer(int a,int b)const{
        const bool x=(known[a]>>b)&1u,y=(known[b]>>a)&1u;
        if(x&&y)return 0;
        if((strict[a]>>b)&1u)return 1;
        if((strict[b]>>a)&1u)return -1;
        return cert::unknown;
    }
    void learn(int a,int b,int sign){
        if(a==b){assert(sign==0);return;}
        if(sign>=0){known[a]|=1u<<b; if(sign)strict[a]|=1u<<b;}
        if(sign<=0){known[b]|=1u<<a; if(sign)strict[b]|=1u<<a;}
        closure();
    }
    void inside(int heavy,int light){
        const unsigned removed=(1u<<heavy)|(1u<<light);
        const unsigned below=known[light]&~removed;
        unsigned above=0;
        for(int i=0;i<n;++i)if((known[i]>>heavy)&1u)above|=1u<<i;
        above&=~removed;
        for(int i=0;i<n;++i){known[i]&=~removed;strict[i]&=~removed;}
        known[heavy]=(1u<<heavy)|below;strict[heavy]=below;
        known[light]=(1u<<light)|below;strict[light]=below;
        for(auto x=above;x;x&=x-1){
            int i=countr_zero(x);known[i]|=removed;strict[i]|=removed;
        }
        closure();
    }
};
double sumMean(Set s,const Moments& m) {
    double z=0.;s.each([&](int i){z+=m.mean[i];});return z;
}
double contrastVar(Set a,Set b,const Moments& m) {
    double v=0.;
    a.each([&](int i){a.each([&](int j){v+=m.C[i][j];});b.each([&](int j){v-=2*m.C[i][j];});});
    b.each([&](int i){b.each([&](int j){v+=m.C[i][j];});});
    return max(1.e-7,v);
}
struct JointGain {
    static double phi(double z){return .39894228040143267794*exp(-.5*z*z);}
    static double Phi(double z){return .5*erfc(-z*.7071067811865475244);}
    static double bivariate(double a,double b,double r){
        constexpr double roots[5]{-.9061798459386640,-.5384693101056831,0.,.5384693101056831,.9061798459386640};
        constexpr double weights[5]{.2369268850561891,.4786286704993665,.5688888888888889,.4786286704993665,.2369268850561891};
        const double ang=.5*asin(r),ab=a*b,aa=a*a+b*b;
        double z=0.;
        for(int i=0;i<5;++i){
            const double sn=sin(ang*(1+roots[i]));
            z+=weights[i]*exp(-.5*max(0.,aa-2*ab*sn)/(1-sn*sn));
        }
        return clamp(Phi(a)*Phi(b)+z*ang*.15915494309189533577,0.,min(Phi(a),Phi(b)));
    }
    static double quadrant(double a,double b,double r){
        const double c=sqrt(1-r*r);
        const double hb=(b-r*a)/c,ha=(a-r*b)/c;
        const double ap=phi(a);
        return max(0.,(a*b+r)*bivariate(a,b,r)+b*ap*Phi(hb)+a*phi(b)*Phi(ha)+c*ap*phi(hb));
    }
    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){
        const double r=clamp(rc,-.998,.998);
        const double ma=mt/st,mb=mc/sc;
        double v=0.;
        for(int p:{1,-1}){
            if(prior!=cert::unknown&&prior!=p||s!=cert::unknown&&s!=p||t!=cert::unknown&&t!=p)continue;
            double z=quadrant(p*ma,p*mb,r);
            if(s==p)z/=max(.01,Phi(p*ma));
            if(t==p)z/=max(.01,Phi(p*mb));
            v+=z;
        }
        return v*st*sc;
    }
};
struct Proposed{
    int a=-1,b=-1,knownX=cert::unknown,knownY=cert::unknown,cost=2;
    Set x,y;
    double value=0.,mt=0.,mc=0.,st=0.,sc=0.,corr=0.;
    int prior=cert::unknown;
};
void valueExchange(Balancer& b,Scale& scale,Book& book,Moments& model,mt19937& rng,Clock::time_point stop){
    GroupOrder orient(b.d);
    vector<Set> group(b.d);
    vector<double> m(b.d),vv(b.d);
    vector<vector<double>> adj(b.d,vector<double>(b.n));
    cert::PositiveParts pos;
    const int maxround=4*scale.queries+48;
    auto ask=[&](Set x,Set y){return scale.cmp(x.items(),y.items());};
    auto update=[&]{
        for(int g=0;g<b.d;++g){
            group[g]=Set::from(b.group[g]);m[g]=sumMean(group[g],model);
            fill(adj[g].begin(),adj[g].end(),0.);
            group[g].each([&](int i){for(int j=0;j<b.n;++j)adj[g][j]+=model.C[i][j];});
            vv[g]=0.;group[g].each([&](int i){vv[g]+=adj[g][i];});
        }
    };
    update();
    int oldUpdates=model.updates,kept=0,stale=0,pendingA=-1,pendingB=-1,lastA=-1,lastB=-1;
    for(int iteration=0;iteration<maxround&&Clock::now()<stop;++iteration){
        if(scale.queries<=0)break;
        if(oldUpdates!=model.updates||kept){
            update();kept=0;oldUpdates=model.updates;
        }
        vector<pair<int,int>> pairs;
        vector<int> rankg(b.d);iota(rankg.begin(),rankg.end(),0);
        sort(rankg.begin(),rankg.end(),[&](int a,int c){return pair{m[a],a}<pair{m[c],c};});
        auto add=[&](int a,int c){if(a>c)swap(a,c);if(a==c||a<0||c<0)return;
            if(find(pairs.begin(),pairs.end(),pair{a,c})==pairs.end())pairs.emplace_back(a,c);};
        if(pendingA>=0)add(pendingA,pendingB);
        if(lastA>=0)add(lastA,lastB);
        add(rankg.front(),rankg.back());
        if(b.d>2){add(rankg[1],rankg.back());add(rankg.front(),rankg[b.d-2]);}
        if(b.d>4)add(rankg[rng()%min<int>(4,b.d)],rankg[b.d-1-rng()%min<int>(4,b.d)]);
        for(int i=0;i<9;++i){int a=rng()%b.d,c=rng()%(b.d-1);c+=c>=a;add(a,c);}
        Proposed best;
        vector<Proposed> shortl;
        auto orderPriority=[](const Proposed& a,const Proposed& b){return a.value>b.value;};
        struct AskArm {double z=0.;int a=-1,b=-1;} orientation;
        auto search=[&](int a,int c){
            int prior=orient.infer(a,c);
            if(prior==cert::unknown){
                prior=book.infer(group[a],group[c]);
                if(prior!=cert::unknown)orient.learn(a,c,prior);
            }
            if(prior==0)return;
            double cov=0.;group[a].each([&](int i){cov+=adj[c][i];});
            const double gv=max(1.e-7,vv[a]+vv[c]-2*cov);
            const double mg=m[a]-m[c],sg=sqrt(gv);
            auto consider=[&](Set x,Set y){
                const Set A=group[a].cut(x),B=group[c].cut(y);
                if((!A&&!y)||(!B&&!x))return;
                int s=(!x||!y)?int(bool(x))-int(bool(y)):book.infer(x,y);
                if(s==0||prior!=cert::unknown&&s!=cert::unknown&&s!=prior)return;
                int t=book.infer(A,B);
                if(t==0||prior!=cert::unknown&&t!=cert::unknown&&t!=prior||s!=cert::unknown&&t!=cert::unknown&&s!=t)return;
                const int cost=(s==cert::unknown)+(t==cert::unknown);
                if(cost>scale.queries)return;
                const double mt=sumMean(x,model)-sumMean(y,model),mc=mg-mt;
                const double tv=contrastVar(x,y,model);
                double gxt=0.;
                x.each([&](int i){gxt+=adj[a][i]-adj[c][i];});
                y.each([&](int i){gxt-=adj[a][i]-adj[c][i];});
                const double cv=max(1.e-7,gv+tv-2*gxt);
                double gain=0.;
                for(int p:{1,-1})if(prior==cert::unknown||prior==p)
                    gain+=pos.get(mt,sqrt(tv),s,p)*pos.get(mc,sqrt(cv),t,p);
                double v=cost?gain/cost:1.e6+gain;
                if(a==pendingA&&c==pendingB)v*=1.05;
                if(v>best.value)best={a,c,s,t,cost,x,y,v,mt,mc,sqrt(tv),sqrt(cv),0.,prior};
                if(cost>0&&v>0.){
                    constexpr int bound=44;
                    if(int(shortl.size())<bound||v>shortl.front().value){
                        if(int(shortl.size())==bound){pop_heap(shortl.begin(),shortl.end(),orderPriority);shortl.pop_back();}
                        shortl.push_back({a,c,s,t,cost,x,y,v,mt,mc,sqrt(tv),sqrt(cv),(gxt-tv)/sqrt(tv*cv),prior});
                        push_heap(shortl.begin(),shortl.end(),orderPriority);
                    }
                }
            };
            for(int x:b.group[a]){
                consider(Set::one(x),{});
                for(int y:b.group[c])consider(Set::one(x),Set::one(y));
            }
            for(int y:b.group[c])consider({},Set::one(y));
            const auto& A=b.group[a];const auto& B=b.group[c];
            for(int k=0;k<46;++k){
                int nx=1+(k&1),ny=1+(k%3==0);
                if(k%5==0)ny=0;
                if(nx>int(A.size())||ny>int(B.size()))continue;
                auto sample=[&](const vector<int>& v,int t){
                    if(!t)return Set{};
                    int i=rng()%v.size();Set z=Set::one(v[i]);
                    if(t==2){int j=rng()%(v.size()-1);j+=j>=i;z.add(v[j]);}return z;
                };
                consider(sample(A,nx),sample(B,ny));
            }
            if(prior==cert::unknown&&pendingA<0&&scale.queries>=2){
                const double uncertainty=exp(-.25*(mg/sg)*(mg/sg));
                const double zz=sg*sg*uncertainty;
                if(zz>orientation.z)orientation={zz,a,c};
            }
        };
        for(auto [a,c]:pairs)search(a,c);
        if(!shortl.empty()&&best.cost>0){
            best={};
            while(!shortl.empty()){
                pop_heap(shortl.begin(),shortl.end(),orderPriority);
                auto p=shortl.back();shortl.pop_back();
                const double gain=JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);
                const double v=gain/p.cost;
                p.value=.75*v+.25*p.value;
                if(p.value>best.value)best=p;
            }
        }
        if(orientation.a>=0&&pendingA<0&&best.cost>0){
            const int a=orientation.a,c=orientation.b;
            const int g=ask(group[a],group[c]);orient.learn(a,c,g);
            if(g)pendingA=a,pendingB=c;
            continue;
        }
        if(best.a<0){
            pendingA=pendingB=-1;
            if(++stale>=8)break;
            continue;
        }
        stale=0;
        auto [a,c,s,t,cost,x,y,v,mt,mc,st,sc,cor,pdir]=best;
        const Set A=group[a].cut(x),B=group[c].cut(y);
        const int used0=scale.queries;
        if(s==cert::unknown)s=ask(x,y);
        if(!s){pendingA=pendingB=-1;continue;}
        if(t==cert::unknown)t=ask(A,B);
        pendingA=pendingB=-1;
        if(!t||s!=t)continue;
        const int h=s>0?a:c,l=s>0?c:a;
        orient.learn(h,l,1);orient.inside(h,l);
        const int nused=used0-scale.queries;
        assert(nused>=0&&nused<=2);
        ++cert::stats.commits[nused];
        cert::trace(a,c,x,y);
        kept=1;
        x.each([&](int i){b.where[i]=c;});y.each([&](int i){b.where[i]=a;});
        b.group[a]=(A|y).items();b.group[c]=(B|x).items();
        ++b.version[a];++b.version[c];
        lastA=a;lastB=c;
    }
    for(int g=0;g<b.d;++g)b.load[g]=sumMean(Set::from(b.group[g]),model);
}
} // namespace forest025
