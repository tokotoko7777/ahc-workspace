struct PosEdge{int u,v,a,b;};
struct Frame{
    const Problem& p;
    int start=-1,goal=-1;
    vector<int> cells;
    vector<PosEdge> links;
    vector<vector<pair<int,int>>> adj;
    vector<int> lengths;
    explicit Frame(const Problem& p_):p(p_){}
    vector<int> axis(int a,int b,int phase,int step)const{
        if(abs(a-b)==1)return {};
        vector<int> y{a};
        if(b!=a)y.push_back(b);
        for(int z=phase%step;z<p.n;z+=step){
            if(any_of(y.begin(),y.end(),[&](int q){return abs(q-z)<2;}))continue;
            y.push_back(z);
        }
        sort(y.begin(),y.end());return y;
    }
    bool build(int style) {
        auto yl=axis(0,p.goal/p.n,style%5,(style%4==3)?3:2);
        auto xl=axis(p.start%p.n,p.goal%p.n,style/3,(style%5==4)?3:2);
        if(xl.empty()||yl.empty())return false;
        const int Y=yl.size(),X=xl.size();
        vector<int> idx(X*Y,-1);
        for(int y=0;y<Y;++y)for(int x=0;x<X;++x){
            int v=yl[y]*p.n+xl[x];
            if(!p.empty[v])continue;
            idx[y*X+x]=int(cells.size());
            if(v==p.start)start=idx[y*X+x];
            if(v==p.goal)goal=idx[y*X+x];
            cells.push_back(v);
        }
        assert(start>=0&&goal>=0);
        adj.resize(cells.size());
        auto put=[&](int u,int v,int dv){
            if(v<0)return;
            const int a=cells[u],b=cells[v];
            for(int c=a+dv;c!=b;c+=dv)if(!p.empty[c])return;
            int id=links.size();
            links.push_back({u,v,a,b});
            lengths.push_back((b-a)/dv);
            adj[u].emplace_back(v,id);adj[v].emplace_back(u,id);
        };
        for(int y=0;y<Y;++y)for(int x=0;x<X;++x){
            int u=idx[y*X+x];
            if(u<0)continue;
            if(x+1<X)put(u,idx[y*X+x+1],1);
            if(y+1<Y)put(u,idx[(y+1)*X+x],p.n);
        }
        return true;
    }
    vector<int> snake(int style,mt19937& rnd) const{
        const bool reverse=style%3==1;
        int pos=reverse?goal:start,g=reverse?start:goal;
        vector<char> banned(cells.size());
        vector<int> stack(cells.size()),dep(cells.size()),out;
        while(pos!=g){
            banned[pos]=1;
            fill(dep.begin(),dep.end(),-1);
            dep[g]=0;stack[0]=g;int cap=1;
            for(int i=0;i<cap;++i){
                int a=stack[i];
                for(auto [b,e]:adj[a])if(!banned[b]&&dep[b]<0)dep[b]=dep[a]+1,stack[cap++]=b;
            }
            int best=INT_MIN,next=-1,edge=-1;
            for(auto [b,e]:adj[pos])if(dep[b]>=0){
                int fan=0;
                for(auto [v,unused]:adj[b])fan+=dep[v]>=0;
                int k=(style%4?17:11)*dep[b]-(style%5<2?23:8)*fan+int(rnd()%51);
                if(b==g)k-=200;
                if(k>best)best=k,next=b,edge=e;
            }
            if(next<0)return {};
            out.push_back(edge);pos=next;
        }
        if(reverse)ranges::reverse(out);
        return out;
    }
    struct Board{
        vector<char> mask;
        int dist=0,gaps=0,open=0;
        long long stretch=0,attempt=0;
    };
    Board compose(const vector<int>& path,int style,mt19937& rnd,bool embellish) const{
        int V=cells.size(),E=links.size();
        vector<char> active(E);
        vector<int> uf(V,-1);
        auto leader=[&](int u){while(uf[u]>=0&&uf[uf[u]]>=0)u=uf[u]=uf[uf[u]];return uf[u]<0?u:uf[u];};
        auto join=[&](int u,int v){
            u=leader(u),v=leader(v);
            if(u==v)return false;
            if(uf[u]>uf[v])swap(u,v);
            uf[u]+=uf[v];uf[v]=u;return true;
        };
        int D=0;
        for(int i:path){ join(links[i].u,links[i].v);active[i]=1;D+=lengths[i]; }
        if(D<=0)return {};
        vector<int> order(E),price(E);
        iota(order.begin(),order.end(),0);
        // A beam can legitimately put more small branches into zones near an
        // end; the coarse maze works without requiring any one landform.
        for(int j=0;j<E;++j){
            auto [u,v,a,b]=links[j];
            bool vertical=b-a>=p.n;
            price[j]=(style%3!=0?0:((vertical==(style%2==0))?80:0))+int(rnd()%233);
        }
        stable_sort(order.begin(),order.end(),[&](int a,int b){return price[a]>price[b];});
        for(int i:order)if(!active[i])active[i]=join(links[i].u,links[i].v);
        vector<int> pending{start},dep(V,-1),dist(V,-1),par(V,-1);
        dep[start]=dist[start]=0;par[start]=start;
        for(int j=0;j<int(pending.size());++j){
            int v=pending[j];
            for(auto [u,e]:adj[v])if(active[e]&&dep[u]<0){
                dep[u]=dep[v]+1;dist[u]=dist[v]+lengths[e];par[u]=v;pending.push_back(u);
            }
        }
        assert(dist[goal]==D);
        array<vector<int>,10> up;
        up[0]=par;
        for(int k=1;k<10;++k){
            up[k].resize(V,-1);
            for(int v:pending)up[k][v]=up[k-1][up[k-1][v]];
        }
        auto lca=[&](int a,int b){
            if(dep[a]<dep[b])swap(a,b);
            for(int d=dep[a]-dep[b],k=0;d;d>>=1,++k)if(d&1)a=up[k][a];
            if(a==b)return a;
            for(int k=9;k>=0;--k)if(up[k][a]!=up[k][b]){a=up[k][a];b=up[k][b];}
            return up[0][a];
        };
        Board r;
        r.dist=D;r.mask.assign(p.n*p.n,0);
        for(int v:pending)r.mask[cells[v]]=1;
        for(int i=0;i<E;++i){
            auto [u,v,a,b]=links[i];
            if(dep[u]<0)continue;
            assert(dep[v]>=0);
            if(active[i]){
                const int dv=b-a>=p.n?p.n:1;
                for(int c=a+dv;c!=b;c+=dv)r.mask[c]=1;
            }else {
                long long gap=dist[u]+dist[v]-2*dist[lca(u,v)]-lengths[i];
                if(gap>=D/5){
                    ++r.gaps;
                    r.stretch+=gap*gap/lengths[i];
                }
            }
        }
        if(embellish){
            vector<int> rooted{cells[start]};
            int at=start;
            for(int e:path){
                int nxt=links[e].u^links[e].v^at;
                int a=cells[at],b=cells[nxt];
                int delta=(a/p.n==b/p.n?(a<b?1:-1):(a<b?p.n:-p.n));
                for(int c=a+delta;;c+=delta){rooted.push_back(c);if(c==b)break;}
                at=nxt;
            }
            assert(at==goal);
            fold54::fill_board(p,rooted,r.mask,style+3,style%3!=0);
        }
        r.open=count(r.mask.begin(),r.mask.end(),1);
        return r;
    }
};
