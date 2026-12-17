namespace factor30 {
using Mask=terminal::Mask;
struct Value { double count=0.; Mask possible{},certain{}; };
static Value unity(){ return {1.,{}, {}}; }
static void plus(Value& a,const Value& b){
    if(!b.count)return;
    if(!a.count){a=b;return;}
    a.count+=b.count;a.possible|=b.possible;a.certain&=b.certain;
}
static Value times(const Value& a,const Value& b) {
    if(!a.count||!b.count)return {};
    return {a.count*b.count,a.possible|b.possible,a.certain|b.certain};
}
struct Atom {
    Mask key;
    vector<int> site;
    Value v;
};
struct Vertex {
    int field=-1;
    vector<Atom> atoms;
    vector<int> adj;
};
struct Constraint {
    int cell=-1,target=0;
    vector<int> adj;
};
struct Edge { int v,c; };
struct Graph {
    vector<Vertex> v;
    vector<Constraint> c;
    vector<Edge> e;
    int variables()const{return v.size();}
    int nodes()const{return v.size()+c.size();}
    int endpoint(int edge,bool factor)const {return factor?variables()+e[edge].c:e[edge].v;}
    const vector<int>& adj(int node)const{return node<variables()?v[node].adj:c[node-variables()].adj;}
    int other(int node,int edge)const{return endpoint(edge,node<variables());}
    void join(int a,int b) {
        const int j=e.size();
        v[a].adj.push_back(j);c[b].adj.push_back(j);e.push_back({a,b});
    }
};
static Graph make(const Solver& s,const terminal::Component& x) {
    Graph g;g.v.resize(x.var.size());g.c.resize(x.cons.size());
    for(int j=0;j<int(g.c.size());++j){
        g.c[j].cell=x.cons[j].cell;g.c[j].target=x.cons[j].remaining;
    }
    for(int i=0;i<int(g.v.size());++i){
        auto& f=g.v[i];f.field=x.var[i];
        Mask over;
        for(int j=0;j<int(g.c.size());++j)if((x.cons[j].variables>>f.field)&1){
            g.join(i,j);over.set(j);
        }
        unordered_map<Mask,int> keys;
        const auto& z=s.shapes[f.field];
        for(int l=0;l<int(z.pos.size());++l)if(z.pos[l].active){
            Mask k;
            for(int ei:f.adj)if(z.pos[l].mask[g.c[g.e[ei].c].cell])k.set(g.e[ei].c);
            const auto [at,added]=keys.try_emplace(k,f.atoms.size());
            if(added)f.atoms.push_back({k,{l},{1.,z.pos[l].mask,z.pos[l].mask}});
            else {auto& a=f.atoms[at->second];a.site.push_back(l);plus(a.v,{1.,z.pos[l].mask,z.pos[l].mask});}
        }
        assert(!f.atoms.empty());
    }
    return g;
}
struct Core {
    unsigned vars=0;
    int factors=0,edges=0,nodes=0,cycles=0;
};
static Core core(const Graph& g,unsigned gone) {
    const int m=g.variables(),n=g.nodes();
    vector<int> degree(n),queue;
    for(auto [v,c]:g.e)if(!(gone>>v&1)){
        ++degree[v];++degree[m+c];
    }
    for(int i=0;i<n;++i)if(degree[i]<=1)queue.push_back(i);
    for(size_t i=0;i<queue.size();++i){
        const int u=queue[i];if(degree[u]==0)continue;
        degree[u]=0;
        for(int e:g.adj(u)){
            const int v=g.other(u,e);
            if(degree[v]>0&&--degree[v]==1)queue.push_back(v);
        }
    }
    Core out;int components=0;
    vector<char> seen(n);
    for(int i=0;i<n;++i)if(degree[i]){
        ++out.nodes;out.edges+=degree[i];
        if(i<m)out.vars|=1u<<i;else ++out.factors;
        if(seen[i])continue;
        ++components;queue.clear();queue.push_back(i);seen[i]=true;
        for(size_t k=0;k<queue.size();++k)for(int e:g.adj(queue[k])){
            const int j=g.other(queue[k],e);
            if(degree[j]&&!seen[j])seen[j]=true,queue.push_back(j);
        }
    }
    out.edges/=2;out.cycles=out.edges-out.nodes+components;
    assert(out.cycles>=0&&((out.cycles==0)==(out.vars==0)));
    return out;
}
struct Metrics {
    Core init,remaining;
    uint64_t cutProduct=1,work=0,tree_evaluations=0,branches=0,inconsistent=0,cache_hits=0;
    int cutFields=0,forestFields=0,roots=0,peeledFields=0,peeledFactors=0;
    int reason=0;
};
struct Limits {
    uint64_t cut=512,work=500000;Clock::time_point until=Clock::time_point::max();
};
struct Work {
    Metrics u;
    Limits lim;
    bool alive=true;
    explicit Work(Limits l):lim(l){}
    bool tick(uint64_t k=1){
        u.work+=k;
        if(u.work>lim.work||((u.work&63)<k&&Clock::now()>=lim.until))alive=false;
        return alive;
    }
};
struct Plan {
    unsigned removed=0;
    vector<int> cut;
    vector<vector<int>> adj;
    vector<int> parent,which,order,roots;
    bool ok=false;
};
static Plan plan(const Graph& g,Work& t,bool allow_cut=true) {
    Plan out;const int m=g.variables(),n=g.nodes();
    t.u.init=t.u.remaining=core(g,0);
    t.u.peeledFields=m-popcount(t.u.init.vars);
    t.u.peeledFactors=int(g.c.size())-t.u.init.factors;
    while(t.u.remaining.vars){
        if(!allow_cut){t.u.reason=2;return out;}
        const int old=t.u.remaining.cycles;
        int at=-1;double val=-1.;
        Core picked;
        for(unsigned q=t.u.remaining.vars;q;q&=q-1){
            const int i=countr_zero(q),d=g.v[i].atoms.size();
            const auto nodes=core(g,out.removed|(1u<<i));
            if(!t.tick(g.nodes()+g.e.size())){t.u.reason=1;return out;}
            const double score=(old-nodes.cycles)/(.3+log(double(d)+1.));
            if(score>val){at=i;val=score;picked=nodes;}
        }
        assert(at>=0&&picked.cycles<old);
        const auto ds=g.v[at].atoms.size();
        if(t.u.cutProduct>t.lim.cut/ds){t.u.reason=2;return out;}
        t.u.cutProduct*=ds;++t.u.cutFields;
        out.cut.push_back(at);out.removed|=1u<<at;
        t.u.remaining=picked;
    }
    out.adj.resize(n);out.parent.assign(n,-2);out.which.assign(n,-1);
    for(int j=0;j<int(g.e.size());++j){
        const auto [a,b]=g.e[j];
        if(!(out.removed>>a&1)){out.adj[a].push_back(j);out.adj[m+b].push_back(j);}
    }
    for(int i=0;i<m;++i)if(!(out.removed>>i&1)&&out.parent[i]==-2){
        const int tag=out.roots.size();
        out.roots.push_back(i);out.parent[i]=-1;out.which[i]=tag;
        const int begin=out.order.size();out.order.push_back(i);
        for(size_t k=begin;k<out.order.size();++k){
            const int x=out.order[k];
            for(int ei:out.adj[x])if(ei!=out.parent[x]){
                const int y=g.other(x,ei);
                assert(out.parent[y]==-2);
                out.parent[y]=ei;out.which[y]=tag;out.order.push_back(y);
            }
        }
    }
    t.u.roots=out.roots.size();t.u.forestFields=m-out.cut.size();
    out.ok=true;return out;
}
struct Forest {
    Value sum;
    vector<vector<double>> mass;
};
using Message=array<Value,2>;
using Scalar=array<double,2>;
static Forest forest(const Graph& g,const Plan& p,const vector<int>& target,Work& w) {
    const int m=g.variables();
    ++w.u.tree_evaluations;
    for(int f=0;f<int(g.c.size());++f)if(target[f]<0||target[f]>int(p.adj[m+f].size())){
        ++w.u.inconsistent;return {};
    }
    vector<Message> up(g.e.size());
    vector<array<Scalar,2>> scalar(g.e.size());
    vector<Value> root(p.roots.size());
    const auto var_to=[&](int v,int excluded){
        Message r;
        for(const auto& a:g.v[v].atoms){
            Value z=a.v;
            for(int ei:p.adj[v])if(ei!=excluded){
                z=times(z,up[ei][a.key[g.e[ei].c]]);
                if(!z.count)break;
            }
            plus(r[excluded<0?0:int(a.key[g.e[excluded].c])],z);
            if(!w.tick(p.adj[v].size()+1))return Message{};
        }
        return r;
    };
    const auto fac_to=[&](int f,int excluded){
        array<Value,21> dp{},nxt{};
        const int cap=target[f];
        dp[0]=unity();
        int used=0;
        for(int ei:p.adj[m+f])if(ei!=excluded){
            ++used;
            for(int j=0;j<=min(used,cap);++j){
                nxt[j]=times(dp[j],up[ei][0]);
                if(j>0)plus(nxt[j],times(dp[j-1],up[ei][1]));
            }
            swap(dp,nxt);
            if(!w.tick(min(used,cap)+1))return Message{};
        }
        Message r;
        r[0]=dp[cap];if(cap>0)r[1]=dp[cap-1];
        return r;
    };
    for(int k=int(p.order.size());k--;){
        const int i=p.order[k],edge=p.parent[i];
        if(i<m){
            auto r=var_to(i,edge);
            if(edge<0){root[p.which[i]]=r[0];if(!r[0].count)return {};}
            else {up[edge]=r;scalar[edge][0]={r[0].count,r[1].count};}
        }else{
            auto r=fac_to(i-m,edge);
            up[edge]=r;scalar[edge][1]={r[0].count,r[1].count};
        }
        if(!w.alive)return {};
    }
    Forest out;
    out.sum=unity();
    for(const auto& r:root)out.sum=times(out.sum,r);
    out.mass.resize(m);
    for(int i:p.order){
        if(i<m){
            const auto& z=g.v[i];
            const int d=p.adj[i].size();
            out.mass[i].resize(z.atoms.size());
            array<Scalar,420> to{};
            array<double,421> pref{},suf{};
            for(int a=0;a<int(z.atoms.size());++a){
                const auto& x=z.atoms[a];
                pref[0]=x.v.count;suf[d]=1.;
                for(int j=0;j<d;++j){const int ei=p.adj[i][j];pref[j+1]=pref[j]*scalar[ei][1][x.key[g.e[ei].c]];}
                for(int j=d;j--;){const int ei=p.adj[i][j];suf[j]=suf[j+1]*scalar[ei][1][x.key[g.e[ei].c]];}
                out.mass[i][a]=pref[d]*(out.sum.count/root[p.which[i]].count);
                for(int j=0;j<d;++j){
                    const int ei=p.adj[i][j];
                    if(ei!=p.parent[i])to[j][x.key[g.e[ei].c]]+=pref[j]*suf[j+1];
                }
                if(!w.tick(3*d+1))return {};
            }
            for(int j=0;j<d;++j)if(p.adj[i][j]!=p.parent[i])scalar[p.adj[i][j]][0]=to[j];
        }else{
            const int f=i-m,cap=target[f],d=p.adj[i].size();
            array<array<double,21>,21> left{},right{};
            left[0][0]=1.;right[d][0]=1.;
            for(int j=0;j<d;++j){
                auto z=scalar[p.adj[i][j]][0];
                for(int k=0;k<=min(cap,j+1);++k)left[j+1][k]=left[j][k]*z[0]+(k?left[j][k-1]*z[1]:0.);
            }
            for(int j=d;j--;){
                auto z=scalar[p.adj[i][j]][0];
                for(int k=0;k<=min(cap,d-j);++k)right[j][k]=right[j+1][k]*z[0]+(k?right[j+1][k-1]*z[1]:0.);
            }
            for(int j=0;j<d;++j)if(p.adj[i][j]!=p.parent[i]){
                Scalar z{};
                for(int k=0;k<=cap;++k){
                    z[0]+=left[j][k]*right[j+1][cap-k];
                    if(cap>k)z[1]+=left[j][k]*right[j+1][cap-k-1];
                }
                scalar[p.adj[i][j]][1]=z;
            }
            if(!w.tick(3*d*(cap+1)))return {};
        }
    }
    return out;
}
struct Answer {
    Value sum;
    vector<vector<double>> mass;
    Metrics w;
    bool complete=false;
};
static Answer solve(const Graph& g,Limits limits,bool allow_cut=true,bool reuse=true) {
    Work w(limits);
    auto pl=plan(g,w,allow_cut);
    Answer out;
    if(!pl.ok){out.w=w.u;return out;}
    const int m=g.variables(),nf=g.c.size();
    vector<int> target(nf),chosen(m,-1),future(nf);
    for(int f=0;f<nf;++f)target[f]=g.c[f].target;
    for(const auto& e:g.e)future[e.c]+=pl.removed>>e.v&1;
    out.mass.resize(m);
    for(int i=0;i<m;++i)out.mass[i].resize(g.v[i].atoms.size());
    unordered_map<string,Forest> memo;
    auto accept=[&](const Value& own, const Forest& t) {
        if(!t.sum.count)return;
        const auto z=times(own,t.sum);
        plus(out.sum,z);
        for(int i=0;i<m;++i)if(chosen[i]>=0)out.mass[i][chosen[i]]+=z.count;
        else for(int a=0;a<int(t.mass[i].size());++a)
            out.mass[i][a]+=own.count*t.mass[i][a];
    };
    auto dfs=[&](auto&& self,int k,const Value& own)->void {
        if(!w.tick())return;
        if(k==int(pl.cut.size())){
            ++w.u.branches;
            if(!reuse){auto x=forest(g,pl,target,w);if(w.alive)accept(own,x);return;}
            string key;key.reserve(target.size());
            for(int x:target)key.push_back(char(x));
            auto it=memo.find(key);
            if(it!=memo.end()){++w.u.cache_hits;accept(own,it->second);}
            else {
                auto x=forest(g,pl,target,w);
                if(!w.alive)return;
                accept(own,x);
                if(memo.size()<128)memo.emplace(move(key),move(x));
            }
            return;
        }
        const int i=pl.cut[k];
        for(int e:g.v[i].adj)--future[g.e[e].c];
        for(int a=0;a<int(g.v[i].atoms.size())&&w.alive;++a){
            const auto& x=g.v[i].atoms[a];chosen[i]=a;
            bool plausible=true;
            for(int e:g.v[i].adj){
                const int f=g.e[e].c;
                target[f]-=x.key[f];
                plausible&=target[f]>=0&&target[f]<=future[f]+int(pl.adj[m+f].size());
            }
            if(plausible)self(self,k+1,times(own,x.v));
            else {++w.u.inconsistent;w.tick(g.v[i].adj.size()+1);}
            for(int e:g.v[i].adj)target[g.e[e].c]+=x.key[g.e[e].c];
        }
        chosen[i]=-1;
        for(int e:g.v[i].adj)++future[g.e[e].c];
    };
    dfs(dfs,0,unity());
    if(!w.alive){
        w.u.reason=1;out={};
    } else out.complete=true;
    out.w=w.u;return out;
}
} // namespace factor30
