namespace constraint30 {
using factor30::Graph;
using factor30::Value;
using factor30::Mask;
using factor30::plus;
using factor30::times;
using factor30::unity;
using factor30::Limits;
struct Shape {
    Mask cut;
    int rank0=0,rank=0,dim=1,roots=0,removed=0;
    vector<int> labels,cap,base;
    vector<char> flip;
    vector<vector<int>> adj;
    vector<int> parent,order,root;
    bool done=false;
};
struct Counters{uint64_t work=0,nodes=0,convs=0,convs_pairs=0,nonzero=0;int reason=0;};
struct Limit {
    Limits opt;Counters met;bool ok=true;
    bool step(uint64_t n=1){
        met.work+=n;
        if(met.work>opt.work||((met.work&63)<n&&Clock::now()>=opt.until))ok=false;
        return ok;
    }
};
static pair<int,Mask> cycle(const Graph& g,const Mask& skip) {
    const int n=g.nodes(),m=g.variables();
    vector<int> deg(n),q;
    for(const auto [u,v]:g.e)if(!skip[v])++deg[u],++deg[m+v];
    for(int i=0;i<n;++i)if(deg[i]<=1)q.push_back(i);
    for(size_t i=0;i<q.size();++i){
        const int u=q[i];if(!deg[u])continue;
        deg[u]=0;
        for(int e:g.adj(u)){
            int v=g.other(u,e);
            if(deg[v]>0&&--deg[v]==1)q.push_back(v);
        }
    }
    int rank=0,vertices=0,numE=0;Mask factor;
    vector<char> seen(n);
    for(int i=0;i<n;++i)if(deg[i]){
        if(i>=m)factor.set(i-m);
        ++vertices;numE+=deg[i];
        if(seen[i])continue;
        ++rank;q.clear();q.push_back(i);seen[i]=1;
        for(size_t k=0;k<q.size();++k)for(int e:g.adj(q[k])){
            const int u=g.other(q[k],e);
            if(deg[u]>0&&!seen[u])seen[u]=1,q.push_back(u);
        }
    }
    return {rank+numE/2-vertices,factor};
}
static Shape design(const Graph& g,Limit& w) {
    const int m=g.variables(),n=g.nodes();
    Shape s;s.flip.resize(g.c.size());
    for(int f=0;f<int(g.c.size());++f)s.flip[f]=g.c[f].target*2>int(g.c[f].adj.size());
    auto cap=[&](int f){const auto x=g.c[f];return s.flip[f]?int(x.adj.size())-x.target:x.target;};
    auto [rank,core]=cycle(g,s.cut);
    s.rank0=s.rank=rank;
    while(s.rank){
        int picked=-1,nrank=-1;Mask next;
        double best=-1.;
        for(int f=0;f<int(g.c.size());++f)if(core[f]){
            Mask trial=s.cut;trial.set(f);
            auto [r,keep]=cycle(g,trial);
            if(!w.step(n+g.e.size())){w.met.reason=1;return s;}
            const double worth=(s.rank-r)/(.4+log(double(cap(f))+1.));
            if(worth>best){best=worth;picked=f;nrank=r;next=keep;}
        }
        assert(picked>=0&&nrank<s.rank);
        const int c=cap(picked);
        if(s.labels.size()>=18||s.dim>int(w.opt.cut)/(c+1)){w.met.reason=2;return s;}
        s.base.push_back(s.dim);s.dim*=(c+1);
        s.labels.push_back(picked);s.cap.push_back(c);s.cut.set(picked);++s.removed;
        s.rank=nrank;core=next;
    }
    s.adj.resize(n);s.parent.assign(n,-2);
    for(int e=0;e<int(g.e.size());++e){
        const auto [v,f]=g.e[e];
        if(!s.cut[f])s.adj[v].push_back(e),s.adj[m+f].push_back(e);
    }
    for(int i=0;i<n;++i)if(s.parent[i]==-2&&!((i>=m)&&s.cut[i-m])){
        if(i>=m&&s.adj[i].empty()&&g.c[i-m].target!=0){w.met.reason=3;return s;}
        s.root.push_back(i);++s.roots;s.parent[i]=-1;
        const int begin=s.order.size();s.order.push_back(i);
        for(size_t k=begin;k<s.order.size();++k){
            const int u=s.order[k];
            for(int e:s.adj[u])if(e!=s.parent[u]){
                const int v=g.other(u,e);assert(s.parent[v]==-2);
                s.parent[v]=e;s.order.push_back(v);
            }
        }
    }
    s.done=true;
    return s;
}
using Poly=vector<pair<int,int>>;
struct Circuit {
    struct Node {Value v;int a=0,b=0;bool product=false;};
    vector<Node> node;
    vector<__uint128_t> digits;
    __uint128_t limit_pad=0,guard=0;
    int dim;
    Limit& w;
    Circuit(const Shape& s,Limit& lim):digits(s.dim),dim(s.dim),w(lim) {
        node.reserve(4096);node.push_back({});node.push_back({unity(),0,0,false});
        for(int j=0;j<int(s.labels.size());++j){
            guard|=__uint128_t(64)<<(7*j);
            limit_pad|=__uint128_t(63-s.cap[j])<<(7*j);
        }
        for(int i=1;i<dim;++i)for(int j=0;j<int(s.labels.size());++j)
            digits[i]|=(__uint128_t((i/s.base[j])%(s.cap[j]+1))<<(7*j));
    }
    int atom(const Value& a){
        node.push_back({a,0,0,false});return node.size()-1;
    }
    int add(int a,int b) {
        if(!a||!b)return a?a:b;
        Value x=node[a].v;plus(x,node[b].v);
        node.push_back({x,a,b,false});return node.size()-1;
    }
    int mul(int a,int b) {
        if(!a||!b)return 0;
        if(a==1||b==1)return a==1?b:a;
        node.push_back({times(node[a].v,node[b].v),a,b,true});return node.size()-1;
    }
    void add(Poly& u,const Poly& v) {
        if(v.empty())return;
        if(u.empty()){u=v;return;}
        if(!w.step(u.size()+v.size()))return;
        Poly a;a.reserve(min(size_t(dim),u.size()+v.size()));
        for(size_t i=0,j=0;i<u.size()||j<v.size();){
            if(j==v.size()||(i<u.size()&&u[i].first<v[j].first))a.push_back(u[i++]);
            else if(i==u.size()||v[j].first<u[i].first)a.push_back(v[j++]);
            else{
                a.emplace_back(u[i].first,add(u[i].second,v[j].second));
                ++i;++j;
            }
        }
        u.swap(a);
    }
    Poly conv(const Poly& a,const Poly& b) {
        if(a.empty()||b.empty())return {};
        if(a.size()==1&&a[0]==pair{0,1})return b;
        if(b.size()==1&&b[0]==pair{0,1})return a;
        ++w.met.convs;w.met.convs_pairs+=a.size()*b.size();
        if(!w.step(a.size()*b.size()))return {};
        if(a.size()==1||b.size()==1){
            const auto& x=a.size()==1?a:b;const auto& y=a.size()==1?b:a;
            const auto [s,v]=x[0];const auto d=digits[s]+limit_pad;
            Poly r;r.reserve(y.size());
            for(auto [j,u]:y)if(!((d+digits[j])&guard))r.emplace_back(s+j,mul(v,u));
            return r;
        }
        vector<int> r(dim,0);
        for(auto [i,u]:a){
            const auto d=digits[i]+limit_pad;
            for(auto [j,v]:b)if(!((d+digits[j])&guard))r[i+j]=add(r[i+j],mul(u,v));
        }
        Poly z;
        for(int i=0;i<dim;++i)if(r[i])z.emplace_back(i,r[i]);
        return z;
    }
};
struct Answer {
    Value sum;vector<vector<double>> mass;
    Counters w;Shape plan;bool complete=false;
};
static Answer solve(const Graph& g,Limits lim) {
    Limit w{lim,{},true};
    Answer a;
    a.plan=design(g,w);
    const auto& s=a.plan;
    if(!s.done){
        a.w=w.met;
        a.complete=w.met.reason==3;
        if(a.complete){a.mass.resize(g.v.size());for(int i=0;i<int(g.v.size());++i)a.mass[i].resize(g.v[i].atoms.size());}
        return a;
    }
    Circuit circ(s,w);
    const int m=g.variables();
    vector<array<Poly,2>> up(g.e.size());
    vector<vector<int>> leaves(m),cutVar(m);
    for(int k=0;k<int(s.labels.size());++k)
        for(int e:g.c[s.labels[k]].adj)cutVar[g.e[e].v].push_back(k);
    vector<Poly> roots;
    auto var_to=[&](int i,int e){
        array<Poly,2> out;
        auto& ids=leaves[i];ids.resize(g.v[i].atoms.size());
        for(int j=0;j<int(g.v[i].atoms.size());++j){
            const auto& atom=g.v[i].atoms[j];
            int d=0;bool allowed=true;
            for(int k:cutVar[i]){
                const int f=s.labels[k];
                if(int(atom.key[f])==s.flip[f])continue;
                if(s.cap[k]==0){allowed=false;break;}
                d+=s.base[k];
            }
            if(!w.step(cutVar[i].size()+1))return array<Poly,2>{};
            if(!allowed)continue;
            ids[j]=circ.atom(atom.v);
            Poly x{{d,ids[j]}};
            for(int f:s.adj[i])if(f!=e){
                x=circ.conv(x,up[f][atom.key[g.e[f].c]]);
                if(x.empty())break;
            }
            circ.add(out[e<0?0:int(atom.key[g.e[e].c])],x);
            if(!w.ok)return array<Poly,2>{};
        }
        return out;
    };
    auto con_to=[&](int f,int e){
        array<Poly,2> out;
        const int degree=s.adj[m+f].size(),flip=s.flip[f];
        const int need=flip?degree-g.c[f].target:g.c[f].target;
        if(need<0||need>degree)return out;
        vector<Poly> dp(need+1);
        dp[0].emplace_back(0,1);
        int nodes=0;
        for(int j:s.adj[m+f])if(j!=e){
            ++nodes;
            for(int k=min(need,nodes);k>=0;--k){
                auto x=circ.conv(dp[k],up[j][flip]);
                if(k){auto v=circ.conv(dp[k-1],up[j][flip^1]);circ.add(x,v);}
                dp[k]=move(x);
                if(!w.ok)return array<Poly,2>{};
            }
        }
        if(e<0)out[0]=move(dp[need]);
        else {
            out[flip]=move(dp[need]);
            if(need)out[flip^1]=move(dp[need-1]);
        }
        return out;
    };
    for(int k=int(s.order.size());k--&&w.ok;){
        const int i=s.order[k],e=s.parent[i];
        auto z=i<m?var_to(i,e):con_to(i-m,e);
        if(e<0)roots.push_back(move(z[0]));else up[e]=move(z);
    }
    Poly z{{0,1}};
    for(const auto& x:roots){
        z=circ.conv(z,x);if(!w.ok)break;
    }
    w.met.nodes=circ.node.size();w.met.nonzero=z.size();
    if(!w.ok){w.met.reason=1;a.w=w.met;return a;}
    a.complete=true;a.w=w.met;
    a.mass.resize(m);
    for(int i=0;i<m;++i)a.mass[i].resize(g.v[i].atoms.size());
    const auto found=lower_bound(z.begin(),z.end(),pair{s.dim-1,0});
    if(found==z.end()||found->first!=s.dim-1)return a;
    const auto result=found->second;
    a.sum=circ.node[result].v;
    vector<double> adj(circ.node.size());adj[result]=1.;
    for(int id=int(adj.size());id-->2;){
        if(!adj[id])continue;
        const auto& x=circ.node[id];
        if(!x.a)continue;
        if(x.product){
            adj[x.a]+=adj[id]*circ.node[x.b].v.count;
            adj[x.b]+=adj[id]*circ.node[x.a].v.count;
        }else {adj[x.a]+=adj[id];adj[x.b]+=adj[id];}
        if(!w.step(1)){
            a.complete=false;a.sum={};a.mass.clear();w.met.reason=1;a.w=w.met;return a;
        }
    }
    for(int i=0;i<m;++i)for(int j=0;j<int(leaves[i].size());++j){
        const int id=leaves[i][j];
        if(id)a.mass[i][j]=adj[id]*circ.node[id].v.count;
    }
    a.w=w.met;
    return a;
}
}
