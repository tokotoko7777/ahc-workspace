// Exact incumbent suffix, bounded recompilation of the remaining prefix.
namespace anchor56 {
struct Built { Program code; int start=-1,failAt=-1,failedRows=0; };
struct Tab {
    int C,Q;
    vector<Rule> r;
    vector<int> loc,load,nextC;
    vector<vector<int>> any,wc;
    array<vector<int>,4> ws;
    unordered_map<uint64_t,vector<int>> exact;
    Tab(int c,int q,int n):C(c),Q(q),loc(size_t(c)*q,-1),load(q),nextC(q),any(q*4),wc(q*4) {
        r.reserve(min(c*q,n));exact.reserve(min(c*q,n));
    }
    static uint64_t key(int c,int s,int d,int q){return(uint64_t(c)*q+s)*4+d;}
    void index(int id) {
        const auto u=r[id];
        if(u.s<0)ws[u.d].push_back(id);
        else {
            any[u.s*4+u.d].push_back(id);
            if(u.a<0)wc[u.s*4+u.d].push_back(id);
            else exact[key(u.a,u.s,u.d,Q)].push_back(id);
        }
    }
    int insert(Rule x){
        assert(x.c>=0&&x.c<C&&x.q>=0&&x.q<Q&&x.d>=0&&x.d<4);
        int& k=loc[x.q*C+x.c];assert(k<0);
        k=r.size();r.push_back(x);++load[x.q];
        while(nextC[x.q]<C&&loc[x.q*C+nextC[x.q]]>=0)++nextC[x.q];
        index(k);
        return k;
    }
    void bind(int id,int a,int s) {
        auto& u=r[id];
        assert(a<0||u.a<0||a==u.a);assert(s<0||u.s<0||s==u.s);
        const int b=max(a,u.a),k=max(s,u.s);
        if(u.a==b&&u.s==k)return;
        const int oldS=u.s;u.a=b;u.s=k;
        if(u.s<0)return;
        if(oldS<0){index(id);return;}
        assert(u.a>=0);
        exact[key(u.a,u.s,u.d,Q)].push_back(id);
    }
    template<class F> void visit(int a,int s,int d,int limit,F take) const {
        assert(s>=0);
        auto walk=[&](const vector<int>& v,int kind){
            for(int z=int(v.size());z--&&limit>0;){
                const int id=v[z];
                const auto x=r[id];
                if(kind==1&&x.a>=0)continue;
                if(kind==2&&x.s>=0)continue;
                if(a>=0&&x.a>=0&&a!=x.a)continue;
                --limit;take(id);
            }
        };
        if(a<0)walk(any[s*4+d],0);
        else {
            const auto j=exact.find(key(a,s,d,Q));
            if(j!=exact.end())walk(j->second,0);
            if(limit)walk(wc[s*4+d],1);
        }
        if(limit)walk(ws[d],2);
    }
    bool exists(int a,int s,int d) const {
        bool e=false;visit(a,s,d,1,[&](int){e=true;});return e;
    }
};
static Built construct(const Problem& p,const context56::Trace& old,int capC,int capQ,int seam,
                       int variation,Clock::time_point until) {
    const int n=old.step.size();
    constexpr int BAD=INT_MAX/4;
    Built out{{BAD,BAD,{},{}},-1,-1,0};
    if(capC<1||capQ<1||seam<0||seam>n||!old.ok)return out;
    Tab tab(capC,capQ,n);
    vector<int> need(p.adj.size(),-1);
    int ns=-1;
    auto fail=[&](int i){
        out.failAt=i;out.failedRows=tab.r.size();return out;
    };
    // Closed under minimum-sufficient read constraints: actual paint last
    // observed before no later visit is irrelevant. Same for final next Q.
    for(int i=n-1;i>=seam;--i){
        if((i&127)==0&&Clock::now()>=until)return fail(i);
        const auto t=old.step[i];
        if(t.c>=capC||t.q>=capQ||t.d>=4)return fail(i);
        const int u=need[t.v];
        const int id=tab.loc[t.q*capC+t.c];
        if(id<0)tab.insert({t.c,t.q,u,ns,t.d});
        else {
            assert(tab.r[id].d==t.d);
            tab.bind(id,u,ns);
        }
        need[t.v]=t.c;ns=t.q;
    }
    auto score=[&](int i,int q,int c) {
        if(i<=0)return 0;
        const auto now=old.step[i],prev=old.step[i-1];
        const int a=prev.v==now.v?c:need[prev.v];
        const bool first=tab.exists(a,q,prev.d);
        int second=0;
        if(first&&i>1){
            const auto prev2=old.step[i-2];
            tab.visit(a,q,prev.d,3,[&](int j){
                const auto r=tab.r[j];
                const int b=prev2.v==prev.v?r.c:prev2.v==now.v?c:need[prev2.v];
                second=max(second,int(tab.exists(b,r.q,prev2.d)));
            });
        }
        return 12*int(first)+5*second;
    };
    for(int i=seam-1;i>=0;--i){
        if((i&63)==0&&Clock::now()>=until)return fail(i);
        const auto z=old.step[i];
        const int a=need[z.v],d=z.d;
        if(d>=4)return fail(i);
        int id=-1,best=INT_MIN;
        auto preference=[&](int q,int c){
            const int prior=(q==z.q)*2+(c==z.c);
            if(variation%4==0)return prior;
            if(variation%4==1)return 6*prior;
            if(variation%4==2)return prior+int(context56::mix(i+q*131+c*333)|1)%3;
            return 3*prior;
        };
        if(ns>=0)tab.visit(a,ns,d,22,[&](int j){
            const auto r=tab.r[j];
            const int value=2*score(i,r.q,r.c)+preference(r.q,r.c)-(r.a<0);
            if(value>best){best=value;id=j;}
        });
        if(id<0) {
            int q=-1;
            for(int k=0;k<capQ;++k){
                const int c=tab.nextC[k];
                if(c>=capC)continue;
                const int pen=variation%4==3?8:5;
                const int value=2*score(i,k,c)-pen*tab.load[k]+preference(k,c);
                if(value>best){best=value;q=k;}
            }
            if(q<0)return fail(i);
            id=tab.insert({tab.nextC[q],q,a,ns,d});
        } else {tab.bind(id,a,ns);}
        need[z.v]=tab.r[id].c;ns=tab.r[id].q;
    }
    assert(ns>=0);
    const auto rename=[&](int q){return q==ns?0:q==0?ns:q;};
    int used=1;
    for(auto& r:tab.r){
        used=max(used,r.c+1);
        r.a=max(0,r.a);
        r.q=rename(r.q);r.s=rename(max(0,r.s));
    }
    for(int& x:need)x=max(0,x);
    out.code={used,capQ,move(need),move(tab.r)};out.start=ns;return out;
}
static bool verify(const Problem& p,const context56::Trace& orig,const Built& b,int seam,bool preserve=true) {
    if(b.start<0)return false;
    const auto fin=context56::capture(p,b.code);
    if(!fin.ok||fin.step.size()!=orig.step.size())return false;
    const auto inv=[&](int q){return q==b.start?0:q==0?b.start:q;};
    for(int i=0;i<int(fin.step.size());++i){
        const auto a=orig.step[i],z=fin.step[i];
        if(a.v!=z.v||a.d!=z.d||(preserve&&i>=seam&&(a.c!=z.c||a.q!=inv(z.q))))return false;
    }
    return true;
}
} // namespace anchor56
