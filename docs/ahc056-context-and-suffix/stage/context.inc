// AHC056: keep one observed trajectory. The symbol in an input key is local
// to its original rule rather than a global old colour/state name.
namespace context56 {
struct Turn { int v=0,c=0,q=0,d=0; auto operator<=>(const Turn&) const=default; };
struct Trace { vector<Turn> step; bool ok=false; };
static Trace capture(const Problem& p,const Program& x) {
    Trace out;
    if(x.C<=0||x.Q<=0||x.C>p.t||x.Q>p.t||x.initial.size()!=p.adj.size()||x.rules.size()>size_t(p.t))return out;
    vector<int> key(size_t(x.C)*x.Q,-1), color=x.initial;
    vector<array<int,5>> adj(p.adj.size());
    for(int v=0;v<int(adj.size());++v){
        adj[v].fill(v);
        for(int u:p.adj[v]){const int h=u-v,d=h==-p.n?0:h==p.n?1:h==-1?2:3;adj[v][d]=u;}
    }
    const auto valid=[](int i,int n){return 0<=i&&i<n;};
    for(int c:color)if(!valid(c,x.C))return out;
    for(int i=0;i<int(x.rules.size());++i){
        const auto r=x.rules[i];
        if(!valid(r.c,x.C)||!valid(r.q,x.Q)||!valid(r.a,x.C)||!valid(r.s,x.Q)||!valid(r.d,5))return out;
        int& j=key[r.c*x.Q+r.q]; if(j>=0)return out; j=i;
    }
    int v=p.stops[0],q=0,s=1;
    while(s<p.k&&int(out.step.size())<p.t){
        const int c=color[v],i=key[c*x.Q+q];
        if(i<0)return out;
        const auto r=x.rules[i];
        out.step.push_back({v,c,q,r.d});
        color[v]=r.a;q=r.s;v=adj[v][r.d];
        if(v==p.stops[s])++s;
    }
    out.ok=s==p.k;
    return out;
}
static bool same(const Trace& a,const Trace& b,bool state_axis) {
    if(!a.ok||!b.ok||a.step.size()!=b.step.size())return false;
    for(size_t i=0;i<a.step.size();++i){
        const auto x=a.step[i],y=b.step[i];
        if(x.v!=y.v||x.d!=y.d||(state_axis?x.c!=y.c:x.q!=y.q))return false;
    }
    return true;
}
struct Sig { int dir=-1, imm=-1, sym=-1; auto operator<=>(const Sig&) const=default; };
struct Model {
    int cols=0,palette=0;bool state_axis=false;
    vector<int> col,oldSym,tok,next;
    vector<Sig> signature;
    vector<pair<int,int>> must;
    Model()=default;
    Model(const Problem& p,const Program& x,const Trace& tr,bool axis):
        cols(axis?x.C:x.Q),palette(axis?x.Q:x.C),state_axis(axis) {
        const int n=tr.step.size();
        tok.resize(n);next.assign(n,-1);
        vector<int> key(size_t(x.C)*x.Q,-1),last(p.adj.size(),-1);
        for(int i=n;i--;){next[i]=last[tr.step[i].v];last[tr.step[i].v]=i;}
        for(int i=0;i<n;++i){
            const auto t=tr.step[i];
            int& id=key[t.c*x.Q+t.q];
            if(id<0){
                id=col.size();col.push_back(axis?t.c:t.q);oldSym.push_back(axis?t.q:t.c);
                signature.push_back({t.d,-1,-1});
            }
            tok[i]=id;
        }
        for(int i=0;i<n;++i){
            const int id=tok[i],j=next[i],k=i+1<n?i+1:-1;
            const int imm=axis?(j<0?-1:tr.step[j].c):(k<0?-1:tr.step[k].q);
            const int dst=axis?k:j;
            auto& s=signature[id];
            assert(s.dir==tr.step[i].d);
            if(imm>=0){assert(s.imm<0||s.imm==imm);s.imm=imm;}
            if(dst>=0){
                if(s.sym<0)s.sym=tok[dst];
                else if(s.sym!=tok[dst])must.emplace_back(s.sym,tok[dst]);
            }
        }
        for(auto [a,b]:must)assert(oldSym[a]==oldSym[b]);
    }
};
struct Counts {
    int64_t tests=0,fails=0,unions=0,retained=0,forced=0,slots=0,graphs=0,colorings=0,verify=0;
};
static bool compatible(Sig a,Sig b) {
    return a.dir==b.dir&&(a.imm<0||b.imm<0||a.imm==b.imm);
}
struct Closure {
    const Model* m;
    int n,cols,w;
    vector<int> par,sz,load;
    vector<Sig> tab;
    vector<uint64_t> active;
    struct Change{int type,at,val;Sig prev;};
    vector<Change> undo;
    vector<pair<int,int>> queue;
    Counts* info;
    explicit Closure(const Model& m,Counts& c):m(&m),n(m.col.size()),cols(m.cols),w((cols+63)/64),
        par(n),sz(n,1),load(cols),tab(size_t(n)*cols),active(size_t(n)*w),info(&c) {
        iota(par.begin(),par.end(),0);
        for(int j=0;j<n;++j){
            const int k=m.col[j];tab[j*cols+k]=m.signature[j];++load[k];
            active[j*w+k/64]|=1ULL<<(k%64);
        }
        for(auto [a,b]:m.must){const bool ok=unite(a,b);assert(ok);}
        undo.clear();
    }
    int find(int x) const {while(par[x]!=x)x=par[x];return x;}
    Sig at(int r,int c) const {return tab[r*cols+c];}
    template<class F> bool each(int r,F f) const {
        for(int z=0;z<w;++z)for(uint64_t b=active[r*w+z];b;b&=b-1){
            const int k=z*64+countr_zero(b);
            if(!f(k))return false;
        }
        return true;
    }
    size_t checkpoint() const { return undo.size(); }
    void restore(size_t mark) {
        while(undo.size()>mark){
            const auto x=undo.back();undo.pop_back();
            if(x.type==0)par[x.at]=x.val;
            else if(x.type==1)sz[x.at]=x.val;
            else if(x.type==2)load[x.at]=x.val;
            else {
                tab[x.at]=x.prev;
                if(x.prev.dir<0){
                    const int r=x.at/cols,k=x.at%cols;
                    active[r*w+k/64]&=~(1ULL<<(k%64));
                }
            }
        }
    }
    void commit(){undo.clear();}
    bool unite(int a,int b) {
        const auto mark=checkpoint();
        queue.clear();queue.emplace_back(a,b);
        int changed=0;
        for(size_t i=0;i<queue.size();++i){
            int u=find(queue[i].first),v=find(queue[i].second);
            if(u==v)continue;
            if(sz[u]<sz[v])swap(u,v);
            const bool ok=each(v,[&](int k){
                ++info->slots;
                const Sig x=at(u,k),y=at(v,k);
                if(x.dir>=0&&!compatible(x,y))return false;
                if(x.dir>=0&&x.sym>=0&&y.sym>=0)queue.emplace_back(x.sym,y.sym);
                if(x.dir>=0){undo.push_back({2,k,load[k],{}});--load[k];}
                if(x.dir<0||(x.imm<0&&y.imm>=0)||(x.sym<0&&y.sym>=0)){
                    const int at=u*cols+k;
                    undo.push_back({3,at,0,x});
                    tab[at]=x.dir<0?y:Sig{x.dir,max(x.imm,y.imm),x.sym>=0?x.sym:y.sym};
                    if(x.dir<0)active[u*w+k/64]|=1ULL<<(k%64);
                }
                return true;
            });
            if(!ok){restore(mark);return false;}
            undo.push_back({0,v,par[v],{}});par[v]=u;
            undo.push_back({1,u,sz[u],{}});sz[u]+=sz[v];
            ++info->unions;++changed;
        }
        info->forced+=max(0,changed-1);
        return true;
    }
    int lower() const {return load.empty()?0:*max_element(load.begin(),load.end());}
};
struct Clash {
    vector<int> root,from;
    vector<vector<int>> clique,edge;
    explicit Clash(const Closure& a):from(a.n,-1),clique(a.cols) {
        for(int r=0;r<a.n;++r)if(a.par[r]==r){
            const int z=root.size();
            from[r]=z;root.push_back(r);
            a.each(r,[&](int k){clique[k].push_back(z);return true;});
        }
        edge.resize(root.size());
        for(int k=0;k<a.cols;++k){
            assert(int(clique[k].size())==a.load[k]);
            for(int u:clique[k])for(int v:clique[k])if(u!=v)edge[u].push_back(v);
        }
        for(auto& a:edge){sort(a.begin(),a.end());a.erase(unique(a.begin(),a.end()),a.end());}
    }
};
static uint64_t mix(uint64_t z) {
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);
}
static vector<int> color_fast(const Closure& a,const Clash& g,int lim,int order,Clock::time_point until) {
    const int n=g.root.size(),w=(lim+63)/64;
    if(a.lower()>lim||lim<=0)return {};
    vector<int> label(n,-1),sat(n,0);
    vector<uint64_t> forb(size_t(n)*w);
    vector<int> tie(n);
    for(int i=0;i<n;++i)tie[i]=int(mix(i+uint64_t(order+1)*987654323ULL)&0xFFFF);
    using Priority=tuple<int,int,int,int>;
    priority_queue<Priority> pq;
    auto push=[&](int x){pq.emplace(sat[x],g.edge[x].size(),tie[x],x);};
    auto place=[&](int x,int k){
        label[x]=k;
        for(int y:g.edge[x])if(label[y]<0){
            auto& b=forb[y*w+k/64];const uint64_t f=1ULL<<(k%64);
            if(!(b&f)){b|=f;++sat[y];push(y);}
        }
    };
    const int q=int(max_element(a.load.begin(),a.load.end())-a.load.begin());
    auto cl=g.clique[q];
    if(order)sort(cl.begin(),cl.end(),[&](int i,int j){return tie[i]>tie[j];});
    for(int i=0;i<int(cl.size());++i)place(cl[i],i);
    for(int i=0;i<n;++i)if(label[i]<0)push(i);
    int filled=cl.size();
    while(filled<n){
        if((filled&63)==0&&Clock::now()>=until)return {};
        assert(!pq.empty());
        const auto [s,deg,t,x]=pq.top();pq.pop();
        if(label[x]>=0||s!=sat[x])continue;
        if(s>=lim)return {};
        int k=-1;
        for(int z=0;z<w;++z)if(~forb[x*w+z]){
            k=z*64+countr_zero(~forb[x*w+z]);break;
        }
        if(k<0||k>=lim)return {};
        place(x,k);++filled;
    }
    for(int x=0;x<n;++x)for(int y:g.edge[x])assert(label[x]!=label[y]);
    vector<int> out(a.n);
    for(int i=0;i<a.n;++i)out[i]=label[g.from[a.find(i)]];
    return out;
}
static Program emit(const Problem& p,const Program& old,const Model& m,const Trace& t,
                    vector<int> label) {
    Program out;
    if(label.empty()||t.step.empty())return {INT_MAX/4,INT_MAX/4,{},{}};
    const int lim=*max_element(label.begin(),label.end())+1;
    if(m.state_axis){
        out.C=old.C;out.Q=lim;
        const int st=label[m.tok[0]];
        for(auto& x:label)if(x==0||x==st)x=st-x;
    } else {
        out.C=lim;out.Q=old.Q;
    }
    out.initial.assign(p.adj.size(),-1);
    const int n=t.step.size();
    vector<array<int,2>> keys(n);
    vector<int> seen(size_t(out.C)*out.Q,-1);
    for(int i=0;i<n;++i)
        keys[i]=m.state_axis?array{t.step[i].c,label[m.tok[i]]}:array{label[m.tok[i]],t.step[i].q};
    for(int i=0;i<n;++i){
        const auto u=t.step[i];const auto [c,q]=keys[i];
        const int j=m.next[i],a=j<0?-1:keys[j][0],s=i+1>=n?-1:keys[i+1][1];
        if(out.initial[u.v]<0)out.initial[u.v]=c;
        int& z=seen[c*out.Q+q];
        if(z<0){z=out.rules.size();out.rules.push_back({c,q,a,s,u.d});}
        else {
            auto& r=out.rules[z];
            if(r.d!=u.d||(a>=0&&r.a>=0&&r.a!=a)||(s>=0&&r.s>=0&&r.s!=s))
                return {INT_MAX/4,INT_MAX/4,{},{}};
            r.a=max(r.a,a);r.s=max(r.s,s);
        }
    }
    for(int& c:out.initial)c=max(0,c);
    for(auto& r:out.rules){r.a=max(0,r.a);r.s=max(0,r.s);}
    return out;
}
static int static_lower(const Model& m) {
    vector<vector<pair<int,int>>> pairs(m.cols);
    for(int i=0;i<int(m.col.size());++i)pairs[m.col[i]].emplace_back(m.signature[i].dir,m.signature[i].imm);
    int out=0;
    for(auto& row:pairs){
        sort(row.begin(),row.end());row.erase(unique(row.begin(),row.end()),row.end());
        int ct=0,last=-1,concrete=0;
        for(auto [d,v]:row){
            if(d!=last){
                if(last>=0)ct+=max(1,concrete);
                last=d;concrete=0;
            }
            concrete+=v>=0;
        }
        if(last>=0)ct+=max(1,concrete);
        out=max(out,ct);
    }
    return out;
}
struct SearchInfo {
    Counts count;
    int lo=0,raw=0,must_max=0,tokens=0,mandatory=0,stalls=0,cheapest=0;
};
static Program search(const Problem& p,const Program& orig,bool axis,bool no_merge,int budget,int restarts,
                      SearchInfo& u,Clock::time_point until) {
    const Trace t=capture(p,orig);
    if(!t.ok||t.step.empty())return orig;
    Model m(p,orig,t,axis);
    u.lo=static_lower(m);
    u.tokens=m.col.size();u.mandatory=m.must.size();
    Closure first(m,u.count);
    int total=accumulate(first.load.begin(),first.load.end(),0);
    u.raw=total;u.must_max=first.lower();u.cheapest=m.palette;
    Program best=orig;
    auto check=[&](const Closure& a,int target,int seed) {
        if(a.lower()>target||Clock::now()>=until)return false;
        ++u.count.graphs;
        Clash g(a);
        for(int j=0;j<4&&Clock::now()<until;++j){
            ++u.count.colorings;
            auto colors=color_fast(a,g,target,seed*4+j,until);
            if(colors.empty())continue;
            auto ans=emit(p,orig,m,t,move(colors));
            if(ans.cost()>=best.cost())return false;
            ++u.count.verify;
            if(!same(t,capture(p,ans),axis))return false;
            best=move(ans);u.cheapest=axis?best.Q:best.C;
            return true;
        }
        return false;
    };
    if(m.palette<=u.lo)return orig;
    for(int order=0;order<restarts&&Clock::now()<until;++order){
        if(u.cheapest<=u.lo)break;
        auto a=first;
        unordered_set<uint64_t> rejected;
        rejected.reserve(min(20000,budget+1));
        int stage=0;
        const int limit=(budget+restarts-1)/restarts;
        int attempts=0,lastGraph=-99,lastGoal=-1;
        bool extra=false;
        while(Clock::now()<until){
            const int goal=u.cheapest-1,pressure=a.lower();
            if(goal<u.lo)break;
            if(pressure<=goal&&(stage!=lastGraph||goal!=lastGoal)){
                lastGraph=stage;lastGoal=goal;
                if(check(a,goal,order))continue;
                if(no_merge)break;
                extra=true;
            }
            if(no_merge||attempts>=limit)break;
            extra=pressure<=goal;
            struct Pair{int weight,i,j;};
            vector<Pair> pairs;
            for(int q=0;q<m.cols;++q){
                if(extra?(a.load[q]+2<pressure):(a.load[q]!=pressure))continue;
                vector<int> roots;
                for(int i=0;i<a.n;++i)if(a.par[i]==i&&a.at(i,q).dir>=0)roots.push_back(i);
                for(int x=0;x<int(roots.size());++x)for(int y=0;y<x;++y){
                    const int i=roots[x],j=roots[y];
                    if(rejected.contains((uint64_t(i)<<32)|uint32_t(j)))continue;
                    const auto l=a.at(i,q),r=a.at(j,q);
                    if(!compatible(l,r))continue;
                    const bool force=l.sym>=0&&r.sym>=0&&a.find(l.sym)!=a.find(r.sym);
                    const int noise=mix(uint64_t(i)*710621ULL+j+uint64_t(order)*96507ULL)&127;
                    int grade=0;
                    if(order%4==0)grade=force*300-(a.sz[i]+a.sz[j])*2;
                    if(order%4==1)grade=force*100+(a.sz[i]+a.sz[j])*3;
                    if(order%4==2)grade=-force*180-(a.sz[i]+a.sz[j])*2;
                    pairs.push_back({grade+noise,i,j});
                }
            }
            if(pairs.empty()){++u.stalls;break;}
            sort(pairs.begin(),pairs.end(),[](Pair a,Pair b){return tie(a.weight,a.i,a.j)<tie(b.weight,b.i,b.j);});
            bool ok=false;
            for(auto [w,i,j]:pairs){
                if(attempts>=limit||Clock::now()>=until)break;
                uint64_t key=(uint64_t(i)<<32)|uint32_t(j);
                if(!rejected.insert(key).second)continue;
                ++attempts;++u.count.tests;
                if(a.unite(i,j)){++u.count.retained;a.commit();++stage;ok=true;break;}
                ++u.count.fails;
            }
            if(!ok){++u.stalls;break;}
        }
    }
    return best;
}
} // namespace context56
