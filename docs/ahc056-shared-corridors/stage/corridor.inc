namespace corridor56 {
using Walk=vector<int>;
static int direct(int a,int b,int n){return b-a==-n?0:b-a==n?1:b-a==-1?2:3;}
static int len(const Walk& p){return int(p.size())-1;}
static vector<Walk> legs(const Problem& p,const context56::Trace& t) {
    vector<Walk> w;int i=0;const int m=t.step.size();
    for(int j=0;j<p.k-1;++j){
        auto& r=w.emplace_back();
        assert(i<m&&t.step[i].v==p.stops[j]);
        do {r.push_back(t.step[i].v);++i;} while(i<m&&t.step[i].v!=p.stops[j+1]);
        r.push_back(p.stops[j+1]);
    }
    assert(i==m);return w;
}
static vector<int> features(const Walk& p,int n) {
    vector<int> z;
    z.reserve(p.size()*2);
    const int cells=n*n;
    int last=-1;
    for(int i=0;i<len(p);++i){
        const int d=direct(p[i],p[i+1],n);
        z.push_back(p[i]*4+d);
        if(last>=0)z.push_back(cells*4+p[i]*16+last*4+d);
        last=d;
    }
    sort(z.begin(),z.end());return z;
}
struct Choice {Walk p;vector<int> f;int extra=0;uint64_t family=0;};
struct Pool {
    const Problem& p;
    const vector<Walk>& base;
    int n,X=0,S=0;
    vector<vector<int>> dist;
    vector<vector<Choice>> bag;
    vector<vector<vector<int>>> tree;
    vector<int> straightH,straightV;
    vector<array<int,4>> flow;
    explicit Pool(const Problem& b,const vector<Walk>& old):p(b),base(old),n(p.n*p.n),bag(base.size()),straightH(p.n),straightV(p.n),flow(n) {
        for(int i=0;i<int(base.size());++i){
            X+=len(base[i]);bag[i].push_back({base[i],features(base[i],p.n),0});
            dist.push_back(graph_bfs(p.adj,p.stops[i+1]).distance);
            const auto& y=base[i];
            for(int j=0;j<len(y);++j){
                const int v=y[j],d=direct(v,y[j+1],p.n);
                ++flow[v][d];
                if(d<2)++straightV[v%p.n];
                else ++straightH[v/p.n];
            }
        }
        S=p.t-X;assert(S>=0);
    }
    bool add(int j,Walk a,int family=-1){
        const uint64_t bit=family<0?0:1ULL<<family;
        const int k=len(a)-len(base[j]);
        if(k<0||k>S)return false;
        for(auto& x:bag[j])if(x.p==a){x.family|=bit;return false;}
        auto e=features(a,p.n);
        bag[j].push_back({move(a),move(e),k,bit});return true;
    }
    void make_trees(int repeat,int variant){
        struct Line{int u,v,grade;};
        for(int k=0;k<repeat;++k){
            vector<Line> edges;
            for(int v=0;v<n;++v)for(int u:p.adj[v])if(v<u){
                const int d=direct(v,u,p.n),g=flow[v][d]+flow[u][d^1];
                const int highway=d<2?straightV[v%p.n]:straightH[v/p.n];
                const int heat=(g>=1)*1024+int(1024*log2(1+g));
                const int rng=context56::mix(v*uint64_t(n)+u+uint64_t(k+17*variant)*3722905ULL)&1023;
                const int mix= k%3==0 ? heat*4 : k%3==1 ? heat*2+18*highway : heat+30*highway;
                edges.push_back({v,u,mix+rng});
            }
            sort(edges.begin(),edges.end(),[](Line a,Line b){return tie(a.grade,a.u,a.v)>tie(b.grade,b.u,b.v);});
            vector<int> par(n),size(n,1);iota(par.begin(),par.end(),0);
            auto root=[&](int x){while(par[x]!=x)x=par[x];return x;};
            vector<vector<int>> g(n);int count=0;
            for(auto [u,v,w]:edges){
                int x=root(u),y=root(v);if(x==y)continue;
                if(size[x]<size[y])swap(x,y);
                par[y]=x;size[x]+=size[y];
                g[u].push_back(v);g[v].push_back(u);
                if(++count==n-1)break;
            }
            assert(count==n-1);
            tree.push_back(move(g));
        }
        for(int j=0;j<int(base.size());++j){
            for(int k=0;k<int(tree.size());++k)add(j,graph_bfs(tree[k],p.stops[j]).path_to(p.stops[j+1]),k);
        }
    }
    void add_core_short(int variants,int noise) {
        vector<int> shared(n*4);
        for(auto& g:tree)for(int v=0;v<n;++v)for(int u:g[v])++shared[v*4+direct(v,u,p.n)];
        for(int j=0;j<int(base.size());++j){
            const int stop=p.stops[j+1];
            for(int k=0;k<variants;++k){
                vector<int> dp(n,INT_MAX/4),tow(n,-1),ord(n);iota(ord.begin(),ord.end(),0);
                dp[stop]=0;
                sort(ord.begin(),ord.end(),[&](int u,int v){return dist[j][u]<dist[j][v];});
                for(int v:ord)if(v!=stop)for(int u:p.adj[v])if(dist[j][u]+1==dist[j][v]){
                    const int d=direct(v,u,p.n);
                    const int tie=context56::mix(v*uint64_t(n)+u+uint64_t(k+5*noise)*845730ULL)&63;
                    const int score=(int(tree.size())-shared[v*4+d])*64+tie+dp[u];
                    if(score<dp[v])dp[v]=score,tow[v]=u;
                }
                Walk x;
                for(int v=p.stops[j];v!=stop;v=tow[v]){assert(tow[v]>=0);x.push_back(v);}
                x.push_back(stop);add(j,move(x));
            }
        }
    }
    Walk random_equal(int j,int length,int variation) const {
        const auto d=dist[j];const int dest=p.stops[j+1];
        Walk w{p.stops[j]};
        for(int s=length;s>0;--s){
            const int u=w.back();int v=-1;uint64_t rank=0;
            for(int z:p.adj[u]){
                if((z==dest)!=(s==1))continue;
                if(d[z]>s-1||((d[z]^(s-1))&1))continue;
                if(d[z]<s-1&&none_of(p.adj[z].begin(),p.adj[z].end(),[&](int v){return v!=dest;}))continue;
                uint64_t t=context56::mix(uint64_t(s)*99773+z+uint64_t(u)*278928+uint64_t(variance_seed(j,variation))*584793);
                if(v<0||t>rank)rank=t,v=z;
            }
            assert(v>=0);w.push_back(v);
        }
        assert(w.back()==dest);return w;
    }
    static uint32_t variance_seed(int j,int v){return uint32_t(j)*6160801+uint32_t(v+6)*4732549;}
};
struct Plan {
    vector<Walk> walks;
    int plus=0,nonshort=0,longs=0,acts=0,edges=0,turns=0;
};
static Plan plan(const Pool& b,int arm,int order) {
    const int n=b.n,m=b.base.size();
    const int maxSlack=(arm==0||arm==4)?0:b.S*(arm==1?1:arm==2?2:3)/3;
    vector<int> cnt(n*20),pick(m),idx(m);
    iota(idx.begin(),idx.end(),0);
    auto move_features=[&](const vector<int>& f,int sign){
        for(int k:f){cnt[k]+=sign;assert(cnt[k]>=0);}
    };
    auto value=[&](const vector<int>& f){
        int score=0;
        for(int l=0;l<int(f.size());){
            const int k=f[l];int h=l;while(h<int(f.size())&&f[h]==k)++h;
            const int w=k<n*4?4:2;
            const int used=cnt[k],now=h-l;
            if(!used)score+=w*100;
            if(used<2)score+=w*14*min(now,2-used);
            if(used<5)score+=w*5*min(now,5-used);
            l=h;
        }
        return score;
    };
    int slack=0;
    if(arm==3) {
        // A coherent seed from one entire tree rather than one-leg detours.
        const uint64_t mask=1ULL<<(order%int(b.tree.size()));
        vector<int> prefer(m,-1);
        for(int i=0;i<m;++i)for(int j=0;j<int(b.bag[i].size());++j)
            if(b.bag[i][j].family&mask){prefer[i]=j;break;}
        sort(idx.begin(),idx.end(),[&](int i,int j){
            const int a=prefer[i]>=0?b.bag[i][prefer[i]].extra:INT_MAX;
            const int c=prefer[j]>=0?b.bag[j][prefer[j]].extra:INT_MAX;
            return a<c;
        });
        for(int i:idx){
            const int j=prefer[i];
            if(j<0)continue;
            const auto& x=b.bag[i][j];
            if(slack+x.extra<=maxSlack){pick[i]=j;slack+=x.extra;}
        }
    }
    for(int i=0;i<m;++i)move_features(b.bag[i][pick[i]].f,1);
    mt19937 rng(480315+(order%31)*61776);
    for(int sweep=0;sweep<4;++sweep){
        shuffle(idx.begin(),idx.end(),rng);
        for(int i:idx){
            const auto& opts=b.bag[i];const int before=pick[i];
            slack-=opts[before].extra;move_features(opts[before].f,-1);
            int best=INT_MAX,bi=0;
            for(int j=0;j<int(opts.size());++j){
                const auto& a=opts[j];if(slack+a.extra>maxSlack)continue;
                const int beta=arm==2?1:arm==3?0:5;
                const int v=value(a.f)+beta*a.extra;
                if(v<best||(v==best&&j==before))best=v,bi=j;
            }
            pick[i]=bi;slack+=opts[bi].extra;move_features(opts[bi].f,1);
        }
    }
    Plan out;out.plus=slack;
    for(int i=0;i<m;++i){
        const auto& a=b.bag[i][pick[i]];
        out.walks.push_back(a.p);
        out.nonshort+=a.extra>0;out.longs+=a.extra>=4;
    }
    for(int i=0;i<int(cnt.size());++i)if(cnt[i]>0){
        ++out.acts;
        if(i<n*4)++out.edges;else ++out.turns;
    }
    return out;
}
static void put_path(Problem& p,const vector<Walk>& w){
    p.positions.clear();p.dirs.clear();
    assert(w.size()+1==p.stops.size());
    for(int j=0;j<int(w.size());++j){
        assert(w[j].front()==p.stops[j]&&w[j].back()==p.stops[j+1]);
        for(int i=0;i<len(w[j]);++i){
            const int a=w[j][i],b=w[j][i+1];
            assert(a!=p.stops[j+1]&&find(p.adj[a].begin(),p.adj[a].end(),b)!=p.adj[a].end());
            p.positions.push_back(a);p.dirs.push_back(direct(a,b,p.n));
        }
    }
    assert(int(p.positions.size())<=p.t);
}
}
