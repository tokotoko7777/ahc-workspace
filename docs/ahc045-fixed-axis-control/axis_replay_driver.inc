int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    assert(argc==3);
    const int mode=std::atoi(argv[1]),ms=std::atoi(argv[2]);
    assert(mode>=0&&mode<=1&&12<=ms&&ms<=500);
    Model m;
    if(!(std::cin>>m.n>>m.m>>m.limit>>m.width))return 1;
    assert(m.n==800&&m.limit>=3&&m.limit<=15);
    m.sizes.resize(m.m);m.pos.resize(m.n);
    for(auto& x:m.sizes)std::cin>>x;
    for(auto& p:m.pos)std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
    int q;std::cin>>q;assert(0<=q&&q<=400);
    m.used=q;m.budget=400;m.measure();
    for(int t=0;t<q;++t){
        int l;std::cin>>l;assert(2<=l&&l<=m.limit);
        std::vector<int> a(l);
        for(int& x:a)std::cin>>x;
        std::vector<std::vector<std::pair<int,int>>> adj(l);
        auto idx=[&](int u){auto it=std::find(a.begin(),a.end(),u);assert(it!=a.end());return int(it-a.begin());};
        for(int j=1;j<l;++j){
            int x,y;std::cin>>x>>y;
            int u=idx(x),v=idx(y),e=m.edge(x,y);
            m.hit[e]=1;adj[u].emplace_back(v,e);adj[v].emplace_back(u,e);
        }
        std::vector<int> path;
        for(int st=0;st<l;++st){
            auto dfs=[&](auto&& self,int x,int pa)->void{
                if(x>st&&path.size()>1){
                    int e=m.edge(a[x],a[st]);
                    for(int f:path)m.inequalities.emplace_back(e,f),m.safe_inequalities.emplace_back(e,f);
                }
                for(auto [y,e]:adj[x])if(y!=pa){
                    path.push_back(e);self(self,y,x);path.pop_back();
                }
            };
            dfs(dfs,st,-1);
        }
    }
    std::vector<std::vector<int>> g(m.m);
    for(int i=0;i<m.m;++i){g[i].resize(m.sizes[i]);for(int& v:g[i])std::cin>>v;}
    m.calibrate();
    const auto begin=certified_mst::Clock::now();
    m.stop=begin+std::chrono::milliseconds(ms+128);
    qflow045::P panel;
    if(mode==0)latent(m,nullptr,certified_mst::Clock::time_point::max(),&panel);
    else latent_axis_fit045::run(m,&panel);
    const auto end=certified_mst::Clock::now();
    certified_mst::WitnessIndex witness(m.n,m.safeOrders());
    std::cout<<panel.size()<<' '<<m.inequalities.size()<<' '<<std::chrono::duration_cast<std::chrono::microseconds>(end-begin).count()<<'\n';
    for(auto& c:g){
        if(c.size()<=size_t(m.limit)){std::cout<<0<<'\n';continue;}
        auto t=m.mst(c,true).second;
        certified_mst::repair(m.n,c,t,m.cost,witness,certified_mst::Clock::time_point::max());
        std::cout<<t.size();
        for(auto [a,b]:t)std::cout<<' '<<a<<' '<<b;
        std::cout<<'\n';
    }
}

