namespace lattice54{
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
struct Entry {
    vector<char> mask;
    int dist=0,gaps=0,open=0;
    long long stretch=0;
    vector<int> vals;
    int source=-1;
};
static bool insert(Problem& p,vector<Entry>& bank,Entry e){
    if(e.dist<=0)return false;
    if(!fold54::tree(p,e.mask,e.dist))abort();
    for(auto& old:bank)if(old.mask==e.mask)return false;
    bank.push_back(move(e));return true;
}
static int get_len(Problem& p,const vector<char>& a) {
    MaskedBfsWorkspace w(p.n*p.n);
    w.run(p.adj,p.start,[&](int v){return a[v];});
    return w.distance(p.goal);
}
static int choose(vector<Entry>& E, vector<int> filter, int start, const vector<vector<int>>& tapes,FastFictional& sim,Clock::time_point end,int& work,vector<int>* stages=nullptr) {
    constexpr int first=3,middle=7,tie=14,cap=21;
    stable_sort(filter.begin(),filter.end(),[&](int a,int b){return E[a].dist>E[b].dist;});
    if(filter.size()>cap-1)filter.resize(cap-1);
    filter.insert(filter.begin(),start);
    auto eval=[&](int i,int to){
        auto& e=E[i];
        while(int(e.vals.size())<to){
            if(Clock::now()>=end)return -1;
            int x=sim.evaluate(e.mask,tapes[e.vals.size()],end);
            if(x<0)return -1;
            e.vals.push_back(x);++work;
        }
        return accumulate(e.vals.begin(),e.vals.begin()+to,0);
    };
    int keep=start;
    for(auto [k,len]:array<pair<int,int>,3>{{{first,8},{middle,4},{tie,1}}}){
        vector<pair<int,int>> list;
        for(int id:filter)if(int v=eval(id,k);v>=0)list.emplace_back(v,id);
        if(list.empty())return keep;
        stable_sort(list.begin(),list.end(),[](auto a,auto b){return a.first>b.first;});
        keep=list[0].second;
        if(stages)stages->push_back(keep);
        filter.clear();
        for(int i=0;i<int(list.size())&&i<len;++i)filter.push_back(list[i].second);
        if(!count(filter.begin(),filter.end(),start)&&len>1)filter.push_back(start);
    }
    return keep;
}
static int study(Clock::time_point begin){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    vector<vector<int>> trails;
    auto path=flat_trail(p,begin+chrono::milliseconds(280),30,&trails);
    int n=p.n,z=n*n;
    vector<char> initial(z);
    for(int v:path)initial[v]=1;
    p.spurs(path,initial);
    fold54::Report r;
    auto core=fold54::choose(p,path,initial,begin+chrono::milliseconds(760),r,nullptr,&trails);
    vector<Entry> control,coarse;
    const int length=get_len(p,core);
    Entry x{core,length,0,int(count(core.begin(),core.end(),1)),0,{},0};
    insert(p,control,x);
    insert(p,coarse,x);
    vector<vector<int>> revived;
    (void)flat_trail(p,Clock::now()+chrono::milliseconds(350),45,&revived);
    trails.insert(trails.end(),revived.begin(),revived.end());
    stable_sort(trails.begin(),trails.end(),[](auto& a,auto& b){return a.size()>b.size();});
    for(int i=0;control.size()<75&&i<150&&!trails.empty();++i){
        const auto& v=trails[i%trails.size()];
        vector<char> board(z);
        for(int u:v)board[u]=1;
        fold54::fill_board(p,v,board,21+i,(i%3)!=2);
        insert(p,control,{move(board),int(v.size())-1,0,0,0,{},1});
    }
    mt19937 rng(232213927);
    int boards=0,frames=0,links=0,tries=0;
    const auto lattice_begin=Clock::now();
    for(int i=0;i<35&&coarse.size()<75;++i){
        Frame f(p);
        if(!f.build(i))continue;
        ++frames;links+=f.links.size();
        for(int k=0;k<7&&coarse.size()<75;++k){
            ++tries;auto v=f.snake(k+i,rng);
            if(v.empty())break;
            auto y=f.compose(v,i+k,rng,(k%5!=4));
            if(insert(p,coarse,{move(y.mask),y.dist,y.gaps,y.open,y.stretch,{},2}))++boards;
        }
    }
    const double lattice_ms=chrono::duration<double,milli>(Clock::now()-lattice_begin).count();
    vector<vector<int>> tapes(14,vector<int>(z));
    mt19937 rnd(630210601);
    for(auto& a:tapes){iota(a.begin(),a.end(),0);a.erase(a.begin()+p.start);shuffle(a.begin(),a.end(),rnd);}
    vector<int> ctr,bylen,byloops;
    for(int i=1;i<int(control.size());++i)ctr.push_back(i);
    for(int i=1;i<int(coarse.size());++i)bylen.push_back(i);
    stable_sort(bylen.begin(),bylen.end(),[&](int a,int b){return coarse[a].dist>coarse[b].dist;});
    byloops=bylen;
    auto ll=[&](int a){return coarse[a].stretch;};
    stable_sort(byloops.begin(),byloops.end(),[&](int a,int b){return ll(a)>ll(b);});
    if(byloops.size()>20)byloops.resize(20);
    FastFictional sim(p);int work0=0,work1=0,work2=0;
    const auto gate=Clock::now()+chrono::seconds(24);
    int j0=choose(control,ctr,0,tapes,sim,gate,work0);
    int j1=choose(coarse,bylen,0,tapes,sim,gate,work1);
    auto separate=coarse;
    for(auto& v:separate)v.vals.clear();
    int j2=choose(separate,byloops,0,tapes,sim,gate,work2);
    if(getenv("AHC054_LATTICE_EXACT")) {
        Fictional slow(p);
        for(auto [bank,i]:array<pair<vector<Entry>*,int>,4>{{{&control,0},{&control,j0},{&coarse,j1},{&separate,j2}}})
            for(auto& tape:tapes)assert(slow.evaluate((*bank)[i].mask,tape,Clock::now()+chrono::seconds(30))==
                         sim.evaluate((*bank)[i].mask,tape,Clock::now()+chrono::seconds(30)));
    }
    auto output=[&](string arm,const Entry& e){
        cout<<arm<<' '<<e.dist<<' '<<e.gaps<<' '<<e.open<<' '<<e.stretch<<' '<<e.source<<' '
            <<accumulate(e.vals.begin(),e.vals.end(),0)<<' '<<e.vals.size()<<' ';
        for(int v:e.mask)cout<<v;cout<<'\n';
    };
    output("old",control[0]);output("more",control[j0]);output("length",coarse[j1]);output("loops",separate[j2]);
    cerr<<"STRUCT "<<boards<<' '<<frames<<' '<<links<<' '<<tries<<' '<<control.size()-1<<' '
        <<work0<<' '<<work1<<' '<<work2<<' '<<sim.visits<<' '<<sim.ray_visits<<' '<<lattice_ms<<'\n';
    return 0;
}
}
int main(){return lattice54::study(Clock::now());}
