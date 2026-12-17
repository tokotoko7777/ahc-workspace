namespace dense30 {
using factor30::Graph;
using factor30::Mask;
using factor30::Limits;
struct Profile {
    int volume=1,dims=0,reason=0,max_live=0;
    uint64_t work=0,proposals=0,edges=0;
    size_t layers=0;
};
struct Answer {
    double count=0.;
    Mask possible,certain;
    vector<vector<double>> mass;
    Profile work;
    bool complete=false,exact_certain=false;
};
struct Budget {
    Profile state;
    Limits limit;
    bool go=true;
    bool step(unsigned k=1){
        state.work+=k;
        if(state.work>limit.work||((state.work&63)<k&&Clock::now()>=limit.until))go=false;
        return go;
    }
};
template<bool ExactCertain=false> static Answer solve(const Graph& g,Limits l) {
    const int m=g.variables(),n=g.c.size();
    Budget b{{},l,true};
    auto abort=[&](int cause){
        Answer a;a.work=b.state;a.work.reason=cause;
        return a;
    };
    vector<int> width(n,0),id(n,-1),mult;
    vector<char> invert(n);
    __uint128_t pad=0,guard=0;
    for(int j=0;j<n;++j){
        const auto& f=g.c[j];
        const int d=f.adj.size();
        if(f.target<0||f.target>d){
            Answer a;a.complete=true;a.exact_certain=true;a.mass.resize(m);
            for(int i=0;i<m;++i)a.mass[i].resize(g.v[i].atoms.size());
            return a;
        }
        invert[j]=f.target*2>d;
        const int c=invert[j]?d-f.target:f.target;
        if(!c)continue;
        if(b.state.dims>=18||b.state.volume>int(l.cut)/(c+1))return abort(2);
        const int k=b.state.dims++;
        id[j]=k;width[j]=c;
        mult.push_back(b.state.volume);b.state.volume*=c+1;
        guard|=__uint128_t(64)<<(7*k);pad|=__uint128_t(63-c)<<(7*k);
    }
    const int D=b.state.volume,goal=D-1;
    struct Move{int atom,delta;double count;__uint128_t v;};
    vector<vector<Move>> moves(m);
    vector<vector<int>> state_digit(n);
    vector<__uint128_t> digits(D);
    for(int j=0;j<n;++j)if(id[j]>=0){
        if(!b.step(D/4+1))return abort(1);
        const int index=id[j],c=width[j],f=mult[index];
        state_digit[j].resize(D);
        for(int q=0;q<D;++q){
            const int d=(q/f)%(c+1);state_digit[j][q]=d;
            digits[q]|=__uint128_t(d)<<(7*index);
        }
    }
    for(int i=0;i<m;++i){
        for(int j=0;j<int(g.v[i].atoms.size());++j){
            const auto& a=g.v[i].atoms[j];
            Move z{j,0,a.v.count,0};bool ok=true;
            for(int ei:g.v[i].adj){
                const int k=g.e[ei].c;
                if(int(a.key[k])==invert[k])continue;
                if(id[k]<0){ok=false;break;}
                z.delta+=mult[id[k]];
                z.v|=__uint128_t(1)<<(7*id[k]);
            }
            if(ok)moves[i].push_back(z);
            if(!b.step(g.v[i].adj.size()+1))return abort(1);
        }
    }
    vector<int> order(m);iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int i,int j){
        return pair{moves[i].size(),i}<pair{moves[j].size(),j};
    });
    // Bounds of future per-variable contributions. Values are independent
    // interval bounds, not pruning by probability.
    vector<vector<char>> eligible(m+1,vector<char>(D,1));
    vector<int> lower(n),upper(n);
    for(int at=m;at>=0;--at){
        if(at<m){
            const int f=order[at];const auto& v=moves[f];
            if(v.empty())fill(eligible[at].begin(),eligible[at].end(),0);
            for(int e:g.v[f].adj){
                const int k=g.e[e].c;
                if(id[k]<0)continue;
                int lo=1,hi=0;
                for(const auto& z:v){const int x=(z.v>>(7*id[k]))&1;lo=min(lo,x);hi=max(hi,x);}
                lower[k]+=lo;upper[k]+=hi;
            }
        }
        for(int k=0;k<n;++k)if(id[k]>=0){
            const int a=width[k]-upper[k],z=width[k]-lower[k];
            if(a<=0&&z>=width[k])continue;
            if(!b.step(D/4+1))return abort(1);
            for(int q=0;q<D;++q)if(state_digit[k][q]<a||state_digit[k][q]>z)eligible[at][q]=0;
        }
        if(!b.step(b.state.dims+1))return abort(1);
    }
    vector<vector<double>> forward(m+1,vector<double>(D));
    vector<vector<int>> states(m+1);
    vector<Mask> poss,sure,nextPoss,nextSure;
    if constexpr(ExactCertain)poss.resize(D),sure.resize(D),nextPoss.resize(D),nextSure.resize(D);
    if(eligible[0][0])forward[0][0]=1.,states[0].push_back(0);
    for(int i=0;i<m;++i){
        const int f=order[i];
        auto& F=forward[i+1];auto& S=states[i+1];
        const auto& options=moves[f];
        b.state.proposals+=states[i].size()*options.size();
        for(int u:states[i]){
            const double p=forward[i][u];const auto h=digits[u]+pad;
            if(!b.step(options.size()+1))return abort(1);
            for(const auto& x:options)if(!((h+x.v)&guard)){
                const int v=u+x.delta;
                if(!eligible[i+1][v])continue;
                ++b.state.edges;
                if constexpr(ExactCertain) {
                    const auto& a=g.v[f].atoms[x.atom].v;
                    const Mask P=poss[u]|a.possible,A=sure[u]|a.certain;
                    if(!F[v])nextPoss[v]=P,nextSure[v]=A;
                    else nextPoss[v]|=P,nextSure[v]&=A;
                }
                if(!F[v])S.push_back(v);
                F[v]+=p*x.count;
            }
        }
        b.state.layers+=S.size();b.state.max_live=max(b.state.max_live,int(S.size()));
        if constexpr(ExactCertain){poss.swap(nextPoss);sure.swap(nextSure);}
    }
    Answer a;
    a.mass.resize(m);
    for(int j=0;j<m;++j)a.mass[j].resize(g.v[j].atoms.size());
    a.count=forward[m][goal];
    a.complete=true;a.exact_certain=ExactCertain;
    if(!a.count){a.work=b.state;return a;}
    vector<double> future(D),old(D);
    future[goal]=1.;
    for(int i=m;i--;){
        const int f=order[i];
        const auto& options=moves[f];
        fill(old.begin(),old.end(),0.);
        for(int u:states[i]){
            const double p=forward[i][u];const auto h=digits[u]+pad;
            if(!b.step(options.size()+1))return abort(1);
            for(const auto& z:options)if(!((h+z.v)&guard)){
                const double v=future[u+z.delta];
                if(v){
                    const double c=v*z.count;
                    old[u]+=c;a.mass[f][z.atom]+=p*c;
                }
            }
        }
        future.swap(old);
    }
    if constexpr(ExactCertain){a.possible=poss[goal];a.certain=sure[goal];}
    else {
        // Exact existential support from viable atoms. For universal support,
        // a cell forced by one field is a safe lower bound. Correlated
        // multi-field certainty is deliberately not asserted here.
        for(int i=0;i<m;++i){
            Mask sure;sure.set();bool any=false;
            for(int j=0;j<int(g.v[i].atoms.size());++j)if(a.mass[i][j]>0){
                const auto& z=g.v[i].atoms[j].v;
                a.possible|=z.possible;sure&=z.certain;any=true;
            }
            assert(any);a.certain|=sure;
        }
    }
    a.work=b.state;
    return a;
}
}
